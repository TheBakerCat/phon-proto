# phon-proto

[![build](https://img.shields.io/github/actions/workflow/status/thebakercat/phon-proto/ci.yml?style=flat-square&label=build)](https://github.com/TheBakerCat/phon-proto/actions/workflows/ci.yml)
[![release](https://img.shields.io/github/v/release/thebakercat/phon-proto?style=flat-square&color=555)](https://github.com/TheBakerCat/phon-proto/releases)
[![license](https://img.shields.io/badge/license-BSD--3--Clause-555?style=flat-square)](LICENSE)
[![Telegram](https://telegram-badge.vercel.app/api/telegram-badge?channelId=@thebakerc_at&style=flat-square)](https://t.me/thebakerc_at)

> [!NOTE]
> Most of this codebase was written with AI. If you find this unacceptable and are experiencing butthurt, feel free to leave this repository and write your own absolutely true implementation.

Shared header-only protocol definitions used by [phon-fw](https://github.com/TheBakerCat/phon-fw) and [libphon](https://github.com/TheBakerCat/libphon).

## Headers

- [`include/phon/proto/protocol.h`](include/phon/proto/protocol.h) — umbrella header
- [`include/phon/proto/gatt_wire.h`](include/phon/proto/gatt_wire.h) — BLE GATT UUIDs, framing, opcodes, telemetry, and CRC-16 helpers
- [`include/phon/proto/smart_anc_wire.h`](include/phon/proto/smart_anc_wire.h) — Smart ANC and fit-check structs
- [`include/phon/proto/ota_wire.h`](include/phon/proto/ota_wire.h) — `.phonota` container, bank header, and rollback/DFU tokens
- [`include/phon/proto/crash_wire.h`](include/phon/proto/crash_wire.h) — crash record format
- [`include/phon/proto/beacon_wire.h`](include/phon/proto/beacon_wire.h) — BLE beacon payload layout

Full wire specification: [`docs/PROTOCOL.md`](docs/PROTOCOL.md).

## Build & test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Integration

CMake:

```cmake
find_package(phon-proto CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE phon::proto)
```

SwiftPM: add this repository as a dependency and link the `PhonProto` target.

## License

BSD-3-Clause. See [`LICENSE`](LICENSE).
