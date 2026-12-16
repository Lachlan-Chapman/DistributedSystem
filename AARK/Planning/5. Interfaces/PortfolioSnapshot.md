## PortfolioSnapshot

Portfolio state snapshot returned by the portfolio service.

Source proto:

- `proto/portfolio_snapshot.proto`

Produced by:

- `portfolio`

Consumed by:

- `risk`
- reporting later

## Use

Represents the portfolio state at a point in time.

Currently this is used by risk to check whether a buy or sell can be allowed.

## Fields

- `sequence`
	- `uint64`
	- service-local message sequence
- `event_time_ms`
	- `uint64`
	- snapshot timestamp in milliseconds
- `balances`
	- `map<string, double>`
	- asset code to balance amount
	- example: `USDT -> 1250.0`, `BTC -> 0.1`

## Planned Direction

Portfolio snapshots should later include:

- available balances
- reserved balances
- positions
- average entry price
- realised PnL
- unrealised PnL
- open reservations
