### Current Repo Structure

Mono repo with multiple independent C++ services wired together with local IPC.

- `CMakeLists.txt`
- `Sentra/`
	- `Implementation/`
		- `0. Plan Of Implementation Plan.md`
		- `1. Message Contracts.md`
		- `3. Topology.svg`
	- `Planning/`
		- `1. Product Goal.md`
		- `2. Capabilities.md`
		- `3. Architecture.md`
		- `4. Modules.md`
		- `5. Interfaces.md`
		- `5. Interfaces/`
		- `6. Non Functional Requirements.md`
		- `7. Infrastructure/`
		- `8. Milestones.md`
		- `9. Test Choices.md`
- `configs/`
- `data/`
	- `binance/`
		- `BTCUSD-10-bar.csv`
		- `BTCUSD-1m-2026-01.csv`
		- `BTCUSD-test.csv`
- `proto/`
	- `action.proto`
	- `fill_event.proto`
	- `market_event.proto`
	- `order_event.proto`
	- `portfolio_snapshot.proto`
	- `risk_event.proto`
	- `rpc_request.proto`
	- `signal_event.proto`
- `scripts/`
	- `run_local.sh`
- `src/`
	- `core/`
		- `ipc/`
			- `pipeline/`
			- `rpc/`
			- `socket/`
		- `market/`
		- `time/`
	- `services/`
		- `debugger/`
		- `executor/`
		- `market/`
		- `order/`
		- `portfolio/`
		- `risk/`
		- `signal/`
- `var/`
	- `log/`
	- `run/`
		- `sockets/`

### Top Level

- `CMakeLists.txt` - builds protobuf schemas, shared libraries, and service binaries.
- `Sentra/` - Obsidian project notes, planning docs, implementation notes, and diagrams.
- `configs/` - reserved for future runtime/config-driven wiring.
- `data/` - local market data used for replay/testing.
- `proto/` - protobuf message contracts shared between services.
- `scripts/` - local orchestration scripts.
- `src/` - C++ source code.
- `var/` - runtime logs, pid files, and Unix socket files.
- `build/` - generated CMake build output. Not source.

### Source Layout

#### Core

`src/core/` contains shared infrastructure used by services.

- `src/core/ipc/socket/` - Unix socket wrappers and socket path resolution.
- `src/core/ipc/pipeline/` - pipeline channel abstraction for service-to-service message flow.
- `src/core/ipc/rpc/` - request/response RPC client/server abstraction.
- `src/core/market/` - shared market concepts such as assets, symbols, and market bars.
- `src/core/time/` - shared time helpers.

#### Services

`src/services/` contains independent process entry points and service-local logic.

- `debugger/` - debug server/client and debug protocol.
- `market/` - reads Binance CSV data and publishes `MarketEvent`.
- `signal/` - consumes market events and emits strategy signals.
- `risk/` - applies risk checks to signals and emits approved risk events.
- `order/` - converts approved risk events into order events.
- `executor/` - simulates execution and emits fill events.
- `portfolio/` - tracks balances and serves portfolio snapshots over RPC.

### Runtime Layout

- `var/log/` - service logs and debugger output.
- `var/run/` - pid files and runtime state.
- `var/run/sockets/` - Unix domain socket files created by services.

These runtime files are generated while running the system and should not be treated as source.

### Current Pipeline

- `market`
	- publishes `MarketEvent`
- `signal`
	- consumes `MarketEvent`
	- publishes `SignalEvent`
- `risk`
	- consumes `SignalEvent`
	- calls `portfolio` over RPC for a `PortfolioSnapshot`
	- publishes `RiskEvent` when approved
- `order`
	- consumes `RiskEvent`
	- publishes `OrderEvent`
- `executor`
	- consumes `OrderEvent`
	- publishes `FillEvent`
- `portfolio`
	- consumes `FillEvent`
	- serves `PortfolioSnapshot` over RPC

Current side-channel:

- `risk` -> `portfolio`
	- request/response RPC
	- currently used for snapshot checks before approving an action

### Planned But Not Present Yet

- `tests/` - automated unit/integration/end-to-end tests.
- richer `configs/` - config-driven pipeline wiring and service settings.
- execution reports / order lifecycle contracts.
- portfolio reservation contracts.
- paper exchange / live exchange adapters.
- persistence and reporting storage.
