#pragma once

#include "ipv4_header.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <ranges>
#include <vector>

struct header_len_and_flags
{
  // Low bits first, as in version_and_ihl. The 6 unused bits straddle the two
  // bytes: the low 4 bits of the first and the high 2 bits of the second.
  std::uint8_t unused_high : 4;
  std::uint8_t header_len : 4;

  std::uint8_t fin : 1;
  std::uint8_t syn : 1;
  std::uint8_t rst : 1;
  std::uint8_t psh : 1;
  std::uint8_t ack : 1;
  std::uint8_t urg : 1;
  std::uint8_t unused_low : 2;
};

static_assert(sizeof(header_len_and_flags) == 2, "header_len_and_flags must be 2 bytes");

// The fixed 20-byte TCP header, laid out exactly as on the wire.
// Multi-byte fields are stored big-endian; the accessors return host order.
class TCPHeader
{
  uint16_t src_port;
  uint16_t dst_port;

  uint32_t seq_num;

  uint32_t ack_num;

  header_len_and_flags len_and_flags;
  uint16_t recv_window;

  uint16_t checksum_field;
  uint16_t urgent_ptr;

  TCPHeader() = default;

  // The checksum covers the whole segment, so TCPSegment fills it in.
  friend class TCPSegment;

public:
  static constexpr std::size_t size = 20;

  // Flag bits, as in byte 13 of the header.
  static constexpr std::uint8_t fin = 0x01;
  static constexpr std::uint8_t syn = 0x02;
  static constexpr std::uint8_t rst = 0x04;
  static constexpr std::uint8_t psh = 0x08;
  static constexpr std::uint8_t ack = 0x10;
  static constexpr std::uint8_t urg = 0x20;

  // Builds a header followed by `options_len` bytes of options (a multiple of 4).
  // Ports and numbers are in host order. The checksum is left zero.
  TCPHeader(std::uint16_t src_port, std::uint16_t dst_port, std::uint32_t seq, std::uint32_t ack, std::uint8_t flags, std::size_t options_len = 0) noexcept;

  // Parses the header at the start of a received segment. Returns nothing if the
  // segment is truncated or its header length is inconsistent. The checksum is
  // not verified here: see TCPSegment::parse.
  [[nodiscard]] static std::optional<TCPHeader> parse(std::span<const std::byte> segment) noexcept;

  // The header as it goes on the wire.
  [[nodiscard]] std::span<const std::byte, size> bytes() const noexcept;

  [[nodiscard]] std::uint16_t sourcePort() const noexcept;
  [[nodiscard]] std::uint16_t destinationPort() const noexcept;
  [[nodiscard]] std::uint32_t sequenceNumber() const noexcept;
  [[nodiscard]] std::uint32_t acknowledgmentNumber() const noexcept;
  // Header length in bytes, including any options: the payload starts here.
  [[nodiscard]] std::size_t headerLength() const noexcept;
  // Byte 13 of the header: test it against the flag bits above.
  [[nodiscard]] std::uint8_t flags() const noexcept;
  [[nodiscard]] std::uint16_t window() const noexcept;
};

static_assert(sizeof(TCPHeader) == TCPHeader::size, "TCPHeader must be 20 bytes");

// A whole TCP segment: header, options and data.
class TCPSegment
{
  TCPHeader tcp_header;
  std::optional<std::uint16_t> mss_option;
  // Header, options and data, as on the wire
  std::vector<std::byte> wire;

  TCPSegment(const TCPHeader &tcp_header, std::optional<std::uint16_t> mss_option, std::vector<std::byte> wire) noexcept;

public:
  // The MSS sent on SYN and SYN-ACK segments.
  static constexpr std::uint16_t max_segment_size = 1460;
  // The MSS assumed for a peer that sent no usable MSS option (RFC 9293).
  static constexpr std::uint16_t default_peer_mss = 536;

  // The most payload a data segment may carry: min(1460, peer's MSS).
  // `peer_mss` is the mss() of the peer's SYN or SYN-ACK.
  [[nodiscard]] static std::size_t maxPayload(std::optional<std::uint16_t> peer_mss) noexcept;

  // Builds a segment, checksum included. A segment with SYN set carries the MSS
  // option and no other segment carries any option.
  // `src_ip` and `dst_ip` are in network byte order (as in `in_addr::s_addr`).
  TCPSegment(std::uint32_t src_ip, std::uint32_t dst_ip, std::uint16_t src_port, std::uint16_t dst_port, std::uint32_t seq, std::uint32_t ack, std::uint8_t flags, std::span<const std::byte> payload = {});

  // Parses a received segment: the IPv4 payload, without the IPv4 header.
  // Returns nothing if it is truncated, malformed or has a bad checksum.
  [[nodiscard]] static std::optional<TCPSegment> parse(std::uint32_t src_ip, std::uint32_t dst_ip, std::span<const std::byte> segment);

  [[nodiscard]] const TCPHeader &header() const noexcept;
  // The MSS option, if the segment carries one.
  [[nodiscard]] std::optional<std::uint16_t> mss() const noexcept;
  [[nodiscard]] std::span<const std::byte> payload() const noexcept;

  // The segment as it goes on the wire.
  [[nodiscard]] std::span<const std::byte> bytes() const noexcept;
};

// A received packet that passed both the IPv4 and the TCP checksum.
struct ReceivedPacket
{
  IPv4Header ip_header;
  TCPSegment segment;
};

// The addresses and ports that identify a connection.
// Addresses are in network byte order and ports in host order.
struct Endpoints
{
  std::uint16_t local_port;
  // Unset while waiting for a SYN: any local address and any peer then match
  std::optional<std::uint32_t> local_ip;
  std::optional<std::uint32_t> remote_ip;
  std::optional<std::uint16_t> remote_port;

  // Whether a received packet was sent by the remote end to the local end.
  [[nodiscard]] bool matches(const ReceivedPacket &packet) const noexcept;
};

class TCPConnection
{
  // Raw socket: we build the IPv4 header of everything sent on it
  int socket_fd;
  // From the MSS option of the peer's SYN or SYN-ACK
  std::optional<std::uint16_t> peer_mss;
  // Unset until a port or the endpoints are set: no packet then belongs to us
  std::optional<Endpoints> endpoints;

public:
  TCPConnection();
  ~TCPConnection();

  TCPConnection(const TCPConnection &) = delete;
  TCPConnection &operator=(const TCPConnection &) = delete;

  void sendPacket(const std::string &srcIP, const std::string &dstIP, uint16_t srcPort, uint16_t dstPort, const std::string &payload);

  // Checks a whole received packet, IPv4 header included. Returns nothing if it
  // is not TCP, is malformed, or fails the IPv4 or the TCP checksum.
  [[nodiscard]] static std::optional<ReceivedPacket> validate(std::span<const std::byte> packet);

  // Accepts any packet sent to `local_port`, whatever the addresses and the
  // peer's port: for a server waiting for a SYN.
  void setLocalPort(std::uint16_t local_port) noexcept;

  // Accepts only packets from `remote_ip`:`remote_port` to `local_ip`:`local_port`.
  // Addresses are in network byte order (as in `in_addr::s_addr`).
  void setEndpoints(std::uint32_t local_ip, std::uint16_t local_port, std::uint32_t remote_ip, std::uint16_t remote_port) noexcept;

  // Waits for one packet. Returns nothing if it was invalid or does not belong
  // to this connection and so was dropped: call again for the next one.
  [[nodiscard]] std::optional<ReceivedPacket> receive();

  // The most payload a data segment to the peer may carry.
  [[nodiscard]] std::size_t maxPayload() const noexcept;
};
