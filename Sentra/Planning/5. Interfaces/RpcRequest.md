## RpcRequest

Request message used for service-to-service RPC calls.

Source proto:

- `proto/rpc_request.proto`

Produced by:

- `risk`

Consumed by:

- `portfolio`

## Use

Currently used by risk to request a portfolio snapshot from portfolio.

## Fields

- `caller`
	- `string`
	- service or process making the request
- `procedure`
	- `Procedure`
	- requested RPC procedure

## Procedure Values

- `PROCEDURE_UNSPECIFIED = 0`
	- default / invalid procedure
- `PORTFOLIO_SNAPSHOT = 1`
	- request current [[PortfolioSnapshot]]

## Planned Direction

RPC contracts should expand to support:

- reserve buy
- reserve sell
- release reservation
- settle order / fill
- richer response messages with accepted / rejected state
