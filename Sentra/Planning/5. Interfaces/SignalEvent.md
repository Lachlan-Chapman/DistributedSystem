## SignalEvent

Strategy intent event published by the signal service.

Source proto:

- `proto/signal_event.proto`

Produced by:

- `signal`

Consumed by:

- `risk`

## Use

Represents what the strategy wants to do based on current market data.

A signal is an opinion, not an order. It cannot directly mutate portfolio state or action the market.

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
- `reference_price`
	- `double`
	- price used by the strategy when creating the signal
- `action`
	- [[Action]]
	- strategy intent: buy, sell, or hold

## Planned Direction

Signals may later include:

- strategy ID
- reason
- confidence
- desired quantity
- target position
