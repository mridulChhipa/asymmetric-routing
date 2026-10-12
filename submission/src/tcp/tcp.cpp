#include "tcp.hpp"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <iomanip>
#include <random>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace
{
  // The largest IPv4 packet: its total length field is 16 bits
  constexpr std::size_t max_packet_size = 65535;

  // The longest single poll, in milliseconds: its timeout is an int
  constexpr std::int64_t max_poll_wait = 60'000;

  // How long a handshake keeps trying, and how often a SYN, SYN-ACK, FIN, or
  // data segment is resent. Data must be resent within 1s.
  constexpr std::chrono::seconds handshake_timeout{6};
  constexpr std::chrono::milliseconds retransmit_interval{500};
  // A teardown must give up within 2s: this leaves a margin
  constexpr std::chrono::milliseconds teardown_timeout{1800};
  // Give up the connection when sent data is not acknowledged for this long.
  constexpr std::chrono::seconds acknowledgment_timeout{10};

  constexpr std::uint8_t option_end = 0;
  constexpr std::uint8_t option_nop = 1;
  constexpr std::uint8_t option_mss = 2;
  constexpr std::size_t mss_option_len = 4;
  // The MSS assumed for a peer that sent no usable MSS option (RFC 9293)
  constexpr std::uint16_t default_peer_mss = 536;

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

    std::vector<std::byte> covered(sizeof(pseudo));
    std::memcpy(covered.data(), &pseudo, sizeof(pseudo));
    covered.insert(covered.end(), segment.begin(), segment.end());

    return IPv4Header::checksum(covered);
  }

  // Drawn from the system's entropy source, so it differs on every run
  std::uint32_t randomSequenceNumber()
  {
    std::random_device entropy;
    return std::uniform_int_distribution<std::uint32_t>{}(entropy);
  }

  // The address the kernel would send from to reach `remote_ip`, both in network
  // byte order. Connecting a UDP socket sends nothing: it only picks the route.
  std::uint32_t localAddressFor(std::uint32_t remote_ip)
  {
    const int route_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (route_fd < 0)
      throw std::system_error{errno, std::generic_category(), "socket"};

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = remote_ip;
    // Any port will do
    address.sin_port = htons(1);

    socklen_t address_len = sizeof(address);
    if (connect(route_fd, reinterpret_cast<const sockaddr *>(&address), sizeof(address)) < 0 ||
        getsockname(route_fd, reinterpret_cast<sockaddr *>(&address), &address_len) < 0)
    {
      const int error = errno;
      close(route_fd);
      throw std::system_error{error, std::generic_category(), "no route to the peer"};
    }

    close(route_fd);
    return address.sin_addr.s_addr;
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

TCPHeader::TCPHeader(std::uint16_t src_port, std::uint16_t dst_port, std::uint32_t seq, std::uint32_t ack, std::uint8_t flags, std::uint16_t window, std::size_t options_len) noexcept
    : src_port{htons(src_port)},
      dst_port{htons(dst_port)},
      seq_num{htonl(seq)},
      ack_num{htonl(ack)},
      len_and_flags{},
      recv_window{htons(window)},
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

TCPSegment::TCPSegment(std::uint32_t src_ip, std::uint32_t dst_ip, std::uint16_t src_port, std::uint16_t dst_port, std::uint32_t seq, std::uint32_t ack, std::uint8_t flags, std::uint16_t window, std::span<const std::byte> payload)
    : tcp_header{src_port, dst_port, seq, ack, flags, window, (flags & TCPHeader::syn) != 0 ? mss_option_len : 0}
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

namespace
{
  std::string formatAddress(std::uint32_t address)
  {
    char text[INET_ADDRSTRLEN]{};
    if (inet_ntop(AF_INET, &address, text, sizeof(text)) == nullptr)
      throw std::system_error{errno, std::generic_category(), "inet_ntop"};
    return text;
  }

  void writePacketLog(std::ofstream &log, const char *direction, const IPv4Header &ip_header, const TCPHeader &tcp_header, std::size_t payload_length, std::optional<std::uint16_t> mss)
  {
    if (!log.is_open())
      return;

    log << direction << ' '
        << formatAddress(ip_header.source()) << ':' << tcp_header.sourcePort()
        << " > "
        << formatAddress(ip_header.destination()) << ':' << tcp_header.destinationPort()
        << " ttl=" << static_cast<unsigned>(ip_header.timeToLive())
        << " id=" << ip_header.id()
        << " seq=" << tcp_header.sequenceNumber()
        << " ack=" << tcp_header.acknowledgmentNumber()
        << " flags=0x" << std::hex << std::setw(2) << std::setfill('0')
        << static_cast<unsigned>(tcp_header.flags())
        << std::dec << std::setfill(' ')
        << " win=" << tcp_header.window()
        << " len=" << payload_length
        << " mss=";
    if (mss)
      log << *mss;
    else
      log << '-';
    log << '\n';
    log.flush();
    if (!log)
      throw std::runtime_error{"failed to write packet log"};
  }
}

TCPConnection::TCPConnection(std::uint16_t receive_window, std::optional<std::string> logfile)
    : socket_fd{socket(AF_INET, SOCK_RAW, IPPROTO_TCP)},
      initial_seq{randomSequenceNumber()},
      next_id{1},
      receive_window{receive_window}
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

  if (logfile)
  {
    packet_log.open(*logfile, std::ios::out | std::ios::trunc);
    if (!packet_log)
    {
      const int error = errno;
      close(socket_fd);
      throw std::system_error{error != 0 ? error : EIO, std::generic_category(), "open packet log"};
    }
  }
}

