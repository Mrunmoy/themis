<p align="center">
  <img src="assets/banner.png" alt="Themis — Hardware Description &amp; Discovery" width="100%">
</p>

<p align="center">
  <a href="https://github.com/Mrunmoy/themis/actions/workflows/ci.yml"><img src="https://github.com/Mrunmoy/themis/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <img src="https://img.shields.io/badge/version-0.1.0--rc-blue" alt="v0.1.0 release candidate">
  <img src="https://img.shields.io/badge/C%2B%2B-20-blue" alt="C++20">
  <img src="https://img.shields.io/badge/platforms-Cortex--M3%20%7C%20M4%20%7C%20M7%20%7C%20A9-informational" alt="Qualified ARM cores">
  <img src="https://img.shields.io/badge/heap%20alloc-0%20bytes-brightgreen" alt="Allocation-free core">
  <img src="https://img.shields.io/badge/sanitizers-ASan%20%2B%20UBSan%20%2B%20TSan-brightgreen" alt="Sanitizer validation">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-green" alt="MIT-licensed code"></a>
</p>

Standalone C++20, allocation-free, immutable DeviceTree views for embedded software.
Caller-owned DTBs, explicit errors, and no mandatory operating-system or ecosystem dependencies.

**v0.1.0 release candidate — not yet publicly released.**

```cpp
#include <themis/device_tree.hpp>
// dtb must stay alive and unchanged for the lifetime of every derived view.
auto parsed = themis::device_tree::parse(dtb);
if (!parsed) return parsed.status;
auto serial = parsed.value.alias("serial0");
if (!serial) return serial.status;
auto region = serial.value.translated_reg();
if (!region) return region.status;
// The application chooses the appropriate binding and driver for this region.
```

For large trees, optional [caller-provided validation workspace](docs/api.md#optional-validation-workspace)
accelerates duplicate checking while retaining allocation-free, borrowed views.

## Build and install

Requires CMake 3.20+, C++20 and Ninja. Host tests/tooling additionally use Python 3,
DTC and threads; the target library uses none of them.

```sh
scripts/build.sh
# Or a core-only build:
cmake -S . -B build/core -DTHEMIS_BUILD_TESTS=OFF -DTHEMIS_BUILD_TOOLS=OFF
cmake --build build/core
cmake --install build/core --prefix /chosen/prefix
```

Consumers use `find_package(themis 0.1 CONFIG REQUIRED)` and
`target_link_libraries(application PRIVATE themis::themis)`.
`examples/consumer` is configured independently against the installation.
With `arm-none-eabi-g++` and DTC on PATH, `python3 scripts/cross.py` builds eight
installed-package profiles for Cortex-M3/M4/M7/A9, including soft/hard float.

## Standard host pipeline

```sh
build/native/themis-inspect build/native/fixture.dtb
python3 tools/themis.py compile examples/boards/pynq-z2.dts -o build/board.dtb --inspector build/native/themis-inspect
python3 tools/themis.py embed build/board.dtb -o build/board.hpp --inspector build/native/themis-inspect
```

Compilation invokes standard DTC with sorted format-17 output. Embedding validates
with the same core parser before generating an aligned byte array. Identical input
and DTC version produce identical DTBs, checksums, manifests and C++ arrays.
No mandatory YAML, HAL generation or proprietary DTS compiler exists.

## Documentation

- [API and lifetime contract](docs/api.md)
- [Design](docs/design.md)
- [Capabilities and limits](docs/capabilities.md)
- [Workspace implementation and qualification](docs/workspace-qualification.md)
- [Historical R1 qualification](docs/r1-qualification.md)
- [Historical provenance](docs/provenance.md)
- [Standards and hardware references](reference/README.md)

Core code and original tooling are MIT licensed. Retained DTSpec excerpts have
separate Apache-2.0 notices under `reference/`. Hardware descriptions are minimal
discovery fixtures, not complete OS boot descriptions or binding certification.
