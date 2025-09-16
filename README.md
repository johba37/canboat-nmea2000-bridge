# canboat-nmea2000-bridge

A small utility project that demonstrates how to take the JSON stream produced by
[canboat](https://github.com/canboat/canboat)'s `analyzer` and hand the messages
off to the [NMEA2000](https://github.com/ttlappalainen/NMEA2000) C++ library for
higher-level processing.

The typical workflow is:

1. Capture raw Actisense data from the NGT-1 interface:
   ```sh
   ./tools/canboat/rel/linux-x86_64/actisense-serial -t 20 /dev/ttyUSB0 > capture.actisense
   ```
2. Decode the capture to JSON (use `-json -raw` so the bridge sees the full payload bytes):
   ```sh
   ./tools/canboat/rel/linux-x86_64/analyzer -json -raw < capture.actisense > capture.json
   ```
3. Build this bridge project and replay the JSON back into the NMEA2000 library:
   ```sh
   cmake -S . -B build -DNMEA2000_SOURCE_DIR=/path/to/NMEA2000
   cmake --build build
   ./build/cz_bridge < capture.json
   ```

The example executable prints a short summary for PGN 65284/65301 switch status
frames (as seen on BEP / CZONE Contact 6 Plus banks) in addition to echoing
unknown PGNs. You can extend the bridge to call any of the `ParseN2k...` helper
functions that the NMEA2000 library provides.

Example output captured from a development system with two Contact 6 Plus banks
(device 0x12 running firmware 6.17.17.0 and device 0x13 running firmware
6.21.23.0):

```
PGN 65284 src=0x2 instance=3 switches=0b110111
PGN 65301 src=0x2 instance=3 switches=0b110111
PGN 65284 src=0x1 instance=1 switches=0b000111
PGN 65301 src=0x1 instance=1 switches=0b000111
```

The binary masks line up with the physical switch states at capture time:
Bank 2 (Address 0x13) → ON,ON,ON,OFF,ON,ON and Bank 1 (Address 0x12) →
ON,ON,ON,OFF,OFF,OFF.

## Repository layout

```
.
├── CMakeLists.txt              # Builds the few example targets
├── include/
│   └── AnalyzerJsonParser.h    # Minimal parser for canboat analyzer JSON lines
├── src/
│   ├── AnalyzerJsonParser.cpp  # Extracts PGN/src/dst/priority/data from JSON
│   └── bridge_main.cpp         # Demo CLI glueing JSON to NMEA2000
└── README.md
```

## JSON parser caveats

The parser is intentionally tiny: it assumes each input line is a single JSON
object emitted by `analyzer -json` and that the `fields` section contains a
`"Data"` string when the PGN provides raw payload bytes. It ignores the rest of
the fields, so if you need full JSON fidelity consider pulling in a dedicated
JSON library (e.g. `nlohmann/json`) instead.

## Future improvements

- Add a SocketCAN backend so the bridge can forward decoded packets to a CAN
  interface instead of simply printing summaries.
- Teach the parser to deserialize the complete `fields` object, not just the raw
  payload.
- Package the tool as a reusable library that downstream applications can link
  against when integrating canboat captures with NMEA2000-based projects.
