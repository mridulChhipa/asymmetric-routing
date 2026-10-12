#pragma once

#include "ipv4_header.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <stdexcept>
#include <vector>

#include <arpa/inet.h>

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
  // Ports, numbers and the window are in host order. The checksum is left zero.
  TCPHeader(std::uint16_t src_port, std::uint16_t dst_port, std::uint32_t seq, std::uint32_t ack, std::uint8_t flags, std::uint16_t window, std::size_t options_len = 0) noexcept;

  // Parses the header at the start of a received segment. Returns nothing if the
  // segment is truncated or its header length is inconsistent. The checksum is
  // not verified here: see TCPSegment::parse.
  [[nodiscard]] static std::optional<TCPHeader> parse(std::span<const std::byte> segment) noexcept;

  // The header as it goes on the wire.
  [[nodiscard]] std::span<const std::byte, size> bytes() const noexcept { return std::as_bytes(std::span<const TCPHeader, 1>{this, 1}); }

  [[nodiscard]] std::uint16_t sourcePort() const noexcept { return ntohs(src_port); }
  [[nodiscard]] std::uint16_t destinationPort() const noexcept { return ntohs(dst_port); }
  [[nodiscard]] std::uint32_t sequenceNumber() const noexcept { return ntohl(seq_num); }
  [[nodiscard]] std::uint32_t acknowledgmentNumber() const noexcept { return ntohl(ack_num); }
  // Header length in bytes, including any options: the payload starts here.
  [[nodiscard]] std::size_t headerLength() const noexcept { return len_and_flags.header_len * 4u; }
  // Byte 13 of the header: test it against the flag bits above.
  [[nodiscard]] std::uint8_t flags() const noexcept { return std::to_integer<std::uint8_t>(bytes()[13]); }
  [[nodiscard]] std::uint16_t window() const noexcept { return ntohs(recv_window); }
};

static_assert(sizeof(TCPHeader) == TCPHeader::size, "TCPHeader must be 20 bytes");

// A whole TCP segment: header, options and data.
class TCPSegment
{
  TCPHeader tcp_header;
  std::optional<std::uint16_t> mss_option;
  // Header, options and data, as on the wire
  std::vector<std::byte> wire;

  TCPSegment(const TCPHeader &tcp_header, std::optional<std::uint16_t> mss_option, std::vector<std::byte> wire) noexcept
      : tcp_header{tcp_header}, mss_option{mss_option}, wire{std::move(wire)} {}

public:
  // The MSS sent on SYN and SYN-ACK segments.
  static constexpr std::uint16_t max_segment_size = 1460;

  // Builds a segment, checksum included. A segment with SYN set carries the MSS
  // option and no other segment carries any option.
  // `src_ip` and `dst_ip` are in network byte order (as in `in_addr::s_addr`).
  TCPSegment(std::uint32_t src_ip, std::uint32_t dst_ip, std::uint16_t src_port, std::uint16_t dst_port, std::uint32_t seq, std::uint32_t ack, std::uint8_t flags, std::uint16_t window, std::span<const std::byte> payload = {});

  // Parses a received segment: the IPv4 payload, without the IPv4 header.
  // Returns nothing if it is truncated, malformed or has a bad checksum.
  [[nodiscard]] static std::optional<TCPSegment> parse(std::uint32_t src_ip, std::uint32_t dst_ip, std::span<const std::byte> segment);

  [[nodiscard]] const TCPHeader &header() const noexcept { return tcp_header; }
  // The MSS option, if the segment carries one.
  [[nodiscard]] std::optional<std::uint16_t> mss() const noexcept { return mss_option; }
  [[nodiscard]] std::span<const std::byte> payload() const noexcept { return std::span{wire}.subspan(tcp_header.headerLength()); }

  // The segment as it goes on the wire.
  [[nodiscard]] std::span<const std::byte> bytes() const noexcept { return wire; }
};

// A received packet that passed both the IPv4 and the TCP checksum.
struct ReceivedPacket
{
  IPv4Header ip_header;
  TCPSegment segment;
};

// Thrown by TCPConnection::receive when the peer resets the connection.
struct ConnectionReset : std::runtime_error
{
  ConnectionReset() : std::runtime_error{"connection reset by peer"} {}
};

// Thrown when sent data goes unacknowledged for 10 seconds.
struct ConnectionTimeout : std::runtime_error
{
  ConnectionTimeout() : std::runtime_error{"no acknowledgment for 10 seconds"} {}
};

class TCPConnection
{
  // Raw socket: we build the IPv4 header of everything sent on it
  int socket_fd;
  std::ofstream packet_log;
  // From the MSS option of the peer's SYN or SYN-ACK
  std::optional<std::uint16_t> peer_mss;

