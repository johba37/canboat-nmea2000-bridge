#include "AnalyzerJsonParser.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace bridge {
namespace {

bool ExtractInteger(const std::string &line, const std::string &key, uint32_t &value) {
  const std::string token = '"' + key + '"';
  const auto key_pos = line.find(token);
  if (key_pos == std::string::npos) return false;

  auto colon = line.find(':', key_pos + token.size());
  if (colon == std::string::npos) return false;
  auto number_begin = line.find_first_of("-0123456789", colon + 1);
  if (number_begin == std::string::npos) return false;
  auto number_end = line.find_first_not_of("0123456789", number_begin);
  if (number_end == std::string::npos) number_end = line.size();

  try {
    value = static_cast<uint32_t>(std::stoul(line.substr(number_begin, number_end - number_begin)));
    return true;
  } catch (...) {
    return false;
  }
}

std::vector<uint8_t> ParseDataBytes(const std::string &hex_chunk) {
  std::vector<uint8_t> bytes;
  std::istringstream iss(hex_chunk);
  std::string token;
  while (iss >> token) {
    try {
      auto v = static_cast<uint8_t>(std::stoul(token, nullptr, 16));
      bytes.push_back(v);
    } catch (...) {
      // Ignore malformed tokens
    }
  }
  return bytes;
}

std::optional<std::string> ExtractStringField(const std::string &line, const std::string &key) {
  const std::string token = '"' + key + '"';
  const auto key_pos = line.find(token);
  if (key_pos == std::string::npos) return std::nullopt;
  auto colon = line.find(':', key_pos + token.size());
  if (colon == std::string::npos) return std::nullopt;
  auto quote_begin = line.find('"', colon + 1);
  if (quote_begin == std::string::npos) return std::nullopt;
  auto quote_end = line.find('"', quote_begin + 1);
  if (quote_end == std::string::npos) return std::nullopt;
  return line.substr(quote_begin + 1, quote_end - quote_begin - 1);
}

std::optional<std::string> ExtractDataString(const std::string &line) {
  const std::string token = "\"Data\":";
  const auto data_pos = line.find(token);
  if (data_pos == std::string::npos) return std::nullopt;
  auto quote_begin = line.find('"', data_pos + token.size());
  if (quote_begin == std::string::npos) return std::nullopt;
  auto quote_end = line.find('"', quote_begin + 1);
  if (quote_end == std::string::npos) return std::nullopt;
  return line.substr(quote_begin + 1, quote_end - quote_begin - 1);
}

}  // namespace

std::optional<AnalyzerJsonFrame> ParseAnalyzerJson(const std::string &line) {
  if (line.empty() || line.front() != '{') return std::nullopt;
  if (line.find("\"version\"") != std::string::npos) return std::nullopt;

  AnalyzerJsonFrame frame;
  uint32_t value = 0;
  if (!ExtractInteger(line, "pgn", value)) return std::nullopt;
  frame.pgn = value;

  if (!ExtractInteger(line, "prio", value)) return std::nullopt;
  frame.priority = static_cast<uint8_t>(value & 0xFFu);

  if (!ExtractInteger(line, "src", value)) return std::nullopt;
  frame.source = static_cast<uint8_t>(value & 0xFFu);

  if (!ExtractInteger(line, "dst", value)) return std::nullopt;
  frame.destination = static_cast<uint8_t>(value & 0xFFu);

  if (auto manuf = ExtractStringField(line, "Manufacturer Code")) {
    frame.manufacturer = *manuf;
  }

  if (auto data_str = ExtractDataString(line); data_str.has_value()) {
    frame.data = ParseDataBytes(*data_str);
    if (frame.data.size() == 6 && frame.manufacturer == "BEP Marine") {
      frame.data.insert(frame.data.begin(), {0x27, 0x99});
    }
  }
  return frame;
}

bool ToN2kMsg(const AnalyzerJsonFrame &frame, tN2kMsg &msg) {
  if (frame.data.size() > sizeof(msg.Data)) return false;

  msg.Clear();
  msg.SetPGN(frame.pgn);
  msg.Priority = frame.priority;
  msg.Source = frame.source;
  msg.Destination = frame.destination;
  msg.DataLen = static_cast<uint8_t>(frame.data.size());
  for (size_t i = 0; i < frame.data.size(); ++i) {
    msg.Data[i] = frame.data[i];
  }
  return true;
}

}  // namespace bridge
