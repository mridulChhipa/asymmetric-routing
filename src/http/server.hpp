#pragma once

#include <cstdint>
#include <optional>
#include <string>

// Arguments of `run-server [-p PORT] [-d DOCROOT] [--log LOGFILE]`.
struct ServerOptions
{
  // `-p` when it is present, otherwise 8080.
  std::uint16_t port = 8080;
  std::string docroot = "./www";
  std::optional<std::string> logfile;
};

// Extracts the listen port, the document root, and the optional log path.
// Returns nothing when the command line is invalid.
[[nodiscard]] std::optional<ServerOptions> parseCommandLine(int argc, char *argv[]);
