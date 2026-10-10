#include "ipv4_header.hpp"

#include <cstring>

#include <arpa/inet.h>
#include <netinet/in.h>

namespace
{
  constexpr std::uint8_t default_ttl = 64;
  // Don't Fragment set, fragment offset 0
  constexpr std::uint16_t dont_fragment = 0x4000;
}

IPv4Header::IPv4Header(std::uint32_t src_ip, std::uint32_t dst_ip, std::uint16_t id, std::uint16_t payload_len) noexcept
    : v_and_ihl{.ihl = size / 4, .version = 4},
      type_of_service{0},
      datagram_len{htons(static_cast<std::uint16_t>(size + payload_len))},
      identification{htons(id)},
      flags_frag{htons(dont_fragment)},
      ttl{default_ttl},
      upper_protocol{IPPROTO_TCP},
      checksum_field{0},
      src_ip{src_ip},
      dst_ip{dst_ip}
{
  // Computed with the checksum field still zero
  checksum_field = htons(checksum(bytes()));
}

std::optional<IPv4Header> IPv4Header::parse(std::span<const std::byte> packet) noexcept
{
  if (packet.size() < size)
    return std::nullopt;

  IPv4Header header;
  std::memcpy(&header, packet.data(), size);

  if (header.v_and_ihl.version != 4)
    return std::nullopt;

  const auto header_len = header.headerLength();
  if (header_len < size || header_len > packet.size())
    return std::nullopt;

  if (header.totalLength() < header_len || header.totalLength() > packet.size())
    return std::nullopt;

  // A valid header, options included, sums to zero with its checksum in place
  if (checksum(packet.first(header_len)) != 0)
    return std::nullopt;

  return header;
}

std::span<const std::byte, IPv4Header::size> IPv4Header::bytes() const noexcept
{
  return std::as_bytes(std::span<const IPv4Header, 1>{this, 1});
}

std::size_t IPv4Header::headerLength() const noexcept
{
  return v_and_ihl.ihl * 4u;
}

std::uint16_t IPv4Header::totalLength() const noexcept
{
  return ntohs(datagram_len);
}

std::uint16_t IPv4Header::id() const noexcept
{
  return ntohs(identification);
}

std::uint8_t IPv4Header::timeToLive() const noexcept
{
  return ttl;
}

std::uint8_t IPv4Header::protocol() const noexcept
{
  return upper_protocol;
}

std::uint32_t IPv4Header::source() const noexcept
{
  return src_ip;
}

std::uint32_t IPv4Header::destination() const noexcept
{
  return dst_ip;
}

std::uint16_t IPv4Header::checksum(std::span<const std::byte> data) noexcept
{
  std::uint64_t sum = 0;

  for (std::size_t i = 0; i + 1 < data.size(); i += 2)
    sum += std::to_integer<std::uint64_t>(data[i]) << 8 | std::to_integer<std::uint64_t>(data[i + 1]);

  // A left-over byte is padded with a zero low byte
  if (data.size() % 2 != 0)
    sum += std::to_integer<std::uint64_t>(data.back()) << 8;

  // Fold the carries back into the low 16 bits
  while (sum >> 16)
    sum = (sum & 0xffff) + (sum >> 16);

  return static_cast<std::uint16_t>(~sum);
}