TCPConnection::~TCPConnection()
{
  close(socket_fd);
}

bool TCPConnection::openConnection(std::uint32_t remote_ip, std::uint16_t remote_port, std::uint16_t local_port)
try
{
  setEndpoints(localAddressFor(remote_ip), local_port, remote_ip, remote_port);
  peer_mss.reset();

  const auto give_up = std::chrono::steady_clock::now() + handshake_timeout;
  while (std::chrono::steady_clock::now() < give_up)
  {
    sendPacket(initial_seq, 0, TCPHeader::syn);

    // Segments that are not the answer must not put off the next SYN
    const auto resend_at = std::min(std::chrono::steady_clock::now() + retransmit_interval, give_up);
    while (auto reply = receiveFromNetwork(resend_at))
    {
      const auto flags = reply->segment.header().flags();
      const auto ack = reply->segment.header().acknowledgmentNumber();
      const auto seq = reply->segment.header().sequenceNumber();

      // Only a SYN-ACK that acknowledges our SYN answers it
      if ((flags & (TCPHeader::syn | TCPHeader::ack)) != (TCPHeader::syn | TCPHeader::ack) || ack != initial_seq + 1)
        continue;

      send_next = initial_seq + 1;
      send_base = send_next;
      receive_next = seq + 1;
      last_ack_time = std::chrono::steady_clock::now();
      // The peer's MSS is known now, so the window can start at one segment.
      resetCongestion();
      // Anything already in this segment is left for the reader. T11 delivers it.
      parkForReader(std::move(*reply));
      sendPacket(send_next, receive_next, TCPHeader::ack);
      return true;
    }
  }

  forgetEndpoints();
  return false;
}
catch (const ConnectionReset &)
{
  // The peer refuses the connection
  return false;
}

void TCPConnection::awaitConnection(std::uint16_t local_port)
{
  while (true)
  {
    setLocalPort(local_port);
    peer_mss.reset();

    // Anything but a SYN that opens a connection is ignored
    auto request = receiveFromNetwork(std::chrono::steady_clock::time_point::max());
    if (!request || (request->segment.header().flags() & (TCPHeader::syn | TCPHeader::ack | TCPHeader::rst)) != TCPHeader::syn)
      continue;

    // We answer from the address the SYN was sent to
    setEndpoints(request->ip_header.destination(), local_port, request->ip_header.source(), request->segment.header().sourcePort());
    receive_next = request->segment.header().sequenceNumber() + 1;
    // Payload on the SYN is the start of the stream. An empty SYN is not parked.
    parkForReader(std::move(*request));

    try
    {
      const auto give_up = std::chrono::steady_clock::now() + handshake_timeout;
      while (std::chrono::steady_clock::now() < give_up)
      {
        sendPacket(initial_seq, receive_next, TCPHeader::syn | TCPHeader::ack);

        const auto resend_at = std::min(std::chrono::steady_clock::now() + retransmit_interval, give_up);
        while (auto reply = receiveFromNetwork(resend_at))
        {
          const auto flags = reply->segment.header().flags();
          const auto ack = reply->segment.header().acknowledgmentNumber();

          // The peer sent its SYN again, so our SYN-ACK was lost: resend it now
          if ((flags & TCPHeader::syn) != 0)
            break;

          if ((flags & TCPHeader::ack) != 0 && ack == initial_seq + 1)
          {
            send_next = initial_seq + 1;
            send_base = send_next;
            last_ack_time = std::chrono::steady_clock::now();
            // The peer's MSS arrived on the SYN, so the window starts at one segment.
            resetCongestion();
            // A request carried on this ACK is left for the reader. T11 delivers it.
            parkForReader(std::move(*reply));
            return;
          }
        }
      }
    }
    catch (const ConnectionReset &)
    {
      // The peer gave up: wait for another one
    }
  }
}

