#include "AnalyzerJsonParser.h"
#include "N2kCZone.h"

#include <iostream>
#include <string>

namespace {
void PrintCZoneSummary(const tN2kCZoneSwitchStatus &status, const tN2kMsg &msg) {
  std::cout << "PGN " << msg.PGN
            << " src=0x" << std::hex << static_cast<int>(msg.Source)
            << std::dec
            << " instance=" << static_cast<int>(status.BankInstance)
            << " switches=0b";
  auto mask = N2kCZoneSwitchMask(status);
  for (int i = N2kCZoneSwitchCount - 1; i >= 0; --i) {
    std::cout << ((mask >> i) & 0x1u);
  }
  std::cout << "\n";
}
}

int main() {
  std::ios::sync_with_stdio(false);
  std::string line;
  tN2kMsg msg;
  while (std::getline(std::cin, line)) {
    auto frame = bridge::ParseAnalyzerJson(line);
    if (!frame.has_value()) {
      continue;
    }
    if (!bridge::ToN2kMsg(*frame, msg)) {
      std::cerr << "Skipping frame: payload too large\n";
      continue;
    }

    switch (msg.PGN) {
     case N2kPGNCZoneSwitchStatusSingleFrame: {
        if (msg.DataLen < 8) {
          std::cout << "PGN " << msg.PGN << " (src=" << static_cast<int>(msg.Source)
                    << ") insufficient payload for switch summary" << '\n';
          break;
        }
        tN2kCZoneSwitchStatus status;
        if (ParseN2kPGN65284CZoneSwitchStatus(msg, status) && status.SwitchBitsValid) {
          PrintCZoneSummary(status, msg);
        }
        break;
      }
      case N2kPGNCZoneSwitchStatusFastPacket: {
        if (msg.DataLen < 8) {
          std::cout << "PGN " << msg.PGN << " (src=" << static_cast<int>(msg.Source)
                    << ") insufficient payload for switch summary" << '\n';
          break;
        }
        tN2kCZoneSwitchStatus status;
        if (ParseN2kPGN65301CZoneSwitchStatus(msg, status)) {
          PrintCZoneSummary(status, msg);
        }
        break;
      }
      default:
        std::cout << "PGN " << msg.PGN << " (src=" << static_cast<int>(msg.Source)
                  << ") dataLen=" << static_cast<int>(msg.DataLen) << "\n";
        break;
    }
  }
  return 0;
}
