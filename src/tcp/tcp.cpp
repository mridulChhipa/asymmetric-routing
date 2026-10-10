#include "tcp.hpp"

#include "ipv4_header.hpp"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <system_error>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace
{
  // Fixed advertised receive window
  constexpr std::uint16_t default_window = 65535;

  // The largest IPv4 packet: its total length field is 16 bits
  constexpr std::size_t max_packet_size = 65535;

  constexpr std::uint8_t option_end = 0;
  constexpr std::uint8_t option_nop = 1;
  constexpr std::uint8_t option_mss = 2;
  constexpr std::size_t mss_option_len = 4;

  // What the TCP checksum covers in front of the segment itself
  struct PseudoHeader
  {
    std::uint32_t src_ip;
    std::uint32_t dst_ip;
    std::uint8_t zero;
    std::uint8_t protocol;
    std::uint16_t segment_len;
  };

  static_assert(sizeof(PseudoHeader) == 12, "PseudoHeader must be 12 bytes");

  std::uint16_t segmentChecksum(std::uint32_t src_ip, std::uint32_t dst_ip, std::span<const std::byte> segment)
  {
    const PseudoHeader pseudo{src_ip, dst_ip, 0, IPPROTO_TCP, htons(static_cast<std::uint16_t>(segment.size()))};

    std::vector<std::byte> covered(sizeof(pseudo) + segment.size());
    std::memcpy(covered.data(), &pseudo, sizeof(pseudo));
    if (!segment.empty())
      std::memcpy(covered.data() + sizeof(pseudo), segment.data(), segment.size());

    return IPv4Header::checksum(covered);
  }

  // Finds the MSS among the options and skips every other one.
  std::optional<std::uint16_t> parseMss(std::span<const std::byte> options) noexcept
  {
    std::optional<std::uint16_t> mss;

    std::size_t i = 0;
    while (i < options.size())
    {
      const auto kind = std::to_integer<std::uint8_t>(options[i]);
      if (kind == option_end)
        break;
      if (kind == option_nop)
      {
        ++i;
        continue;
      }

      if (i + 1 >= options.size())
        break;
      const auto len = std::to_integer<std::size_t>(options[i + 1]);
      // A length below 2 would never advance
      if (len < 2 || i + len > options.size())
        break;

      if (kind == option_mss && len == mss_option_len)
        mss = static_cast<std::uint16_t>(std::to_integer<unsigned>(options[i + 2]) << 8 | std::to_integer<unsigned>(options[i + 3]));

      i += len;
    }

    return mss;
  }
}

TCPHeader::TCPHeader(std::uint16_t src_port, std::uint16_t dst_port, std::uint32_t seq, std::uint32_t ack, std::uint8_t flags, std::size_t options_len) noexcept
    : src_port{htons(src_port)},
      dst_port{htons(dst_port)},
      seq_num{htonl(seq)},
      ack_num{htonl(ack)},
      len_and_flags{},
      recv_window{htons(default_window)},
      checksum_field{0},
      urgent_ptr{0}
{
  len_and_flags.header_len = (size + options_len) / 4;
  len_and_flags.fin = (flags & fin) != 0;
  len_and_flags.syn = (flags & syn) != 0;
  len_and_flags.rst = (flags & rst) != 0;
  len_and_flags.psh = (flags & psh) != 0;
  len_and_flags.ack = (flags & TCPHeader::ack) != 0;
  len_and_flags.urg = (flags & urg) != 0;
}

std::optional<TCPHeader> TCPHeader::parse(std::span<const std::byte> segment) noexcept
{
  if (segment.size() < size)
    return std::nullopt;

  TCPHeader header;
  std::memcpy(&header, segment.data(), size);

  const auto header_len = header.headerLength();
  if (header_len < size || header_len > segment.size())
    return std::nullopt;

  return header;
}

std::span<const std::byte, TCPHeader::size> TCPHeader::bytes() const noexcept
{
  return std::as_bytes(std::span<const TCPHeader, 1>{this, 1});
}

std::uint16_t TCPHeader::sourcePort() const noexcept
{
  return ntohs(src_port);
}

std::uint16_t TCPHeader::destinationPort() const noexcept
{
  return ntohs(dst_port);
}

std::uint32_t TCPHeader::sequenceNumber() const noexcept
{
  return ntohl(seq_num);
}

std::uint32_t TCPHeader::acknowledgmentNumber() const noexcept
{
  return ntohl(ack_num);
}

std::size_t TCPHeader::headerLength() const noexcept
{
  return len_and_flags.header_len * 4u;
}

std::uint8_t TCPHeader::flags() const noexcept
{
  return std::to_integer<std::uint8_t>(bytes()[13]);
}

std::uint16_t TCPHeader::window() const noexcept
{
  return ntohs(recv_window);
}

TCPSegment::TCPSegment(const TCPHeader &tcp_header, std::optional<std::uint16_t> mss_option, std::vector<std::byte> wire) noexcept
    : tcp_header{tcp_header},
      mss_option{mss_option},
      wire{std::move(wire)}
{
}

