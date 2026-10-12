#include "client.hpp"
#include "../tcp/tcp.hpp"

#include <chrono>
#include <cstring>
#include <limits>
#include <random>
#include <sstream>

#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>

namespace
{
  // A response that brings no new bytes for this long is given up on.
  constexpr std::chrono::seconds response_idle_timeout{10};

  // ASCII letters only. "Content-Length" and "content-length" compare equal.
  [[nodiscard]] bool equalsIgnoreCase(std::string_view left, std::string_view right)
  {
    if (left.size() != right.size())
      return false;

    for (std::size_t i = 0; i < left.size(); ++i)
    {
      unsigned char a = static_cast<unsigned char>(left[i]);
      unsigned char b = static_cast<unsigned char>(right[i]);
      if (a >= 'A' && a <= 'Z')
        a = static_cast<unsigned char>(a - 'A' + 'a');
      if (b >= 'A' && b <= 'Z')
        b = static_cast<unsigned char>(b - 'A' + 'a');
      if (a != b)
        return false;
    }

    return true;
  }
}


std::optional<ClientOptions> parseCommandLine(int argc, char *argv[])
{
  ClientOptions options;
  bool saw_url = false;

  for (int i = 1; i < argc; ++i)
  {
    const std::string arg = argv[i];

    if (arg == "-o" || arg == "--log")
    {
      if (i + 1 >= argc)
        return std::nullopt;

      const std::string value = argv[++i];
      if (value.empty() || value[0] == '-')
        return std::nullopt;

      std::optional<std::string> &slot = arg == "-o" ? options.outfile : options.logfile;
      if (slot)
        return std::nullopt;
      slot = value;
    }
    else if (arg.empty() || arg[0] == '-')
    {
      return std::nullopt;
    }
    else if (saw_url)
    {
      return std::nullopt;
    }
    else
    {
      options.url = arg;
      saw_url = true;
    }
  }

  if (!saw_url)
    return std::nullopt;

  return options;
}

std::optional<Url> parseUrl(const std::string &url)
{
  if (url.size() < 7 || url.substr(0, 7) != "http://")
    return std::nullopt;

  // Declared outside the loop: written when a colon starts the port, read when a slash starts the path.
  std::string host;
  std::size_t port_start = std::string::npos;
  std::size_t slash = std::string::npos;

  for (std::size_t i = 7; i < url.size(); ++i)
  {
    if (url[i] == ':' && port_start == std::string::npos)
    {
      host = url.substr(7, i - 7);
      port_start = i + 1;
    }
    else if (url[i] == '/')
    {
      slash = i;
      if (port_start == std::string::npos)
        host = url.substr(7, i - 7);
      break;
    }
  }

  // No slash anywhere after the prefix: the remainder is the host or the port, and the path is "/".
  if (slash == std::string::npos)
  {
    if (port_start == std::string::npos)
      host = url.substr(7);
    slash = url.size();
  }

  if (host.empty() || host.find_first_of(" \t?#") != std::string::npos)
    return std::nullopt;

  Url parsed;
  parsed.host = host;
  parsed.host_header = url.substr(7, slash - 7);
  parsed.target = slash == url.size() ? "/" : url.substr(slash);
  parsed.port = 80;

  if (port_start != std::string::npos)
  {
    if (port_start >= slash)
      return std::nullopt;

    unsigned long value = 0;
    for (std::size_t i = port_start; i < slash; ++i)
    {
      const char c = url[i];
      if (c < '0' || c > '9')
        return std::nullopt;
      value = value * 10u + static_cast<unsigned>(c - '0');
      if (value > 65535)
        return std::nullopt;
    }
    if (value == 0)
      return std::nullopt;

    parsed.port = static_cast<std::uint16_t>(value);
  }

  return parsed;
}

std::optional<std::uint32_t> resolveHost(const std::string &host)
{
  struct addrinfo hints;
  std::memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET;       
  hints.ai_socktype = SOCK_RAW;    

  struct addrinfo* res = nullptr;
  int status = getaddrinfo(host.c_str(), nullptr, &hints, &res);
  if (status != 0 || res == nullptr) {
      return std::nullopt;
  }

  auto* ipv4 = reinterpret_cast<struct sockaddr_in*>(res->ai_addr);
  uint32_t ip_network_order = ipv4->sin_addr.s_addr;

  freeaddrinfo(res); 
  return ip_network_order;
}

std::string buildRequest(const Url &url)
{
  std::string request = "GET " + url.target + " HTTP/1.1\r\n";
  request += "Host: " + url.host_header + "\r\n";
  request += "Connection: close\r\n";
  request += "\r\n"; 
  
  return request;
}