void TCPConnection::closeConnection()
try
{
  if (!local_ip || !local_port || !remote_ip || !remote_port)
    return;

  // The FIN occupies the sequence number after every data byte.
  awaitAcknowledgments();
  // Peer bytes parked during the handshake and never read: deliver what is
  // contiguous and acknowledge it before our own FIN takes a sequence number.
  acknowledgeParkedFin();

  // Our FIN takes one sequence number
  const auto fin_seq = send_next++;
  bool fin_acked = false;

  const auto give_up = std::chrono::steady_clock::now() + teardown_timeout;
  while (!(fin_acked && peer_closed) && std::chrono::steady_clock::now() < give_up)
  {
    if (!fin_acked)
      sendPacket(fin_seq, receive_next, TCPHeader::fin | TCPHeader::ack);

    const auto resend_at = std::min(std::chrono::steady_clock::now() + retransmit_interval, give_up);
    while (!(fin_acked && peer_closed))
    {
      const auto reply = receiveFromNetwork(resend_at);
      if (!reply)
        break;

      acceptPeerSegment(*reply);
      const auto &tcp_header = reply->segment.header();
      if ((tcp_header.flags() & TCPHeader::ack) != 0 && tcp_header.acknowledgmentNumber() == send_next)
        fin_acked = true;
      acknowledgeFin(*reply);
    }
  }

  forgetEndpoints();
}
catch (const ConnectionReset &)
{
  // The peer aborted instead: the connection is over all the same
}
catch (const ConnectionTimeout &)
{
  // The data was never acknowledged: the endpoints are already forgotten
}

void TCPConnection::acknowledgeFin(const ReceivedPacket &packet)
{
  if (peer_closed)
    return;

  const auto &tcp_header = packet.segment.header();
  if ((tcp_header.flags() & TCPHeader::fin) == 0)
    return;

  // The FIN is the sequence number after the segment's data, and only when
  // that is the next byte we still expect. An earlier FIN would skip a hole.
  auto fin_seq = tcp_header.sequenceNumber() + static_cast<std::uint32_t>(packet.segment.payload().size());
  if ((tcp_header.flags() & TCPHeader::syn) != 0)
    fin_seq += 1;
  if (fin_seq != receive_next)
    return;

  receive_next += 1;
  peer_closed = true;
  if (!fin_at)
    fin_at = fin_seq;
  sendPacket(send_next, receive_next, TCPHeader::ack);
}

void TCPConnection::forgetEndpoints() noexcept
{
  local_port.reset();
  local_ip.reset();
  remote_ip.reset();
  remote_port.reset();
  send_buffer.clear();
  send_off = 0;
  pending_for_reader.clear();
  peer_window = 0;
  clearReceive();
}

void TCPConnection::sendPacket(std::uint32_t seq, std::uint32_t ack, std::uint8_t flags, std::span<const std::byte> payload)
{
  if (!local_ip || !local_port || !remote_ip || !remote_port)
    throw std::logic_error{"sendPacket: endpoints are not set"};

  const TCPSegment segment{*local_ip, *remote_ip, *local_port, *remote_port, seq, ack, flags, receive_window, payload};
  const IPv4Header ip_header{*local_ip, *remote_ip, next_id, static_cast<std::uint16_t>(segment.bytes().size())};

  // Zero is skipped when the counter wraps around
  if (++next_id == 0)
    next_id = 1;

  std::vector<std::byte> packet(ip_header.bytes().begin(), ip_header.bytes().end());
  packet.insert(packet.end(), segment.bytes().begin(), segment.bytes().end());

  // A raw socket has no ports: the kernel only routes on the address
  sockaddr_in destination{};
  destination.sin_family = AF_INET;
  destination.sin_addr.s_addr = *remote_ip;

  // A full send queue or an interruption counts as a lost packet: retransmission recovers.
  // The segment did not leave, so it is not a SEND line.
  if (sendto(socket_fd, packet.data(), packet.size(), 0, reinterpret_cast<const sockaddr *>(&destination), sizeof(destination)) < 0)
  {
    if (errno != ENOBUFS && errno != EINTR)
      throw std::system_error{errno, std::generic_category(), "sendto"};
    return;
  }

  writePacketLog(packet_log, "SEND", ip_header, segment.header(), payload.size(), segment.mss());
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
  forgetEndpoints();
  this->local_port = local_port;
}

