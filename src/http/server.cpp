#include "server.hpp"
#include "../tcp/tcp.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace
{
  namespace fs = std::filesystem;

  // The most of a request head kept in memory. A longer head is still read to
  // its end; only the request line, at its start, chooses the response.
  constexpr std::size_t max_request_head = 1024 * 1024;

  struct Request
  {
    std::string method;
    std::string target;
  };

  struct Response
  {
    int status;
    std::string reason;
    std::string content_type;
    std::vector<std::byte> body;
  };

  [[nodiscard]] bool isHttpVersion(std::string_view version)
  {
    return version.size() == 8 && version.substr(0, 5) == "HTTP/" &&
           std::isdigit(static_cast<unsigned char>(version[5])) != 0 &&
           version[6] == '.' &&
           std::isdigit(static_cast<unsigned char>(version[7])) != 0;
  }

  [[nodiscard]] std::optional<Request> parseRequestLine(std::string_view head)
  {
    const auto line_end = head.find("\r\n");
    if (line_end == std::string_view::npos)
      return std::nullopt;

    const std::string_view line = head.substr(0, line_end);
    const auto first_space = line.find(' ');
    if (first_space == std::string_view::npos || first_space == 0)
      return std::nullopt;
    const auto second_space = line.find(' ', first_space + 1);
    if (second_space == std::string_view::npos || second_space == first_space + 1 ||
        second_space + 1 >= line.size() || line.find(' ', second_space + 1) != std::string_view::npos)
      return std::nullopt;

    const std::string_view method = line.substr(0, first_space);
    const std::string_view target = line.substr(first_space + 1, second_space - first_space - 1);
    const std::string_view version = line.substr(second_space + 1);
    if (method.find_first_of("\t\r\n") != std::string_view::npos ||
        !isHttpVersion(version) || target.front() != '/')
      return std::nullopt;

    return Request{std::string{method}, std::string{target}};
  }

  [[nodiscard]] bool hasParentSegment(std::string_view path)
  {
    std::size_t begin = 0;
    while (begin <= path.size())
    {
      const auto end = path.find('/', begin);
      const auto length = end == std::string_view::npos ? path.size() - begin : end - begin;
      if (path.substr(begin, length) == "..")
        return true;
      if (end == std::string_view::npos)
        break;
      begin = end + 1;
    }
    return false;
  }

  [[nodiscard]] std::string contentType(const fs::path &path)
  {
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) {
      return static_cast<char>(std::tolower(c));
    });

    if (extension == ".html" || extension == ".htm")
      return "text/html";
    if (extension == ".txt")
      return "text/plain";
    if (extension == ".css")
      return "text/css";
    if (extension == ".js")
      return "application/javascript";
    if (extension == ".json")
      return "application/json";
    if (extension == ".png")
      return "image/png";
    if (extension == ".jpg" || extension == ".jpeg")
      return "image/jpeg";
    if (extension == ".gif")
      return "image/gif";
    if (extension == ".pdf")
      return "application/pdf";
    return "application/octet-stream";
  }

  [[nodiscard]] std::vector<std::byte> htmlBody(int status, std::string_view reason)
  {
    const std::string html = "<!doctype html><html><body><h1>" +
                             std::to_string(status) + " " + std::string{reason} +
                             "</h1></body></html>\n";
    std::vector<std::byte> body(html.size());
    std::memcpy(body.data(), html.data(), html.size());
    return body;
  }

  // A missing path is reported as an error by the status call. It is still "not found".
  [[nodiscard]] bool isAbsent(const std::error_code &error)
  {
    return error == std::errc::no_such_file_or_directory || error == std::errc::not_a_directory;
  }

  [[nodiscard]] Response makeResponse(const Request &request, const fs::path &docroot)
  {
    if (request.method != "GET" && request.method != "HEAD")
      return {501, "Not Implemented", "text/html", htmlBody(501, "Not Implemented")};

    const auto query = request.target.find('?');
    const std::string_view path = std::string_view{request.target}.substr(0, query);
    if (hasParentSegment(path))
      return {403, "Forbidden", "text/html", htmlBody(403, "Forbidden")};

    const auto first_path_character = path.find_first_not_of('/');
    fs::path relative = first_path_character == std::string_view::npos
                           ? fs::path{}
                           : fs::path{std::string{path.substr(first_path_character)}};
    fs::path file = docroot / relative;

    std::error_code error;
    const bool directory = fs::is_directory(file, error);
    if (error && !isAbsent(error))
      throw fs::filesystem_error{"checking requested path", file, error};
    if (path.ends_with('/') || directory)
      file /= "index.html";

    error.clear();
    if (!fs::is_regular_file(file, error))
    {
      if (error && !isAbsent(error))
        throw fs::filesystem_error{"checking requested file", file, error};
      return {404, "Not Found", "text/html", htmlBody(404, "Not Found")};
    }

    std::ifstream input(file, std::ios::binary);
    if (!input)
      throw std::system_error{errno, std::generic_category(), "open requested file"};

    // istreambuf_iterator reads the streambuf directly, so a full read leaves
    // eofbit unset. Size the buffer from the file and use read(), which reports
    // a short read in gcount().
    input.seekg(0, std::ios::end);
    const auto length = input.tellg();
    input.seekg(0, std::ios::beg);
    if (!input || length < 0)
      throw std::system_error{errno != 0 ? errno : EIO, std::generic_category(), "read requested file"};

    std::vector<char> bytes(static_cast<std::size_t>(length));
    if (!bytes.empty())
    {
      input.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
      if (input.gcount() != static_cast<std::streamsize>(bytes.size()))
        throw std::system_error{errno != 0 ? errno : EIO, std::generic_category(), "read requested file"};
    }

    std::vector<std::byte> body(bytes.size());
    if (!bytes.empty())
      std::memcpy(body.data(), bytes.data(), bytes.size());
    return {200, "OK", contentType(file), std::move(body)};
  }

  [[nodiscard]] std::vector<std::byte> buildResponse(const Request &request, Response response)
  {
    const std::size_t content_length = response.body.size();
    std::ostringstream header;
    header << "HTTP/1.1 " << response.status << ' ' << response.reason << "\r\n"
           << "Content-Length: " << content_length << "\r\n"
           << "Content-Type: " << response.content_type << "\r\n"
           << "Connection: close\r\n"
           << "\r\n";
    const std::string encoded = header.str();

    std::vector<std::byte> result(encoded.size() + (request.method == "HEAD" ? 0 : response.body.size()));
    std::memcpy(result.data(), encoded.data(), encoded.size());
    if (request.method != "HEAD" && !response.body.empty())
      std::memcpy(result.data() + encoded.size(), response.body.data(), response.body.size());
    return result;
  }

  void serveConnection(TCPConnection &connection, const fs::path &docroot)
  {
    std::string request_head;
    // The last bytes read, so a blank line split across two reads is still found
    std::string recent;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    while (recent.find("\r\n\r\n") == std::string::npos)
    {
      const auto chunk = connection.read(deadline);
      if (chunk.empty())
        return;
      const std::string_view text{reinterpret_cast<const char *>(chunk.data()), chunk.size()};
      if (request_head.size() < max_request_head)
        request_head.append(text.substr(0, max_request_head - request_head.size()));
      if (recent.size() > 3)
        recent.erase(0, recent.size() - 3);
      recent.append(text);
    }

    const auto request = parseRequestLine(request_head);
    const Response response = request ? makeResponse(*request, docroot)
                                      : Response{400, "Bad Request", "text/html", htmlBody(400, "Bad Request")};
    const Request response_request = request ? *request : Request{"GET", "/"};
    const auto wire = buildResponse(response_request, response);
    connection.write(wire);
  }

  // A TCP port written in decimal. Zero and anything above 65535 are rejected.
  [[nodiscard]] std::optional<std::uint16_t> parsePort(const std::string &text)
  {
    if (text.empty())
      return std::nullopt;

    unsigned long value = 0;
    for (std::size_t i = 0; i < text.size(); ++i)
    {
      const char c = text[i];
      if (c < '0' || c > '9')
        return std::nullopt;
      value = value * 10u + static_cast<unsigned>(c - '0');
      if (value > 65535)
        return std::nullopt;
    }
    if (value == 0)
      return std::nullopt;

    return static_cast<std::uint16_t>(value);
  }
}

