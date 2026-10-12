#pragma once

#include <cstdint>
#include <cstddef>
#include <optional>
#include <span>

#include <arpa/inet.h>

struct version_and_ihl
{
  // Low nibble first: GCC on little-endian fills bitfields from the low bits
  std::uint8_t ihl : 4;
  std::uint8_t version : 4;
};

static_assert(sizeof(version_and_ihl) == 1, "version_and_ihl must be 1 byte");

// The fixed 20-byte IPv4 header, laid out exactly as on the wire.
// Multi-byte fields are stored big-endian; the accessors return host order.
class IPv4Header
{
  version_and_ihl v_and_ihl;
  uint8_t type_of_service;
  uint16_t datagram_len;

  uint16_t identification;
  uint16_t flags_frag;

  uint8_t ttl;
  uint8_t upper_protocol;
  uint16_t checksum_field;

  uint32_t src_ip;
  uint32_t dst_ip;

  IPv4Header() = default;

public:
  static constexpr std::size_t size = 20;

  // Builds a header for a TCP segment of `payload_len` bytes, checksum included.
  // `src_ip` and `dst_ip` are in network byte order (as in `in_addr::s_addr`).
  // `id` is in host order and must be non-zero.
  IPv4Header(std::uint32_t src_ip, std::uint32_t dst_ip, std::uint16_t id, std::uint16_t payload_len) noexcept;

  // Parses the header at the start of a received packet. Returns nothing if the
  // packet is truncated, is not IPv4, has inconsistent lengths or a bad checksum.
  [[nodiscard]] static std::optional<IPv4Header> parse(std::span<const std::byte> packet) noexcept;

  // The header as it goes on the wire.
  [[nodiscard]] std::span<const std::byte, size> bytes() const noexcept { return std::as_bytes(std::span<const IPv4Header, 1>{this, 1}); }

  // Header length in bytes, including any options: the payload starts here.
  [[nodiscard]] std::size_t headerLength() const noexcept { return v_and_ihl.ihl * 4u; }
  // Header plus payload, in bytes.
  [[nodiscard]] std::uint16_t totalLength() const noexcept { return ntohs(datagram_len); }
  [[nodiscard]] std::uint16_t id() const noexcept { return ntohs(identification); }
  [[nodiscard]] std::uint8_t timeToLive() const noexcept { return ttl; }
  [[nodiscard]] std::uint8_t protocol() const noexcept { return upper_protocol; }
  // Addresses, in network byte order.
  [[nodiscard]] std::uint32_t source() const noexcept { return src_ip; }
  [[nodiscard]] std::uint32_t destination() const noexcept { return dst_ip; }

  // RFC 1071 Internet checksum over `data`, read as big-endian 16-bit words.
  // The result is in host order: write it to the wire big-endian.
  [[nodiscard]] static std::uint16_t checksum(std::span<const std::byte> data) noexcept;
};

static_assert(sizeof(IPv4Header) == IPv4Header::size, "IPv4Header must be 20 bytes");
