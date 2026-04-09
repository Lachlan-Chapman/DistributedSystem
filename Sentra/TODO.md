# IPC / Pipeline Refactor TODO

- [ ] Refactor `ServerSocket` so lifecycle is explicit:
  - `bind(...)`
  - `listen(...)`
  - `accept_client()`

- [ ] Keep blocking behavior out of setup/construction paths.

- [ ] Keep `ClientSocket` connection as an explicit step, not hidden inside higher-level creation.

- [ ] Rework `PipelineChannel` away from full static creation.

- [ ] Make `PipelineChannel` a staged object with explicit methods for:
  - bind/listen upstream
  - accept upstream
  - connect downstream
  - receive messages
  - send messages

- [ ] Keep `bind_and_listen(...)` combined if desired, but remove `accept()` from setup.

- [ ] Rework RPC into staged `RpcClient` and `RpcServer` objects.

- [ ] Make `RpcServer` lifecycle explicit:
  - bind
  - listen
  - accept client
  - receive request
  - send response

- [ ] Make `RpcClient` lifecycle explicit:
  - construct
  - connect
  - send request
  - receive response

- [ ] Remove or reduce static factory helpers where they no longer match the actual staged lifecycle.

- [ ] Stop treating transport objects as “fully ready” at creation time when they are not.

- [ ] Reduce active topology to the smallest useful slice:
  - `market -> risk`
  - `risk -> portfolio` via RPC

- [ ] Stub intermediate event behavior where needed instead of refactoring the entire chain at once.

- [ ] Simplify `portfolio` responsibilities for now:
  - host RPC server
  - return snapshot
  - delay extra pipeline complexity until RPC path is stable

- [ ] Simplify `risk` responsibilities for now:
  - receive input/stub event
  - request `PortfolioSnapshot`
  - make simple decision

- [ ] Update `portfolio/main.cpp` to staged startup:
  - construct objects
  - bind/listen server-side endpoints
  - enter runtime
  - accept/process explicitly

- [ ] Update `risk/main.cpp` to staged startup:
  - construct pipeline/RPC objects
  - connect explicitly
  - process after connections are available

- [ ] Update any remaining service `main.cpp` files that still assume blocking `create(...)` means “fully connected and ready”.

- [ ] Add logging around every transport stage:
  - starting
  - binding
  - listening
  - accepting
  - connecting
  - receiving
  - sending

- [ ] Stabilize `portfolio` first as the first service using the corrected staged transport model.

- [ ] Stabilize `risk` second as the first mixed-role consumer using both pipeline and RPC.

- [ ] Revisit `signal`, `order`, and `executor` later, one by one, after the smaller slice is stable.

- [ ] Revisit `run_local.sh` after transport refactor is done.

- [ ] Make launcher startup independent of serial unblock behavior.

- [ ] Ensure launcher cleanup and socket cleanup still behave correctly after the refactor.

- [ ] Keep this principle going forward:
  - setup should create endpoints
  - runtime should handle blocking waits
  - never hide blocking runtime behavior inside convenience construction APIs