std::optional<ServerOptions> parseCommandLine(int argc, char *argv[])
{
  ServerOptions options;
  bool saw_port = false;
  bool saw_docroot = false;

  for (int i = 1; i < argc; ++i)
  {
    const std::string arg = argv[i];

    if (arg == "-p" || arg == "-d" || arg == "--log")
    {
      if (i + 1 >= argc)
        return std::nullopt;

      const std::string value = argv[++i];
      if (value.empty() || value[0] == '-')
        return std::nullopt;

      if (arg == "-p")
      {
        if (saw_port)
          return std::nullopt;
        const auto port = parsePort(value);
        if (!port)
          return std::nullopt;
        options.port = *port;
        saw_port = true;
      }
      else if (arg == "-d")
      {
        if (saw_docroot)
          return std::nullopt;
        options.docroot = value;
        saw_docroot = true;
      }
      else
      {
        if (options.logfile)
          return std::nullopt;
        options.logfile = value;
      }
    }
    else
    {
      return std::nullopt;
    }
  }

  return options;
}

int main(int argc, char *argv[])
{
  const auto options = parseCommandLine(argc, argv);
  if (!options)
    return 2;

  // One connection at a time, on the `-p` port, until the process is killed.
  TCPConnection connection{TCPConnection::advertised_window, options->logfile};
  while (true)
  {
    try
    {
      connection.awaitConnection(options->port);
      serveConnection(connection, options->docroot);
    }
    catch (const std::exception &error)
    {
      std::cerr << "connection handling failed: " << error.what() << '\n';
    }

    // A failed teardown abandons this connection. The next awaitConnection()
    // forgets its endpoints, so the server keeps accepting.
    try
    {
      connection.closeConnection();
    }
    catch (const std::exception &error)
    {
      std::cerr << "connection teardown failed: " << error.what() << '\n';
    }
  }
}
