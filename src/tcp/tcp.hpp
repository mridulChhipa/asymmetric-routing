#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <ranges>

class TCPFromRawSockets
{

public:
  TCPFromRawSockets();
  ~TCPFromRawSockets();

  void sendPacket(const std::string &srcIP, const std::string &dstIP, uint16_t srcPort, uint16_t dstPort, const std::string &payload);
};