  // The addresses and ports that identify the connection: addresses in network
  // byte order, ports in host order. No packet belongs to us until the port is set.
  std::optional<std::uint16_t> local_port;
  // Unset while waiting for a SYN: any local address and any peer then match
  std::optional<std::uint32_t> local_ip;
  std::optional<std::uint32_t> remote_ip;
  std::optional<std::uint16_t> remote_port;

  // The sequence number of our SYN or SYN-ACK, chosen at random per connection
  std::uint32_t initial_seq;
  // IPv4 identification of the next packet sent: never zero
  std::uint16_t next_id;

  // Advertised in every segment sent. T11 fixes this at 65535.
  std::uint16_t receive_window;

  // Set by the handshake. send_next is the next new byte we send. send_base is
  // the oldest byte still unacknowledged, and equals send_next when nothing is
  // in flight. receive_next is the next byte we expect; T11 advances it as
  // peer data is delivered.
  std::uint32_t send_next = 0;
  std::uint32_t send_base = 0;
  std::uint32_t receive_next = 0;
  // Whether the peer's FIN has arrived and been acknowledged
  bool peer_closed = false;

  // Latest window advertised by the peer. Updated for every segment we accept.
  std::uint16_t peer_window = 0;
  // Bytes passed to write() and not yet acknowledged. The byte at send_off has
  // sequence number send_base; bytes before send_off are already acknowledged.
  std::vector<std::byte> send_buffer;
  std::size_t send_off = 0;
  // When the oldest unacknowledged segment was last transmitted.
  std::chrono::steady_clock::time_point time_sent{};
  // When the peer last acknowledged something new.
  std::chrono::steady_clock::time_point last_ack_time{};
  // Reno. The threshold starts at the advertised window. The congestion window
  // starts at one MSS once the peer's MSS is known. Loss sets the threshold to
  // half the congestion window and does not add the extra three segments some
  // fast-recovery texts put back.
  static constexpr std::size_t initial_ssthresh = 65535;
  std::size_t ssthresh = initial_ssthresh;
  std::size_t congestion_window = 0;
  // Bytes acknowledged in the current congestion-avoidance round.
  std::size_t cwnd_unacked = 0;
  // ACKs that left send_base unchanged while data was still in flight.
  std::size_t dup_acks = 0;
  // This loss has already halved the window. Another signal waits for a new ACK.
  bool loss_reduced = false;
  // The oldest segment was resent because three duplicate ACKs arrived.
  bool in_fast_recovery = false;

  // Payload and FIN segments that arrived during the handshake. receive()
  // returns them first, and read() is what turns them into in-order bytes.
  std::vector<ReceivedPacket> pending_for_reader;

  // Early segments, keyed by the sequence number of the first byte kept.
  // Only data inside the advertised window is stored.
  std::map<std::uint32_t, std::vector<std::byte>> receive_buffer;
  // Contiguous bytes ready for read(), starting at the previous receive_next.
  std::vector<std::byte> in_order;
  // Sequence number of the peer's FIN, once a segment has carried one.
  std::optional<std::uint32_t> fin_at;

  // The connection is over: nothing more is sent or accepted.
  void forgetEndpoints() noexcept;

  // Acknowledges the peer's FIN, and everything before it, if `packet` carries
  // it. While data is still wanted, call it only once that data has been taken.
  void acknowledgeFin(const ReceivedPacket &packet);

  // Whether a received packet was sent by the remote end to the local end.
  [[nodiscard]] bool belongs(const ReceivedPacket &packet) const noexcept;

  // Bytes Reno currently allows to be unacknowledged.
  [[nodiscard]] std::size_t congestionWindow() const noexcept;
  // Back to one MSS and the initial slow-start threshold.
  void resetCongestion() noexcept;
  // Slow start, or congestion avoidance, for `newly` acknowledged bytes.
  void growWindow(std::size_t newly);
  // Three duplicate ACKs: halve the window and resend the oldest segment.
  void onDuplicateAck();
  // Retransmission timeout: halve the threshold and shrink the window to one MSS.
  void onTimeout();
  // Half of `window`, and never below two segments.
  [[nodiscard]] std::size_t halved(std::size_t window) const noexcept;

  // Transmits buffered bytes that still fit in the send window.
  void transmitNewData();
  // Retransmits the oldest unacknowledged segment.
  void retransmitOldest();
  // Moves send_base forward for a cumulative ACK of bytes we sent.
  void acceptAcknowledgment(const ReceivedPacket &packet);
  // A segment that arrived while we were sending: its ACK, then its payload and FIN.
  void noteReceived(const ReceivedPacket &packet);
  // Parks a segment that carries payload or FIN.
  void parkForReader(ReceivedPacket packet);
  // Feeds parked segments through the receive buffer and drops them from the park.
  void acknowledgeParkedFin();
  // Retransmits until every buffered byte has been acknowledged.
  void awaitAcknowledgments();

