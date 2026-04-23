## Tech Stack

## Core Stack

- C++23
- CMake
- Protobuf
- Unix domain sockets
- local multi-process services

## C++23

Used for the main Sentra services and shared libraries.

Why:

- strong typing
- modern standard library features
- good fit for systems programming
- enough performance headroom for replay and live trading work

## CMake

Used for building all service binaries and shared libraries.

Why:

- handles multiple binaries cleanly
- integrates protobuf generation
- standard C++ build tooling
- better fit than custom scripts as the repo grows

## Protobuf

Used for service message contracts.

Why:

- generated typed messages
- explicit schema files
- efficient binary transport
- safer than loose text formats for core events

## Unix Domain Sockets

Used for local IPC between services.

Why:

- local and lightweight
- supports separate process boundaries
- works for pipeline and RPC patterns
- keeps the system visible while it is still early

## Later Additions

- SQLite or another local store for persistence
- Python analysis scripts
- plotting / reporting tools
- live exchange API adapter
- structured config files
