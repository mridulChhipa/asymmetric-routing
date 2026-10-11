#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#include <iostream>
#include <fstream>

// Arguments of `run-client URL [-o OUTFILE] [--log LOGFILE]`.
struct ClientOptions
{
  std::string url;
  std::optional<std::string> outfile;
  std::optional<std::string> logfile;
};

// One `http://HOST[:PORT][/PATH]` URL.
// `host` is the name or IPv4 address used for DNS, without a port.
// `host_header` is the Host header value, exactly as written in the URL.
// `target` is the path and the query string, or "/".
struct Url
{
  std::string host;
  std::string host_header;
  std::uint16_t port = 80;
  std::string target;
};

// The status line and the headers that decide how the body is framed.
struct ResponseHead
{
  std::string status_line;
  int status_code = 0;
  std::optional<std::size_t> content_length;
  bool chunked = false;
};

// Extracts URL, the optional -o path, and the optional --log path.
// Returns nothing when the command line is invalid.
[[nodiscard]] std::optional<ClientOptions> parseCommandLine(int argc, char *argv[]);

// Splits `http://HOST[:PORT][/PATH]` into a host, a port, and a target.
// Returns nothing when the URL is invalid.
[[nodiscard]] std::optional<Url> parseUrl(const std::string &url);

// Resolves a hostname to an IPv4 address in network byte order.
// An address that is already dotted decimal is returned as itself.
// Returns nothing on DNS failure.
[[nodiscard]] std::optional<std::uint32_t> resolveHost(const std::string &host);

// One HTTP/1.1 GET. The target and the Host header come from `url`.
// The request includes `Connection: close` and omits `Accept-Encoding`.
[[nodiscard]] std::string buildRequest(const Url &url);

// Parses the status line and the header block. Header names are case-insensitive.
// `head` is the bytes up to and including the empty line that ends the headers.
// Returns nothing when the status line or the headers are malformed.
[[nodiscard]] std::optional<ResponseHead> parseHeaders(std::string_view head);

// Turns the raw body into the payload bytes.
// Uses chunked framing when `head.chunked` is set, ignoring chunk extensions
// and trailers. Otherwise uses Content-Length when it is present. Otherwise
// `raw` is already the body read until the server closed the connection.
// Returns nothing when the body is incomplete or malformed.
[[nodiscard]] std::optional<std::vector<std::byte>> decodeBody(const ResponseHead &head, std::span<const std::byte> raw);

// Writes only the body to `outfile`, or to stdout when `outfile` is unset.
// Prints the status line to stderr.
// Returns 0 for a 2xx status and 1 for any other complete response.
[[nodiscard]] int writeOutput(const ResponseHead &head, std::span<const std::byte> body, const std::optional<std::string> &outfile);