TCPSegment::TCPSegment(std::uint32_t src_ip, std::uint32_t dst_ip, std::uint16_t src_port, std::uint16_t dst_port, std::uint32_t seq, std::uint32_t ack, std::uint8_t flags, std::span<const std::byte> payload)
    : tcp_header{src_port, dst_port, seq, ack, flags, (flags & TCPHeader::syn) != 0 ? mss_option_len : 0}
{
  if ((flags & TCPHeader::syn) != 0)
    mss_option = max_segment_size;

  const auto header_bytes = tcp_header.bytes();
  wire.reserve(tcp_header.headerLength() + payload.size());
  wire.insert(wire.end(), header_bytes.begin(), header_bytes.end());
  if (mss_option)
  {
    wire.push_back(std::byte{option_mss});
    wire.push_back(std::byte{mss_option_len});
    wire.push_back(static_cast<std::byte>(*mss_option >> 8));
    wire.push_back(static_cast<std::byte>(*mss_option & 0xff));
  }
  wire.insert(wire.end(), payload.begin(), payload.end());

  // Computed with the checksum field still zero
  tcp_header.checksum_field = htons(segmentChecksum(src_ip, dst_ip, wire));
  std::memcpy(wire.data(), &tcp_header, TCPHeader::size);
}

std::size_t TCPSegment::maxPayload(std::optional<std::uint16_t> peer_mss) noexcept
{
  // An MSS of zero would never let any data through
  const std::uint16_t usable = peer_mss && *peer_mss != 0 ? *peer_mss : default_peer_mss;

  return std::min(max_segment_size, usable);
}

std::optional<TCPSegment> TCPSegment::parse(std::uint32_t src_ip, std::uint32_t dst_ip, std::span<const std::byte> segment)
{
  const auto header = TCPHeader::parse(segment);
  if (!header)
    return std::nullopt;

  // A valid segment sums to zero with its checksum in place
  if (segmentChecksum(src_ip, dst_ip, segment) != 0)
    return std::nullopt;

  const auto options = segment.subspan(TCPHeader::size, header->headerLength() - TCPHeader::size);

  return TCPSegment{*header, parseMss(options), {segment.begin(), segment.end()}};
}

const TCPHeader &TCPSegment::header() const noexcept
{
  return tcp_header;
}

std::optional<std::uint16_t> TCPSegment::mss() const noexcept
{
  return mss_option;
}

std::span<const std::byte> TCPSegment::payload() const noexcept
{
  return std::span{wire}.subspan(tcp_header.headerLength());
}

std::span<const std::byte> TCPSegment::bytes() const noexcept
{
  return wire;
}

bool Endpoints::matches(const ReceivedPacket &packet) const noexcept
{
  const auto &tcp_header = packet.segment.header();

  if (tcp_header.destinationPort() != local_port)
    return false;
  if (local_ip && packet.ip_header.destination() != *local_ip)
    return false;
  if (remote_ip && packet.ip_header.source() != *remote_ip)
    return false;
  if (remote_port && tcp_header.sourcePort() != *remote_port)
    return false;

  return true;
}

TCPConnection::TCPConnection()
    : socket_fd{socket(AF_INET, SOCK_RAW, IPPROTO_TCP)}
{
  if (socket_fd < 0)
    throw std::system_error{errno, std::generic_category(), "socket"};

  // Without this the kernel would build the IPv4 header of what we send
  const int on = 1;
  if (setsockopt(socket_fd, IPPROTO_IP, IP_HDRINCL, &on, sizeof(on)) < 0)
  {
    const int error = errno;
    close(socket_fd);
    throw std::system_error{error, std::generic_category(), "setsockopt(IP_HDRINCL)"};
  }
}

TCPConnection::~TCPConnection()
{
  close(socket_fd);
}

void TCPConnection::sendPacket(const std::string &srcIP, const std::string &dstIP, uint16_t srcPort, uint16_t dstPort, const std::string &payload)
{
  // Implementation for sending a TCP packet using raw sockets
  // This function would typically construct the TCP packet with the provided parameters
  // and send it over the network using raw sockets.
}

std::optional<ReceivedPacket> TCPConnection::validate(std::span<const std::byte> packet)
{
  const auto ip_header = IPv4Header::parse(packet);
  if (!ip_header || ip_header->protocol() != IPPROTO_TCP)
    return std::nullopt;

  // The segment runs from the end of the IPv4 header to its total length
  const auto header_len = ip_header->headerLength();
  auto segment = TCPSegment::parse(ip_header->source(), ip_header->destination(), packet.subspan(header_len, ip_header->totalLength() - header_len));
  if (!segment)
    return std::nullopt;

  return ReceivedPacket{*ip_header, std::move(*segment)};
}

void TCPConnection::setLocalPort(std::uint16_t local_port) noexcept
{
  endpoints = Endpoints{local_port, std::nullopt, std::nullopt, std::nullopt};
}

void TCPConnection::setEndpoints(std::uint32_t local_ip, std::uint16_t local_port, std::uint32_t remote_ip, std::uint16_t remote_port) noexcept
{
  endpoints = Endpoints{local_port, local_ip, remote_ip, remote_port};
}

std::optional<ReceivedPacket> TCPConnection::receive()
{
  std::array<std::byte, max_packet_size> buffer;

  const auto received = recv(socket_fd, buffer.data(), buffer.size(), 0);
  if (received < 0)
  {
    if (errno == EINTR)
      return std::nullopt;
    throw std::system_error{errno, std::generic_category(), "recv"};
  }

  auto packet = validate(std::span{buffer}.first(static_cast<std::size_t>(received)));
  if (!packet || !endpoints || !endpoints->matches(*packet))
    return std::nullopt;

  // Only SYN and SYN-ACK segments carry the peer's MSS
  if ((packet->segment.header().flags() & TCPHeader::syn) != 0)
    peer_mss = packet->segment.mss();

  return packet;
}

std::size_t TCPConnection::maxPayload() const noexcept
{
  return TCPSegment::maxPayload(peer_mss);
}