void TCPConnection::setEndpoints(std::uint32_t local_ip, std::uint16_t local_port, std::uint32_t remote_ip, std::uint16_t remote_port) noexcept
{
  this->local_port = local_port;
  this->local_ip = local_ip;
  this->remote_ip = remote_ip;
  this->remote_port = remote_port;
  initial_seq = randomSequenceNumber();
  peer_closed = false;
  send_next = 0;
  send_base = 0;
  receive_next = 0;
  send_buffer.clear();
  send_off = 0;
  pending_for_reader.clear();
  peer_window = 0;
  resetCongestion();
  clearReceive();
}

bool TCPConnection::belongs(const ReceivedPacket &packet) const noexcept
{
  const auto &tcp_header = packet.segment.header();

  if (!local_port || tcp_header.destinationPort() != *local_port)
    return false;
  if (local_ip && packet.ip_header.destination() != *local_ip)
    return false;
  if (remote_ip && packet.ip_header.source() != *remote_ip)
    return false;
  if (remote_port && tcp_header.sourcePort() != *remote_port)
    return false;

  return true;
}

std::optional<ReceivedPacket> TCPConnection::receive(std::chrono::steady_clock::time_point deadline)
{
  if (!pending_for_reader.empty())
  {
    auto packet = std::move(pending_for_reader.front());
    pending_for_reader.erase(pending_for_reader.begin());
    return packet;
  }

  return receiveFromNetwork(deadline);
}

std::optional<ReceivedPacket> TCPConnection::receiveFromNetwork(std::chrono::steady_clock::time_point deadline)
{
  std::array<std::byte, max_packet_size> buffer;

  while (true)
  {
    const auto remaining = deadline - std::chrono::steady_clock::now();
    if (remaining <= remaining.zero())
      return std::nullopt;

    // Rounded up, so that a wait shorter than 1ms does not spin
    const auto wait = std::chrono::ceil<std::chrono::milliseconds>(remaining).count();
    pollfd readable{socket_fd, POLLIN, 0};
    const int ready = poll(&readable, 1, static_cast<int>(std::min<std::int64_t>(wait, max_poll_wait)));
    if (ready < 0 && errno != EINTR)
      throw std::system_error{errno, std::generic_category(), "poll"};
    if (ready <= 0)
      continue;

    const auto received = recv(socket_fd, buffer.data(), buffer.size(), 0);
    if (received < 0 && errno != EINTR)
      throw std::system_error{errno, std::generic_category(), "recv"};
    if (received < 0)
      continue;

    auto packet = validate(std::span{buffer}.first(static_cast<std::size_t>(received)));
    if (!packet || !belongs(*packet))
      continue;

    writePacketLog(packet_log, "RECV", packet->ip_header, packet->segment.header(), packet->segment.payload().size(), packet->segment.mss());

    // A RST for a connection that exists aborts it at once: while still waiting
    // for a SYN there is no connection yet, and the RST is left to the caller
    if (remote_ip && (packet->segment.header().flags() & TCPHeader::rst) != 0)
    {
      forgetEndpoints();
      throw ConnectionReset{};
    }

    // Every accepted segment carries the peer's current receive window.
    peer_window = packet->segment.header().window();

    // Only SYN and SYN-ACK segments carry the peer's MSS
    if ((packet->segment.header().flags() & TCPHeader::syn) != 0)
      peer_mss = packet->segment.mss();

    return packet;
  }
}

std::size_t TCPConnection::maxPayload() const noexcept
{
  // An MSS of zero would never let any data through
  const std::uint16_t usable = peer_mss && *peer_mss != 0 ? *peer_mss : default_peer_mss;

  return std::min(TCPSegment::max_segment_size, usable);
}

std::size_t TCPConnection::congestionWindow() const noexcept
{
  return congestion_window;
}

