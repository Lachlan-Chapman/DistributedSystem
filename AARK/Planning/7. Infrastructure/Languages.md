## Languages

## C++

Decision:

- use for the main trading system

Why:

- strong typing for service contracts and domain logic
- good support for processes, sockets, and low-level control
- suitable for market data, risk, order handling, execution, and portfolio logic
- useful path for becoming stronger at senior C++ systems work

Used for:

- market service
- signal service
- risk service
- order service
- executor service
- portfolio service
- debugger service
- shared core libraries

## Python

Decision:

- use later for tooling, not the hot path

Why:

- fast to write for analysis and reporting
- good plotting and data tooling ecosystem
- useful for offline research and test helpers

Good uses:

- offline analysis
- plotting
- report generation
- test data generation
- run summaries

Not currently used for:

- live service hot path
- order execution
- portfolio accounting
