# Embedded Crypto Benchmark Suite

Reusable PlatformIO benchmark framework for lightweight cryptographic primitives on constrained MCUs, with a portable benchmark core and target-specific configuration for boards such as the ESP8266 NodeMCU and Arduino Uno.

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
|   `-- timer.h
|-- src/
|   |-- main.cpp
|   |-- benchmark.cpp
|   |-- timer.cpp
|   `-- algorithms/
|       |-- aes_adapter.cpp
|       |-- cmac_adapter.cpp
|       |-- ascon_adapter.cpp
|       |-- siphash_adapter.cpp
|       |-- kmac_adapter.cpp
|       `-- blake3_adapter.cpp
`-- lib/
    |-- ArduinoCrypto/
    |-- TinyCrypt/
    |-- Ascon/
    |-- SipHash/
    |-- XKCP/
    `-- BLAKE3/
```

## Architecture

Every primitive is accessed through the `CryptoAlgorithm` interface in [crypto_algorithm.h](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/include/crypto_algorithm.h:1). The benchmark runner depends only on that interface and injected `BenchmarkCase` descriptors, so new algorithms can be added without modifying the measurement core.

Key design choices:

- Dependency injection through `BenchmarkCase`
- Common timing pipeline in [benchmark.cpp](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/src/benchmark.cpp:1)
- Target-specific timing, memory reporting, and default workload policy centralized in [timer.cpp](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/src/timer.cpp:1)
- No algorithm-specific logic in the runner
- Variable tag sizes are modeled as separate adapter instances
- Warm-up and measurement policy are centralized
- Runtime selection is command-driven instead of compile-time only

## Build Instructions