void TCPConnection::resetCongestion() noexcept
{
  ssthresh = initial_ssthresh;
  congestion_window = maxPayload();
  cwnd_unacked = 0;
  dup_acks = 0;
  loss_reduced = false;
  in_fast_recovery = false;
}

std::size_t TCPConnection::halved(std::size_t window) const noexcept
{
  // Two segments is the smallest threshold that still lets a later slow start leave the floor.
  const std::size_t floor = 2 * maxPayload();
  const std::size_t half = window / 2;
  if (half < floor)
    return floor;
  return half;
}

void TCPConnection::growWindow(std::size_t newly)
{
  dup_acks = 0;
  in_fast_recovery = false;
  loss_reduced = false;

  const std::size_t mss = maxPayload();
  if (mss == 0 || newly == 0 || congestion_window == 0)
    return;

  // Slow start doubles the window each round trip: one new segment per ACK.
  if (congestion_window < ssthresh)
  {
    congestion_window += std::min(newly, mss);
    return;
  }

  // Congestion avoidance adds one segment after a full window has been acknowledged.
  cwnd_unacked += newly;
  while (cwnd_unacked >= congestion_window)
  {
    cwnd_unacked -= congestion_window;
    congestion_window += mss;
  }
}

void TCPConnection::onDuplicateAck()
{
  // Nothing is missing, or this loss already cut the window.
  if (send_next == send_base || loss_reduced || in_fast_recovery)
    return;

  if (++dup_acks < 3)
    return;

  ssthresh = halved(congestion_window);
  congestion_window = ssthresh;
  cwnd_unacked = 0;
  dup_acks = 0;
  loss_reduced = true;
  in_fast_recovery = true;
  retransmitOldest();
}

void TCPConnection::onTimeout()
{
  // The same segment is resent every timeout. Halve only on the first of those.
  if (!loss_reduced)
  {
    ssthresh = halved(congestion_window);
    loss_reduced = true;
  }

  congestion_window = maxPayload();
  cwnd_unacked = 0;
  dup_acks = 0;
  in_fast_recovery = false;
}

void TCPConnection::write(std::span<const std::byte> data)
{
  if (!local_ip || !local_port || !remote_ip || !remote_port)
    throw std::logic_error{"write: endpoints are not set"};

  send_buffer.insert(send_buffer.end(), data.begin(), data.end());
  awaitAcknowledgments();
}

void TCPConnection::transmitNewData()
{
  // In flight, never past both the congestion window and the peer's window.
  const std::size_t allowed = std::min(congestionWindow(), static_cast<std::size_t>(peer_window));
  std::size_t in_flight = static_cast<std::size_t>(send_next - send_base);

  while (in_flight < allowed && send_off + in_flight < send_buffer.size())
  {
    const std::size_t room = allowed - in_flight;
    const std::size_t available = send_buffer.size() - (send_off + in_flight);
    const std::size_t chunk = std::min(maxPayload(), std::min(room, available));
    if (chunk == 0)
      break;

    const bool opens_flight = in_flight == 0;
    sendPacket(send_next, receive_next, TCPHeader::ack, std::span{send_buffer}.subspan(send_off + in_flight, chunk));
    send_next += static_cast<std::uint32_t>(chunk);
    in_flight += chunk;

    if (opens_flight)
    {
      const auto now = std::chrono::steady_clock::now();
      time_sent = now;
      last_ack_time = now;
    }
  }
}

void TCPConnection::retransmitOldest()
{
  const auto in_flight = static_cast<std::size_t>(send_next - send_base);
  if (in_flight == 0 || send_off >= send_buffer.size())
    return;

  const auto available = send_buffer.size() - send_off;
  const auto chunk = std::min(in_flight, std::min(maxPayload(), available));
  if (chunk == 0)
    return;

  sendPacket(send_base, receive_next, TCPHeader::ack, std::span{send_buffer}.subspan(send_off, chunk));
  time_sent = std::chrono::steady_clock::now();
}

