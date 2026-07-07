# Embedded Crypto Benchmark Suite

Pure-C fork of the original embedded crypto benchmark project, maintained in branch `codex/c-pure`.

This variant keeps the same benchmark goals and PlatformIO workflow, but removes the project-side C++ benchmark framework and adapter layer in favor of a C-only implementation. It is intended for portability reviews, smaller embedded toolchains, and projects that want to avoid custom C++ in the benchmark harness.

## What This Branch Is

- A fork of the original benchmark structure for the `CryptoChecker` repository
- A pure-C benchmark core, menu flow, and adapter layer
- Still based on external audited crypto implementations in `lib/`
- Still built with PlatformIO for boards such as ESP8266 NodeMCU, Arduino Uno, and STM32L011

## Included Benchmarks

- AES-128
- AES-128 CMAC
- Ascon-MAC
- SipHash-2-4
- SipHash-128
- SipHash-4-8-128
- KMAC128
- BLAKE3 keyed mode

## Project Layout

```text
crypto-benchmark/
|-- platformio.ini
|-- README.md
|-- include/
|   |-- crypto_algorithm.h
|   |-- benchmark.h
|   |-- platform_io.h
|   `-- timer.h
|-- src/
|   |-- main.c
|   |-- main_base.c
|   |-- main_stm32l011.c
|   |-- benchmark.c
|   |-- platform_io.c
|   |-- timer.c
|   `-- algorithms/
|       |-- aes_adapter.c
|       |-- cmac_adapter.c
|       |-- ascon_adapter.c
|       |-- siphash_adapter.c
|       |-- kmac_adapter.c
|       `-- blake3_adapter.c
`-- lib/
    |-- ArduinoCrypto/
    |-- TinyCrypt/
    |-- Ascon/
    |-- SipHash/
    |-- XKCP/
    `-- BLAKE3/
```

## Architecture

Every primitive is exposed through the C interface declared in [crypto_algorithm.h](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/include/crypto_algorithm.h:1). The benchmark runner in [benchmark.c](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/src/benchmark.c:1) only depends on that interface plus `BenchmarkCase` descriptors.

This branch replaces the old project-side C++ classes with:

- plain C structs
- function-pointer based algorithm adapters
- a C-only runtime menu and report pipeline
- a small platform abstraction layer in [platform_io.c](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/src/platform_io.c:1)

Key design choices:

- No custom C++ in the benchmark framework
- Common timing and statistics pipeline in [benchmark.c](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/src/benchmark.c:1)
- Target-specific timing, memory policy, and workload defaults in [timer.c](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/src/timer.c:1)
- Thin algorithm adapters in `src/algorithms/`
- Runtime selection through serial input
- Variable tag sizes modeled as separate configured adapters

## Build Instructions

1. Install [PlatformIO](https://platformio.org/).
2. Place the expected audited upstream implementations into the `lib/` folders, or adapt the includes if your local copies use different paths.
3. Build from this branch:

```powershell
cd C:\Users\jdarkness\Documents\JCM\crypto-benchmark
C:\Users\jdarkness\.platformio\penv\Scripts\pio.exe run
```

Useful examples:

- `pio run -e nodemcuv2`
- `pio run -e nodemcuv2_base`
- `pio run -e uno_base`
- `pio run -e uno_portable`
- `pio run -e stm32l011_base`
- `pio run -e stm32l011_portable`

Upload example for NodeMCU:

```powershell
C:\Users\jdarkness\.platformio\penv\Scripts\pio.exe run -e nodemcuv2 -t upload --upload-port COM6
```

Open serial monitor:

```powershell
C:\Users\jdarkness\.platformio\penv\Scripts\pio.exe device monitor -p COM6 -b 115200
```

## Runtime Selection

At boot the firmware prints a selection menu. If no input is received before timeout, it falls back to `all`.

- `a` or `all`: run all benchmarks
- `1` or `aes`: AES-128
- `2` or `cmac`: AES-128 CMAC
- `3` or `ascon`: Ascon-MAC
- `4` or `siphash24`: SipHash-2-4
- `5` or `siphash128`: SipHash-128
- `8` or `siphash48_128`: SipHash-4-8-128
- `6` or `kmac`: all KMAC128 variants
- `7` or `blake3`: all BLAKE3 keyed variants

Subsets can be entered as comma-separated text such as `aes,siphash128,blake3`.

After algorithm selection, the firmware prompts for:

- output mode: `detail` or `summary`
- one message size: `32`, `64`, or `128`
- iteration count: quick presets `100`, `1000`, `10000`, or any positive integer

Smaller targets only show the algorithms and message sizes compiled into that environment.

## Benchmark Methodology

- Fixed key: `00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F`
- Base message pattern repeats `11 22 33 44 55 66 77 88 99 AA BB CC DD EE FF 00`
- Message-size defaults are target-dependent
- Warm-up and measured iteration defaults are target-dependent
- Timer source is `micros()` or the target-equivalent backend
- Statistics include minimum, average, maximum, sample standard deviation, and operations per second
- Estimated energy per operation is derived from configured voltage/current assumptions

## Energy Estimation

The report includes estimated energy per operation:

`Energy_uJ = average_time_seconds * current_amps * voltage_volts * 1e6`

Default build assumptions:

- `3.3 V`
- `80.0 mA`

These are configurable in [platformio.ini](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/platformio.ini:1) with:

- `BENCHMARK_SUPPLY_VOLTAGE_VOLTS`
- `BENCHMARK_ACTIVE_CURRENT_MA`

## Memory Reporting

Flash and RAM usage are not printed in the runtime benchmark stream.

If you need footprint numbers:

- build isolated environments per algorithm
- capture linker output from `pio run`
- compare build-time flash and RAM outside the serial benchmark report

## Expected External Implementations

This repository does not try to reimplement cryptography from scratch.

- `lib/TinyCrypt/`: AES-128 and AES-CMAC
- `lib/ArduinoCrypto/`: alternate Arduino-oriented crypto reference set
- `lib/Ascon/`: official Ascon reference implementation
- `lib/SipHash/`: audited SipHash implementations
- `lib/XKCP/`: XKCP for KMAC128
- `lib/BLAKE3/`: official BLAKE3 implementation

Before the first build, confirm the headers used by the adapters match the imported upstream revision.

## How To Add A New Algorithm In This Branch

1. Add a new C adapter in `src/algorithms/`.
2. Implement the `CryptoAlgorithm` struct and compute callback.
3. Keep vendor-specific integration inside that adapter.
4. Expose a factory function returning `const CryptoAlgorithm*`.
5. Register it in [main.c](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/src/main.c:1).

## Branch Notes

This branch exists specifically to keep the benchmark harness in pure C.

That means:

- the project benchmark code is C-only
- external dependencies may still internally contain C++ if a framework brings them in
- PlatformIO frameworks such as Arduino core code are not rewritten here
- the scope of this fork is the benchmark suite itself, not the whole vendor ecosystem

## Known Limitations

- External crypto libraries still need to be provided manually
- Upstream library API details may require small adapter changes
- Per-algorithm flash and RAM numbers are still obtained from isolated builds, not runtime output
- `Arduino Uno` portable configurations remain very tight in RAM
- `STM32L011` portable configurations remain very tight in flash
- BLAKE3 keyed mode natively expects a 256-bit key; this suite zero-pads the shared 128-bit benchmark key

## Licenses

Keep third-party licenses with each imported upstream library in `lib/<library>/`.

Before redistribution:

- preserve upstream notices
- review product-security constraints
- review export-control implications where applicable

