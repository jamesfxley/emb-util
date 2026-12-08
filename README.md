# emb-util

[![CI](https://github.com/jamesfxley/emb-util/actions/workflows/ci.yml/badge.svg)](https://github.com/jamesfxley/emb-util/actions/workflows/ci.yml)

Header-only C++20 utilities shared between firmware repositories for Cortex-M0+ and
Cortex-M33 microcontrollers such as the Raspberry Pi Pico's RP2040 and RP2350,
free of any Pico SDK, RTOS or network-stack dependency. The same headers compile
for a host test build and for a cross-compiled firmware image.

The library is the shared base layer of the repositories that use it. A utility belongs here when two or
more repositories have each written their own version of it.

| Module | Target | What it holds |
|---|---|---|
| `bytes` | `emb_util::bytes` | Big- and little-endian integer access over byte spans, and `as_bytes` |
| `heap` | `emb_util::heap` | `HeapWatermark`, which measures heap growth after initialisation |
| `containers` | `emb_util::containers` | `FixedString`, `FlatMap`, `RingBuffer` and its wrap arithmetic. The containers have fixed capacity, and an insert into a full one fails instead of evicting an element |
| `publish` | `emb_util::publish` | `Published<T, Strategy>`, which carries a value between an interrupt handler and mainline in either direction |
| `testing` | `emb_util::testing` | An allocation-counting harness for showing that a path allocates nothing. The umbrella header does not include it |
| `result` | `emb_util::result` | `Result<T, E>` for fallible returns, and `Callback` for non-owning notification |

## Quick start

Via FetchContent:

```cmake
include(FetchContent)
FetchContent_Declare(emb_util
    GIT_REPOSITORY https://github.com/jamesfxley/emb-util.git
    GIT_TAG v0.2.0)
FetchContent_MakeAvailable(emb_util)

target_link_libraries(my_target PRIVATE emb_util::core)
```

Or against an installed package:

```cmake
find_package(emb_util REQUIRED)
target_link_libraries(my_target PRIVATE emb_util::core)
```

Then:

<!-- example: readme_heap_watermark -->
```cpp
#include "emb_util/emb_util.hpp"

// Armed once initialisation is complete, read whenever you report status.
void on_init_complete(emb_util::HeapWatermark& watermark) { watermark.arm(); }

// A growth of 0 is a clean run only when the watermark is armed and the heap
// can be read here, so report all three.
struct HeapStatus {
    bool armed;
    bool measuring;
    std::size_t growth_bytes;
};

HeapStatus heap_status(const emb_util::HeapWatermark& watermark) {
    return {.armed = watermark.armed(),
            .measuring = emb_util::HeapWatermark::measuring(),
            .growth_bytes = watermark.growth_bytes()};
}
```

`HeapWatermark` is a proxy. It reports steady-state heap growth and its size.
[The usage guide](docs/usage-guide.md#what-the-number-means-and-what-it-does-not)
says what a reading of 0 can and cannot mean.

## Layout

[docs/architecture.md](docs/architecture.md) lists every header, with one
module to a directory, and states what belongs in this library.

## Building & tests

The development container holds every native tool that the gates need,
including `arm-none-eabi-gcc`. `.devcontainer/devcontainer.json` builds it from
`.devcontainer/Dockerfile`, so open the repository in its dev container to use
it, and run `python3 dev.py toolchain install --profile tests` once to prepare
the Python tools. The `infra/` git submodule
([House](https://github.com/jamesfxley/house)) carries the gates, the CMake
helpers and the pinned guides. Clone with
`git clone --recurse-submodules`, or run `git submodule update --init --recursive`
after a plain clone.

```sh
python3 dev.py check          # every gate; a change is done when this is green
python3 dev.py build          # clean build and test of every enabled tree
python3 dev.py lint           # clang-tidy; blocking
```

Host tests exercise the portable contracts. `tests/firmware/` compiles and
links the headers for Cortex-M33 and Cortex-M0+, and the `footprint` gate holds
each linked header probe to 8 KiB of static RAM and 32 KiB of flash. No test
runs on a target; [future work](docs/future-work.md) records that gap.

Cross-compiling the headers, with `arm-none-eabi-gcc` on `PATH`:

```sh
python3 dev.py build --tree cross-m33
python3 dev.py build --tree cross-m0plus
```

## Documentation

- [Documentation index](docs/README.md): what each document is for.
- [Orientation](docs/orientation.md): how the repository is laid out, and the
  traps it contains.
- [Contributing](CONTRIBUTING.md): how a change is made and when it is done.
- [Technical specification](docs/technical-specification.md): the normative
  document, with the requirements, their pass criteria and the traceability
  matrix.
- [Architecture](docs/architecture.md): the header-only structure, the two
  byte-order families, the mallinfo proxy, the two libc spellings, what belongs
  in the library and the limits that the caller owns.
- [Usage guide](docs/usage-guide.md): linking the library and using each module,
  covering byte order, publication strategy, `Result` and its error convention,
  the fixed-capacity containers, the heap watermark and the allocation harness.
- [Standing deviations](docs/deviations.md): scope-wide rule suppressions and
  their review dates.
- [Releases](https://github.com/jamesfxley/emb-util/releases): what changed in
  each release and what to change in your code when an API broke.

## Releases

Versioning follows
[EN-06.1](infra/standard/engineering/06-release-and-versioning.md). The
notes on each [release](https://github.com/jamesfxley/emb-util/releases) record
what changed and, for a break, what to change in your own code (EN-06.3).

The test suite checks the advertised version in `emb_util.hpp` against
`project(VERSION ...)`, so the two cannot drift (EN-06.2).

## AI-assisted development

This project is developed with AI assistance. Design decisions, review and
acceptance are human; an AI agent writes and refactors code under direction and
against a written engineering standard. Every change passes the repository's own
gates (build, tests, formatter, linter and deviation counts) before it lands.

This section is a disclosure and gives no warranty. The terms in
[LICENSE](LICENSE) apply unchanged, including its disclaimer of warranties.

## Development configuration

`house.toml` selects the pinned House platform in `infra/`, the package modes,
the two cross trees, the footprint gate, the CI jobs and the list of synced
files. `AGENTS.md` routes to the guides in `infra/`.

`python3 dev.py sync` writes the root tool files, the CI workflow,
`.devcontainer/devcontainer.json` and `cmake/house_bootstrap.cmake`, which
selects one House context for CMake builds: a parent build's, else `infra/`,
else one fetch of the pinned release. `.devcontainer/seccomp.json` is Docker
Engine 29.8.2's default seccomp profile plus one rule that allows
`personality(ADDR_NO_RANDOMIZE)`. ThreadSanitizer re-executes itself with that
flag, and Docker's default profile refuses it, so the development container
runs with this profile. It is not generated; taking a newer engine's default
means adding the same rule to it. This repository owns `tests/.clang-tidy`,
which layers on the root `.clang-tidy`, and `repo_tools/`, which holds its
House extensions.