void TCPConnection::acceptAcknowledgment(const ReceivedPacket &packet)
{
  const auto &tcp_header = packet.segment.header();
  if ((tcp_header.flags() & TCPHeader::ack) == 0)
    return;

  const auto ack = tcp_header.acknowledgmentNumber();
  const auto progress = static_cast<std::int32_t>(ack - send_base);
  // An older ACK is stale. A pure ACK that repeats send_base is a duplicate:
  // a segment carrying data, SYN or FIN repeats it without signalling a loss.
  if (progress < 0)
    return;
  if (progress == 0)
  {
    if (packet.segment.payload().empty() && (tcp_header.flags() & (TCPHeader::syn | TCPHeader::fin)) == 0)
      onDuplicateAck();
    return;
  }
  // The ACK runs past anything we have sent.
  if (static_cast<std::int32_t>(ack - send_next) > 0)
    return;

  const auto newly = static_cast<std::size_t>(ack - send_base);
  if (send_off > send_buffer.size() || newly > send_buffer.size() - send_off)
    return;

  send_off += newly;
  send_base = ack;

  const auto now = std::chrono::steady_clock::now();
  last_ack_time = now;
  // The oldest outstanding segment changed: start its timer from this ACK.
  if (send_base != send_next)
    time_sent = now;

  if (send_off == send_buffer.size())
  {
    send_buffer.clear();
    send_off = 0;
  }

  growWindow(newly);
}

void TCPConnection::noteReceived(const ReceivedPacket &packet)
{
  acceptAcknowledgment(packet);
  // Bytes and FIN are acknowledged now, not when the next read() runs: the
  // peer must not wait for its ACK until our whole write is acknowledged.
  acceptPeerData(packet);
}

void TCPConnection::parkForReader(ReceivedPacket packet)
{
  const auto flags = packet.segment.header().flags();
  if (packet.segment.payload().empty() && (flags & TCPHeader::fin) == 0)
    return;

  pending_for_reader.push_back(std::move(packet));
}

void TCPConnection::acknowledgeParkedFin()
{
  if (pending_for_reader.empty())
    return;

  auto parked = std::move(pending_for_reader);
  pending_for_reader.clear();
  for (const auto &packet : parked)
    acceptPeerSegment(packet);
}

void TCPConnection::awaitAcknowledgments()
{
  if (send_off >= send_buffer.size())
  {
    send_buffer.clear();
    send_off = 0;
    return;
  }

  // A new flight waits 10s from now, not from whenever the handshake finished.
  if (send_next == send_base)
    last_ack_time = std::chrono::steady_clock::now();

  while (send_off < send_buffer.size())
  {
    if (std::chrono::steady_clock::now() - last_ack_time >= acknowledgment_timeout)
    {
      forgetEndpoints();
      throw ConnectionTimeout{};
    }

    transmitNewData();

    if (send_next != send_base && std::chrono::steady_clock::now() - time_sent >= retransmit_interval)
    {
      onTimeout();
      retransmitOldest();
    }

    auto wake = last_ack_time + acknowledgment_timeout;
    if (send_next != send_base)
      wake = std::min(wake, time_sent + retransmit_interval);

    if (const auto packet = receiveFromNetwork(wake))
      noteReceived(*packet);
  }

  send_buffer.clear();
  send_off = 0;
}

void TCPConnection::clearReceive() noexcept
{
  receive_buffer.clear();
  in_order.clear();
  fin_at.reset();
}

std::vector<std::byte> TCPConnection::read(std::chrono::steady_clock::time_point deadline)
{
  if (!local_ip || !local_port || !remote_ip || !remote_port)
    throw std::logic_error{"read: endpoints are not set"};

  while (in_order.empty() && !peer_closed)
  {
    auto packet = receive(deadline);
    if (!packet)
      break;
    acceptPeerSegment(*packet);
  }

  // Segments already queued behind the one that unblocked us. receive() returns
  // those without waiting, so a full run of contiguous bytes comes out together
  // and every one of them is acknowledged, including a duplicate behind the FIN.
  while (!pending_for_reader.empty())
  {
    auto packet = receive(deadline);
    if (!packet)
      break;
    acceptPeerSegment(*packet);
  }

  std::vector<std::byte> out;
  out.swap(in_order);
  return out;
}

std::vector<std::byte> TCPConnection::read()
{
  return read(std::chrono::steady_clock::time_point::max());
}

void TCPConnection::acceptPeerSegment(const ReceivedPacket &packet)
{
  acceptAcknowledgment(packet);
  acceptPeerData(packet);
}

