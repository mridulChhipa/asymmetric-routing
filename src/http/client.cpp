#include "client.hpp"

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
  (void)host;
  return std::nullopt;
}

std::string buildRequest(const Url &url)
{
  (void)url;
  return {};
}

std::optional<ResponseHead> parseHeaders(std::string_view head)
{
  (void)head;
  return std::nullopt;
}

std::optional<std::vector<std::byte>> decodeBody(const ResponseHead &head, std::span<const std::byte> raw)
{
  (void)head;
  (void)raw;
  return std::nullopt;
}

int writeOutput(const ResponseHead &head, std::span<const std::byte> body, const std::optional<std::string> &outfile)
{
  (void)head;
  (void)body;
  (void)outfile;
  return 2;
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

  // Connect, send `request`, then read the response once TCP can carry a byte stream.
  (void)address;
  (void)request;
  (void)options->logfile;

  return 2;
}
