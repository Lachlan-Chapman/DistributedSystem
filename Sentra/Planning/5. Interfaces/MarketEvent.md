## MarketEvent

Market data event published by the market service.

Source proto:

- `proto/market_event.proto`

Produced by:

- `market`

Consumed by:

- `signal`
- `portfolio` later for unrealised PnL
- `paper exchange` later for simulated fills

## Use

Represents one normalised market data update.

The current implementation uses Binance-style kline CSV rows, so each `MarketEvent` represents one OHLCV candle.

## Fields

- `sequence`
	- `uint64`
	- service-local message sequence
- `event_time_ms`
	- `uint64`
	- event timestamp in milliseconds
- `venue`
	- `string`
	- source venue or exchange
- `symbol`
	- `string`
	- traded instrument, such as `BTCUSDT`
- `open`
	- `double`
	- candle open price
- `high`
	- `double`
	- candle high price
- `low`
	- `double`
	- candle low price
- `close`
	- `double`
	- candle close price
- `volume`
	- `double`
	- traded volume for the candle

## Planned Direction

Market data will likely split into more specific event types later:

- kline / candle events
- trade events
- book ticker events
- order book updates
