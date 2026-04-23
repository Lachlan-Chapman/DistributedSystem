## IPC

Sentra currently uses Unix domain sockets with length-framed protobuf payloads.

This keeps the services as separate processes while still using local, low-overhead communication.

## Current Choices

### Unix Domain Sockets

Decision:

- use

Why:

- local process-to-process communication
- supports the current pipeline and RPC patterns
- works well with separate service binaries
- keeps service boundaries explicit
- easier to inspect and own than a larger messaging framework right now

Tradeoffs:

- routing is manual
- service startup order matters
- reconnect behaviour is not mature yet
- pub/sub fanout is not solved yet

### Protobuf

Decision:

- use

Why:

- typed message contracts
- compile-time schema generation
- efficient binary payloads
- safer than ad hoc JSON or raw strings
- works well across services

Tradeoffs:

- not human-readable without tooling
- schema changes need care
- extra setup through CMake and generated files

## Current Patterns

### Pipeline Channel

Used for one-way service flow:

- `market -> signal`
- `signal -> risk`
- `risk -> order`
- `order -> executor`
- `executor -> portfolio`

### RPC

Used for request / response calls:

- `risk -> portfolio`

Current use:

- request [[../5. Interfaces/PortfolioSnapshot]]

Planned use:

- reserve buy
- reserve sell
- release reservation
- settle / reconcile order state

## Deferred Choices

### POSIX Pipes / Named Pipes

Decision:

- do not use

Why:

- too linear for the system Sentra is becoming
- weak fit for request / response
- awkward for fanout and service lifecycle

### ZeroMQ

Decision:

- not yet

Why:

- useful later if routing and pub/sub become painful
- too much hidden behaviour for the current learning / visibility goal

### JSON

Decision:

- do not use for core service contracts

Why:

- flexible but too easy to drift
- weaker contract safety
- more parsing overhead

JSON may still be useful later for config files or debug output.