std::optional<ResponseHead> parseHeaders(std::string_view head)
{
  int status_code = 0;
  std::string status_line;
  std::optional<std::size_t> content_length;
  bool chunked = false;

  std::size_t status_line_end = head.find("\r\n");
  if (status_line_end == std::string::npos)
    return std::nullopt;
  status_line = head.substr(0, status_line_end);
  std::string http_version;
  std::istringstream status_stream(status_line);
  status_stream >> http_version >> status_code;
  if (http_version.size() != 8 || http_version.substr(0, 5) != "HTTP/" || http_version[5] < '0' || http_version[5] > '9' || http_version[6] != '.' || http_version[7] < '0' || http_version[7] > '9' || status_code < 100 || status_code > 599)
    return std::nullopt;
  const std::string code_text = std::to_string(status_code);
  const std::size_t code_at = http_version.size() + 1;
  if (status_line.size() < code_at + code_text.size() || status_line[http_version.size()] != ' ' || status_line.compare(code_at, code_text.size(), code_text) != 0)
    return std::nullopt;
  if (code_at + code_text.size() < status_line.size() && status_line[code_at + code_text.size()] != ' ')
    return std::nullopt;

  bool finished = false;
  std::size_t pos = status_line_end + 2;
  while (pos < head.size())
  {
    std::size_t header_end = head.find("\r\n", pos);
    if (header_end == std::string::npos)
      return std::nullopt;
    std::string header(head.substr(pos, header_end - pos));
    if (header.empty())
    {
      if (header_end + 2 != head.size())
        return std::nullopt;
      finished = true;
      break;
    }

    const auto colon = header.find(':');
    if (colon == std::string::npos || colon == 0)
      return std::nullopt;

    const std::string_view name{header.data(), colon};
    if (name.find(' ') != std::string_view::npos || name.find('\t') != std::string_view::npos)
      return std::nullopt;

    std::string_view value{header.data() + colon + 1, header.size() - colon - 1};
    while (!value.empty() && (value.front() == ' ' || value.front() == '\t'))
      value.remove_prefix(1);
    while (!value.empty() && (value.back() == ' ' || value.back() == '\t'))
      value.remove_suffix(1);

    if (equalsIgnoreCase(name, "content-length"))
    {
      if (value.empty())
        return std::nullopt;

      std::size_t length = 0;
      for (const char ch : value)
      {
        if (ch < '0' || ch > '9')
          return std::nullopt;
        const std::size_t digit = static_cast<unsigned>(ch - '0');
        if (length > (static_cast<std::size_t>(-1) - digit) / 10)
          return std::nullopt;
        length = length * 10 + digit;
      }
      if (content_length && *content_length != length)
        return std::nullopt;
      content_length = length;
    }
    else if (equalsIgnoreCase(name, "transfer-encoding"))
    {
      if (!equalsIgnoreCase(value, "chunked"))
        return std::nullopt;
      chunked = true;
    }

    pos = header_end + 2;
  }

  if (!finished)
    return std::nullopt;

  ResponseHead parsed;
  parsed.status_line = status_line;
  parsed.status_code = status_code;
  parsed.content_length = content_length;
  parsed.chunked = chunked;
  return parsed;
}

