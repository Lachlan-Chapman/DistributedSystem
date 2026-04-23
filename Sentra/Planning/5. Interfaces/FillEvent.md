## FillEvent

Fill event currently published by the executor service.

Source proto:

- `proto/fill_event.proto`

Produced by:

- `executor`

Consumed by:

- `portfolio`

## Use

Represents the result of simulated execution.

The current executor always fills orders immediately, so this event is acting as a simplified execution report.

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
	- asset bought or sold, such as `BTC`
- `quote_asset`
	- `string`
	- pricing / payment asset, such as `USDT`
- `action`
	- [[Action]]
	- action that was filled
- `quote_quantity`
	- `double`
	- quote asset amount used or received
- `filled_quantity`
	- `double`
	- filled quantity of base asset
- `fill_price`
	- `double`
	- execution price

## Planned Direction

This should likely become or be replaced by an execution report contract with:

- order ID
- execution ID
- order status
- partial fill quantity
- cumulative filled quantity
- fees
- reject / cancel reason
