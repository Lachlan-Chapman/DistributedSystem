## RiskEvent

Approved risk decision published by the risk service.

Source proto:

- `proto/risk_event.proto`

Produced by:

- `risk`

Consumed by:

- `order`

## Use

Represents a signal that has passed risk checks and is allowed to become an order.

Risk may modify size or reject the signal entirely. Only approved decisions should become `RiskEvent`.

## Fields

- `sequence`
	- `uint64`
	- service-local message sequence
- `event_time_ms`
	- `uint64`
	- event timestamp in milliseconds
- `symbol`
	- `string`
	- traded instrument, such as `BTCUSDT`
- `base_asset`
	- `string`
	- asset being bought or sold, such as `BTC`
- `quote_asset`
	- `string`
	- pricing / payment asset, such as `USDT`
- `reference_price`
	- `double`
	- price used for risk sizing
- `action`
	- [[Action]]
	- approved action
- `quantity`
	- `double`
	- approved quantity of base asset

## Planned Direction

Risk decisions may later include:

- source signal ID
- decision ID
- rejection reason
- reservation ID
- approved notional
- risk rule metadata