  // Accounts for the ACK of one accepted segment, then calls acceptPeerData.
  void acceptPeerSegment(const ReceivedPacket &packet);
  // Places payload and FIN from one accepted segment, then acknowledges it.
  // A repeated SYN with no payload is answered with the handshake ACK.
  void acceptPeerData(const ReceivedPacket &packet);
  // Keeps the bytes of `data` that fall inside the receive window.
  void keepPayload(std::uint32_t seq, std::span<const std::byte> data);
  // Appends every contiguous buffered byte to in_order and consumes an in-order FIN.
  void deliverInOrder();
  void clearReceive() noexcept;

  // receive(), but it does not hand out segments already parked for the reader.
  [[nodiscard]] std::optional<ReceivedPacket> receiveFromNetwork(std::chrono::steady_clock::time_point deadline);

public:
  // Advertised in every segment. T11 requires this fixed value.
  static constexpr std::uint16_t advertised_window = 65535;

  // `receive_window` is advertised in every segment. Pass advertised_window.
  explicit TCPConnection(std::uint16_t receive_window = advertised_window, std::optional<std::string> logfile = std::nullopt);
  ~TCPConnection();

  TCPConnection(const TCPConnection &) = delete;
  TCPConnection &operator=(const TCPConnection &) = delete;

  // Client side of the three-way handshake, from `local_port` to
  // `remote_ip`:`remote_port` (address in network byte order).
  // Returns false if the peer resets the connection or does not answer in time.
  [[nodiscard]] bool openConnection(std::uint32_t remote_ip, std::uint16_t remote_port, std::uint16_t local_port);

  // Server side of the three-way handshake: waits, for as long as it takes,
  // until a peer has completed a handshake with `local_port`.
  void awaitConnection(std::uint16_t local_port);

  // Closes the connection: finishes any data still unacknowledged, sends our
  // FIN, resending it until it is acknowledged, and acknowledges the peer's FIN.
  // Gives up on the FIN exchange within 2s. Call read() before this to obtain
  // the peer's bytes; anything still unread is acknowledged if it is in order,
  // then discarded.
  void closeConnection();

  // Sends `data` and waits until the peer has acknowledged all of it.
  // Unacknowledged bytes stay within both congestionWindow() and the peer's
  // advertised window. Lost data is retransmitted. ConnectionTimeout is thrown
  // if the peer acknowledges nothing new for 10s.
  void write(std::span<const std::byte> data);

  // In-order payload, each byte once. Waits until some is available, the peer
  // finishes, or `deadline` passes. Empty and peerClosed() means the peer's
  // stream is finished. Empty otherwise means the deadline passed.
  [[nodiscard]] std::vector<std::byte> read(std::chrono::steady_clock::time_point deadline);
  // Same, waiting as long as it takes.
  [[nodiscard]] std::vector<std::byte> read();

  // True once the peer's FIN is the next byte and has been acknowledged.
  [[nodiscard]] bool peerClosed() const noexcept { return peer_closed; }

  // Sends one segment to the peer set by setEndpoints, IPv4 header included.
  // `seq` and `ack` are in host order; `flags` are TCPHeader flag bits.
  void sendPacket(std::uint32_t seq, std::uint32_t ack, std::uint8_t flags, std::span<const std::byte> payload = {});

  // Checks a whole received packet, IPv4 header included. Returns nothing if it
  // is not TCP, is malformed, or fails the IPv4 or the TCP checksum.
  [[nodiscard]] static std::optional<ReceivedPacket> validate(std::span<const std::byte> packet);

  // Accepts any packet sent to `local_port`, whatever the addresses and the
  // peer's port: for a server waiting for a SYN.
  void setLocalPort(std::uint16_t local_port) noexcept;

  // Accepts only packets from `remote_ip`:`remote_port` to `local_ip`:`local_port`.
  // Addresses are in network byte order (as in `in_addr::s_addr`).
  // This starts a new connection, so it also picks a new initial sequence number.
  void setEndpoints(std::uint32_t local_ip, std::uint16_t local_port, std::uint32_t remote_ip, std::uint16_t remote_port) noexcept;

  // Waits until `deadline` for a packet that belongs to this connection.
  // Invalid packets and those of other connections are dropped along the way.
  // Returns nothing only if the deadline passes first.
  // A RST from the peer aborts the connection: the endpoints are forgotten, so
  // nothing more is sent or accepted, and ConnectionReset is thrown.
  // A segment parked for T11 is returned before anything new is read.
  [[nodiscard]] std::optional<ReceivedPacket> receive(std::chrono::steady_clock::time_point deadline);

  // The most payload a data segment to the peer may carry: min(1460, peer's MSS).
  [[nodiscard]] std::size_t maxPayload() const noexcept;
};
