#pragma once

#include "N2kMsg.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace bridge {

struct AnalyzerJsonFrame {
  uint8_t priority = 0;
  uint8_t source = 0;
  uint8_t destination = 255;
  uint32_t pgn = 0;
  std::vector<uint8_t> data;
  std::string manufacturer;
};

// Parse a single line produced by `analyzer -json`.
// Returns std::nullopt when the line doesn't describe a PGN frame (e.g. header).
std::optional<AnalyzerJsonFrame> ParseAnalyzerJson(const std::string &line);

// Populate a tN2kMsg using the extracted fields. Returns false if the payload
// exceeds the N2kMsg buffer.
bool ToN2kMsg(const AnalyzerJsonFrame &frame, tN2kMsg &msg);

}  // namespace bridge