std::optional<std::vector<std::byte>> decodeBody(const ResponseHead &head, std::span<const std::byte> raw)
{
  std::vector<std::byte> body;

  if (head.chunked)
  {
    // Offset of the CRLF ending the line that starts at `from`, if it has arrived
    const auto lineEnd = [raw](std::size_t from) -> std::optional<std::size_t> {
      for (std::size_t i = from; i + 1 < raw.size(); ++i)
      {
        if (raw[i] == std::byte{'\r'} && raw[i + 1] == std::byte{'\n'})
          return i;
      }
      return std::nullopt;
    };

    // The body is complete only once the zero-size chunk has arrived
    std::size_t pos = 0;
    while (true)
    {
      const auto crlf = lineEnd(pos);
      if (!crlf)
        return std::nullopt; // Truncated before the chunk size line ended

      // Parse hexadecimal chunk size
      std::size_t chunk_size = 0;
      std::size_t i = pos;
      for (; i < *crlf; ++i)
      {
        const char c = static_cast<char>(raw[i]);
        std::size_t digit = 0;
        if (c >= '0' && c <= '9')
          digit = static_cast<std::size_t>(c - '0');
        else if (c >= 'a' && c <= 'f')
          digit = static_cast<std::size_t>(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F')
          digit = static_cast<std::size_t>(c - 'A' + 10);
        else
          break;
        if (chunk_size > (std::numeric_limits<std::size_t>::max() >> 4))
          return std::nullopt; // Chunk size does not fit in size_t
        chunk_size = chunk_size * 16 + digit;
      }
      if (i == pos)
        return std::nullopt; // No hex digits

      // Whitespace may follow the size, then an extension from ';' that is ignored
      while (i < *crlf && (raw[i] == std::byte{' '} || raw[i] == std::byte{'\t'}))
        ++i;
      if (i < *crlf && raw[i] != std::byte{';'})
        return std::nullopt; // Invalid hex character

      pos = *crlf + 2;

      // A size of 0 indicates the end of the body
      if (chunk_size == 0)
        break;

      // Ensure the buffer actually contains the full chunk plus the trailing \r\n
      if (chunk_size > raw.size() - pos || raw.size() - pos - chunk_size < 2)
        return std::nullopt;

      body.insert(body.end(), raw.begin() + pos, raw.begin() + pos + chunk_size);
      pos += chunk_size;

      // Verify the chunk data ends with \r\n
      if (raw[pos] != std::byte{'\r'} || raw[pos + 1] != std::byte{'\n'})
        return std::nullopt;

      pos += 2;
    }

    // Trailer fields are ignored, but the empty line that ends them must have arrived
    while (true)
    {
      const auto crlf = lineEnd(pos);
      if (!crlf)
        return std::nullopt;
      if (*crlf == pos)
        break;
      pos = *crlf + 2;
    }
  }
  else if (head.content_length)
  {
    // Content-Length framing[cite: 9, 18]
    if (raw.size() < *head.content_length)
      return std::nullopt;
    body.assign(raw.begin(), raw.begin() + *head.content_length);
  }
  else
  {
    // Fallback: the server closing the connection defines the end[cite: 9, 18]
    body.assign(raw.begin(), raw.end());
  }

  return body;
}

int writeOutput(const ResponseHead &head, std::span<const std::byte> body, const std::optional<std::string> &outfile)
{
  std::cerr << head.status_line << "\n";

  if (outfile)
  {
    std::ofstream out(outfile->c_str(), std::ios::binary);
    if (!out)
      return 2;
    out.write(reinterpret_cast<const char*>(body.data()), body.size());
    // Buffered bytes reach the file only on close, so a full disk shows up there
    out.close();
    if (!out)
      return 2;
  }
  else
  {
    std::cout.write(reinterpret_cast<const char*>(body.data()), body.size());
    std::cout.flush();
    if (!std::cout)
      return 2;
  }

  if (head.status_code >= 200 && head.status_code <= 299)
    return 0;
  
  return 1;
}

int main(int argc, char *argv[])
{
  const auto options = parseCommandLine(argc, argv);
  if (!options)
    return 2;

  const auto url = parseUrl(options->url);
  if (!url)
    return 2;

  const auto address = resolveHost(url->host);
  if (!address)
    return 2;

  const auto request = buildRequest(*url);

  // One source port for this connection, chosen just before the handshake.
  TCPConnection connection{TCPConnection::advertised_window, options->logfile};
  std::random_device entropy;
  const std::uint16_t source_port = std::uniform_int_distribution<std::uint16_t>{61000, 65535}(entropy);
  if (!connection.openConnection(*address, url->port, source_port))
    return 2;

  std::vector<std::byte> response;
  bool timed_out = false;
  try
  {
    const std::span<const std::byte> request_bytes{
        reinterpret_cast<const std::byte *>(request.data()), request.size()};
    connection.write(request_bytes);

    // The request carries Connection: close, so the server should end the
    // response by closing the connection. A server that stops sending without
    // closing must not keep us waiting forever.
    while (true)
    {
      const auto chunk = connection.read(std::chrono::steady_clock::now() + response_idle_timeout);
      if (chunk.empty())
      {
        timed_out = !connection.peerClosed();
        break;
      }
      response.insert(response.end(), chunk.begin(), chunk.end());
    }
  }
  catch (const std::exception &)
  {
    // A reset, a timeout, or any other transfer failure: incomplete response.
    connection.closeConnection();
    return 2;
  }

  const std::string raw(reinterpret_cast<const char *>(response.data()), response.size());
  const auto split = raw.find("\r\n\r\n");
  if (split == std::string::npos)
  {
    connection.closeConnection();
    return 2;
  }

  const auto head = parseHeaders(std::string_view(raw).substr(0, split + 4));
  if (!head)
  {
    connection.closeConnection();
    return 2;
  }

  // A body framed by the close is incomplete when the close never came.
  // Content-Length and chunked bodies can still be complete without it.
  if (timed_out && !head->chunked && !head->content_length)
  {
    connection.closeConnection();
    return 2;
  }

  const auto body = decodeBody(*head, std::span<const std::byte>(response.data(), response.size()).subspan(split + 4));
  if (!body)
  {
    connection.closeConnection();
    return 2;
  }

  const int status = writeOutput(*head, *body, options->outfile);
  connection.closeConnection();
  return status;
}
