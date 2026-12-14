# phon-proto

Single source of truth for the **Phon** BLE GATT, Smart ANC, Dual-Bank OTA, Crash Dump, and BLE Beacon wire protocol.

Pure **C11** and **C++20** standalone header-only library with zero firmware-internal or host-framework dependencies.

## Headers

| Header | Contents |
| :--- | :--- |
| [`include/phon/proto/protocol.h`](include/phon/proto/protocol.h) | Umbrella header including all protocol definitions |
| [`include/phon/proto/gatt_wire.h`](include/phon/proto/gatt_wire.h) | 128-bit UUIDs, `"PH"` v1 frame envelope, 28 opcodes, 9 telemetry events, status codes, PEQ/Audio/Ecosystem constants, inline `CRC-16/CCITT-FALSE` & `CRC-16/XMODEM` |
| [`include/phon/proto/smart_anc_wire.h`](include/phon/proto/smart_anc_wire.h) | 24-byte Smart ANC config & telemetry wire structs, 4-byte/12-byte Fit Calibration command & response structs |
| [`include/phon/proto/ota_wire.h`](include/phon/proto/ota_wire.h) | 128-byte `.phonota` container header, 32-byte `h1000` bank header, 32-byte tentative boot guard (`PHTB`), rollback/DFU tokens |
| [`include/phon/proto/crash_wire.h`](include/phon/proto/crash_wire.h) | 128-byte `PHON` crash dump record layout & CRC-16/XMODEM span |
| [`include/phon/proto/beacon_wire.h`](include/phon/proto/beacon_wire.h) | 13-byte `0x464F` BLE manufacturer beacon AD structure & flag bits |

## Building & Testing

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### CMake Consumption

```cmake
find_package(phon-proto CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE phon::proto)
```

### Swift Package Manager Consumption

Add this repository as a package dependency and link the `PhonProto` C header target (`Package.swift`).

## Documentation

See [`docs/PROTOCOL.md`](docs/PROTOCOL.md) for the wire specification.

## License

Licensed under the **3-Clause BSD License** (`BSD-3-Clause`). See [`LICENSE`](LICENSE).