1. Install [PlatformIO](https://platformio.org/).
2. Place audited upstream implementations into the `lib/` folders listed above, or update the adapter includes to match your chosen verified libraries.
3. Build:

```powershell
cd C:\Users\jdarkness\Documents\JCM\crypto-benchmark
pio run
```

Useful target examples:

- `pio run -e nodemcuv2`
- `pio run -e uno_portable`
- `pio run -e stm32l011_portable`
- `pio run -e nodemcuv2_siphash48_128`

4. Upload:

```powershell
pio run -t upload
```

5. Open serial monitor:

```powershell
pio device monitor -b 115200
```

## Runtime Selection

At boot the firmware prints a short selection menu. If no input is received within the timeout window, it runs `all`.

- `a` or `all`: run all benchmarks
- `1` or `aes`: AES-128
- `2` or `cmac`: AES-128 CMAC
- `3` or `ascon`: Ascon-MAC
- `4` or `siphash24`: SipHash-2-4
- `5` or `siphash128`: SipHash-128
- `8` or `siphash48_128`: SipHash-4-8-128
- `6` or `kmac`: all KMAC128 output-size variants
- `7` or `blake3`: all BLAKE3 keyed output-size variants

Subsets can be entered as comma-separated text, for example `aes,siphash128,blake3`.

On smaller targets like `Arduino Uno`, only the algorithms compiled into that environment are shown in the menu.
The new `STM32L011` environment follows the same idea and currently targets the SipHash family first.

After the benchmark selection, the firmware also prompts for output mode:

- `d` or `detail`: keep the per-algorithm/per-message-size block output and append summary tables
- `s` or `summary`: print summary tables only

Then it prompts for a single message size to benchmark:

- `32`
- `64`
- `128`

Only sizes supported by the active target are shown. For example, `Arduino Uno` currently offers `32` only.

Finally, it prompts for the number of iterations:

- quick options: `100`, `1000`, `10000`
- or any positive integer typed manually

If you do not enter anything, the firmware keeps the target default iteration count.

Each summary table prints one column per selected algorithm or configured output variant for the chosen message size.

## Energy Estimation

Each benchmark report now includes estimated energy per operation using:

`Energy_uJ = average_time_seconds * current_amps * voltage_volts * 1e6`

The default build uses:

- `3.3 V`
- `80.0 mA`

These values are configurable through build flags in [platformio.ini](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/platformio.ini:1):

- `BENCHMARK_SUPPLY_VOLTAGE_VOLTS`
- `BENCHMARK_ACTIVE_CURRENT_MA`

## Reference Implementations Expected

This repository intentionally does not reimplement cryptography.

- `lib/TinyCrypt/`: AES-128 and AES-CMAC
- `lib/ArduinoCrypto/`: fetched as an alternate Arduino-oriented crypto reference set
- `lib/Ascon/`: official Ascon reference implementation
- `lib/SipHash/`: audited SipHash-2-4 implementation
- `lib/XKCP/`: eXtended Keccak Code Package for KMAC128
- `lib/BLAKE3/`: official BLAKE3 implementation

Before first build, verify the header names used by each adapter match the imported library version. The adapter layer is deliberately thin so those integration adjustments stay localized.

## Benchmark Methodology

- Fixed key: `00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F`
- Base message pattern repeats the required challenge `11 22 33 44 55 66 77 88 99 AA BB CC DD EE FF 00`
- Message sizes are target-dependent:
  - ESP8266 default: 8, 16, 32, 64, and 128 bytes
  - Arduino Uno default: 8, 16, and 32 bytes
  - STM32L011 default: 32, 64, and 128 bytes
- Warm-up and timed iteration counts are target-dependent:
  - ESP8266 default: 100 warm-up, 10,000 timed iterations
  - Arduino Uno default: 20 warm-up, 250 timed iterations
  - STM32L011 default: 50 warm-up, 1,000 timed iterations
- Timer source: `micros()`
- Statistics: minimum, maximum, average, sample standard deviation, and operations per second
- Estimated energy per operation from configurable voltage/current assumptions

## Memory Reporting

Flash and RAM usage are no longer printed in the benchmark result stream because they are not useful for timing comparison in the serial report.

If you need memory footprint data:

- use isolated PlatformIO environments per algorithm
- capture flash and RAM from the linker output of `pio run`
- compare those build-time numbers outside the runtime benchmark tables

## How To Add A New Algorithm

1. Add an adapter in `src/algorithms/` implementing `CryptoAlgorithm`.
2. Keep all vendor-specific headers and translation logic inside that adapter.
3. Expose a factory function returning a `CryptoAlgorithm&`.
4. Register a new `BenchmarkCase` in [main.cpp](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/src/main.cpp:1).
5. If the primitive supports variable output lengths, create separate configured adapter instances.

## Porting To STM32L011

Initial STM32L011 support is now present through the `nucleo_l011k4` board environment in [platformio.ini](/C:/Users/jdarkness/Documents/JCM/crypto-benchmark/platformio.ini:1).

Current scope:

- `stm32l011_base`
- `stm32l011_portable`
- isolated SipHash builds for `SipHash-2-4`, `SipHash-128`, and `SipHash-4-8-128`

Next refinements if needed:

- revisit serial baud rate and startup delay for your exact STM32L011 hardware
- add a cycle-counting backend if you need finer timing than `micros()`
- evaluate whether AES/CMAC or Ascon still fit comfortably in flash/RAM on this MCU

## Known Limitations

- External crypto libraries must be added manually before build
- Header names and API calls may require small adapter adjustments based on the exact upstream revision you vendor
- Per-algorithm flash and RAM usage are not isolated in the current single-image approach
- `micros()` resolution on ESP8266 may be too coarse for extremely fast primitives; batching or cycle counters may be needed later
- The current `Arduino Uno` environment is intentionally limited to the SipHash family; the vendored TinyCrypt AES path is not yet validated for AVR word sizes
- The current `STM32L011` environment is intentionally limited to the SipHash family until the larger algorithm set is footprint-validated on 16 KB flash / 2 KB RAM
- BLAKE3 keyed mode natively expects a 256-bit key; this suite pads the required 128-bit benchmark key with zeros to preserve a single benchmark input contract
- Ascon-MAC is currently wired to the official fixed 128-bit tag reference implementation that was fetched into the repository

## Licenses

This benchmark framework should remain separate from the third-party cryptographic code it integrates.

- Keep upstream library licenses in each `lib/<library>/` directory
- Add notices for every vendored dependency before distribution
- Review export-control and product security requirements before embedding benchmarked code into production firmware

## Future Extensions

The architecture is intentionally ready for:

- energy estimation
- CPU cycle counting
- hardware accelerator backends
- randomized challenge generation
- full challenge-response transaction benchmarking
