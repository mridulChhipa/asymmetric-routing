#include "server.hpp"
#include "../tcp/tcp.hpp"

#include <string>

namespace
{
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
    connection.awaitConnection(options->port);
    connection.closeConnection();
  }
}
