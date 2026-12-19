# Cross-Venue Arbitrage Feed

A small C++17 market-data processing engine that replays normalized Level 2 order-book updates from multiple venues and reports fee-adjusted cross-venue arbitrage opportunities.

The repository is designed to build and run deterministically without exchange credentials or network access. The included sample dataset is executed by the test suite and GitHub Actions.

## What it does

1. Parses normalized L2 snapshots and incremental updates from JSON Lines (JSONL).
2. Maintains one in-memory order book per exchange.
3. Calculates executable VWAP for a configured order quantity, consuming multiple price levels when necessary.
4. Applies each venue's taker fee to the buy and sell legs.
5. Emits opportunities as JSON Lines, including the estimated net profit and net return.

The detector only reports an opportunity when both books contain enough depth for the configured quantity.

## Build

Requirements: CMake 3.16+, a C++17 compiler, and the nlohmann-json development package.

### Ubuntu / Debian

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake nlohmann-json3-dev

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### Windows with vcpkg

```powershell
vcpkg install nlohmann-json
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Replay the sample feed

From the repository root:

```bash
./build/arbitrage_engine --replay data/sample_l2.jsonl --config config/fees_and_sizes.json
```

Each opportunity is printed as one JSON object. Replay statistics are written to stderr.

The default paths are the sample dataset and configuration shown above, so this also works:

```bash
./build/arbitrage_engine
```

## Input format

Each line is one normalized market update:

```json
{
  "timestamp_ms": 1710000000000,
  "exchange": "OKX",
  "symbol": "BTC-USDT",
  "type": "snapshot",
  "bids": [["100.80", "2.0"], ["100.50", "3.0"]],
  "asks": [["101.00", "2.0"], ["101.20", "3.0"]]
}
```

- `type` is `snapshot` or `delta`. It defaults to `snapshot`.
- Each price level is `[price, quantity]`. JSON numbers and numeric strings are accepted.
- A snapshot replaces the existing book.
- A delta changes only the listed levels. A quantity of zero removes a level.
- A snapshot must be received for an exchange before its deltas are applied.
- All prices and quantities must be finite, prices must be positive, and quantities cannot be negative.

A venue-specific adapter can translate an exchange's native messages into this normalized schema. The current repository validates the processing engine with replay data; it does **not** claim to connect directly to exchange endpoints or place orders.

## Configuration

`config/fees_and_sizes.json` contains taker fees as decimal fractions, configured order quantities per symbol, and the minimum net return threshold in percent.

For example, a fee of `0.001` means 0.10%. The threshold `0.1` means 0.10% net return after both venue fees.

## Tests and continuous integration

The test suite covers parsing, snapshot and delta handling, multi-level VWAP, fee-adjusted detection, and a sample end-to-end replay. GitHub Actions builds the project and runs these checks on pushes and pull requests.

## Scope and assumptions

- This is a market-data analysis and signal-generation project, not an execution system.
- The detector assumes taker fees supplied in the configuration. Funding, rebates, transfer costs, market impact beyond displayed depth, and exchange-specific order constraints are not modeled.
- Replay timestamps are retained for traceability. No latency or throughput claim is made by the sample benchmark.
- Live exchange connectivity requires a separate adapter for each venue and should be validated independently against its official feed protocol.
