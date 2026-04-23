## Action

Shared enum used to describe the trading side or decision.

Source proto:

- `proto/action.proto`

Used by:

- [[SignalEvent]]
- [[RiskEvent]]
- [[OrderEvent]]
- [[FillEvent]]

## Values

- `ACTION_UNSPECIFIED = 0`
	- default / invalid action
- `BUY = 1`
	- buy base asset using quote asset
- `SELL = 2`
	- sell base asset into quote asset
- `HOLD = 3`
	- explicit no-action decision

## Notes

`Action` is currently simple and shared across multiple stages.

Later, order lifecycle should not be modelled with `Action`. Order status should become its own enum.