void TCPConnection::acceptPeerData(const ReceivedPacket &packet)
{
  const auto flags = packet.segment.header().flags();
  const auto payload = packet.segment.payload();
  const bool fin = (flags & TCPHeader::fin) != 0;

  // A repeated SYN with no new bytes still needs the handshake ACK.
  if ((flags & TCPHeader::syn) != 0 && payload.empty() && !fin)
  {
    sendPacket(send_next, receive_next, TCPHeader::ack);
    return;
  }

  if (payload.empty() && !fin)
    return;

  // SYN occupies the sequence number before the first payload byte.
  auto data_seq = packet.segment.header().sequenceNumber();
  if ((flags & TCPHeader::syn) != 0)
    data_seq += 1;

  if (fin && !peer_closed)
  {
    const auto at = data_seq + static_cast<std::uint32_t>(payload.size());
    if (!fin_at && static_cast<std::int32_t>(at - receive_next) >= 0)
      fin_at = at;
  }

  keepPayload(data_seq, payload);
  deliverInOrder();
  sendPacket(send_next, receive_next, TCPHeader::ack);
}

void TCPConnection::keepPayload(std::uint32_t seq, std::span<const std::byte> data)
{
  if (data.empty())
    return;

  // Drop the prefix we have already delivered.
  if (static_cast<std::int32_t>(seq - receive_next) < 0)
  {
    const auto skip = receive_next - seq;
    if (static_cast<std::size_t>(skip) >= data.size())
      return;
    seq += skip;
    data = data.subspan(static_cast<std::size_t>(skip));
  }

  const auto off = seq - receive_next;
  if (off >= receive_window)
    return;

  const auto room = static_cast<std::size_t>(receive_window - off);
  if (data.size() > room)
    data = data.first(room);
  if (data.empty())
    return;

  auto start = seq - receive_next;
  auto finish = start + static_cast<std::uint32_t>(data.size());

  for (auto it = receive_buffer.begin(); it != receive_buffer.end();)
  {
    const auto their_start = it->first - receive_next;
    const auto their_finish = their_start + static_cast<std::uint32_t>(it->second.size());

    if (finish <= their_start || their_finish <= start)
    {
      ++it;
      continue;
    }
    // This range is already stored.
    if (their_start <= start && finish <= their_finish)
      return;
    if (start <= their_start && their_finish <= finish)
    {
      it = receive_buffer.erase(it);
      continue;
    }
    if (their_start < start)
    {
      const auto skip = static_cast<std::size_t>(their_finish - start);
      seq += static_cast<std::uint32_t>(skip);
      data = data.subspan(skip);
      start = their_finish;
      finish = start + static_cast<std::uint32_t>(data.size());
    }
    else
    {
      data = data.first(static_cast<std::size_t>(their_start - start));
      finish = their_start;
    }
    if (data.empty())
      return;
    ++it;
  }

  receive_buffer[seq] = std::vector<std::byte>(data.begin(), data.end());
}

void TCPConnection::deliverInOrder()
{
  for (auto scan = receive_buffer.begin(); scan != receive_buffer.end();)
  {
    const auto finish = scan->first + static_cast<std::uint32_t>(scan->second.size());
    if (static_cast<std::int32_t>(finish - receive_next) <= 0)
      scan = receive_buffer.erase(scan);
    else
      ++scan;
  }

  while (true)
  {
    auto it = receive_buffer.find(receive_next);
    if (it == receive_buffer.end())
    {
      // A stored segment can start before receive_next and still extend past it.
      auto cover = receive_buffer.end();
      for (auto scan = receive_buffer.begin(); scan != receive_buffer.end(); ++scan)
      {
        const auto start = scan->first;
        const auto finish = start + static_cast<std::uint32_t>(scan->second.size());
        if (static_cast<std::int32_t>(start - receive_next) < 0 && static_cast<std::int32_t>(finish - receive_next) > 0)
        {
          cover = scan;
          break;
        }
      }
      if (cover == receive_buffer.end())
        break;

      const auto skip = static_cast<std::size_t>(receive_next - cover->first);
      std::vector<std::byte> tail(cover->second.begin() + static_cast<std::ptrdiff_t>(skip), cover->second.end());
      receive_buffer.erase(cover);
      if (tail.empty())
        continue;
      receive_buffer.emplace(receive_next, std::move(tail));
      continue;
    }

    in_order.insert(in_order.end(), it->second.begin(), it->second.end());
    receive_next += static_cast<std::uint32_t>(it->second.size());
    receive_buffer.erase(it);
  }

  if (fin_at && *fin_at == receive_next && !peer_closed)
  {
    receive_next += 1;
    peer_closed = true;
  }
}
