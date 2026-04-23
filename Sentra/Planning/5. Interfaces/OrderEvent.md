## OrderEvent

Executable order event published by the order service.

Source proto:

- `proto/order_event.proto`

Produced by:

- `order`

Consumed by:

- `executor`

## Use

Represents an approved trading decision transformed into the structure the executor needs.

The order service is the right place to introduce order identity and order-facing metadata.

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
	- price used when building the order
- `action`
	- [[Action]]
	- buy, sell, or hold
- `quantity`
	- `double`
	- requested order quantity of base asset

## Planned Direction

Order events should gain:

- order ID
- source risk decision ID
- order type
- limit price
- time in force
- order status
