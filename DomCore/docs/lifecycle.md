# DomCore lifecycle

## Registration

A Subcore is transferred to DomCore as a `std::unique_ptr<ISubcore>`. During registration DomCore calls `GetId()`. IDs must be non-empty and unique within one DomCore instance. Dependencies use these exact IDs.

## Startup

`Initialize` resolves the dependency graph before starting any Subcore. Missing dependencies and cycles fail startup before any `Run` call. Subcores then receive `Run(SubcoreContext&, ErrorMessage&)` in dependency order.

`Run` returns `true` only when the Subcore is ready. A failure can be described with the `ErrorMessage&` argument or through the shared `context.Errors()` endpoint. If no detailed error is provided, DomCore reports `SubCore [id] don't work`. A failed Subcore is not updated; its `Shutdown` is called to allow cleanup of partially-created resources, then previously started Subcores are shut down in reverse order.

## Shared update time

DomCore owns one `Timer`. Each successful call path into `DomCore::Update(deltaTime)` advances the common tick and constructs one `UpdateContext`. Every started Subcore receives that same context object for the current tick, in dependency order. `tickIndex` starts at zero; `deltaTime` is the elapsed time supplied for that update. Subcores do not own independent engine clocks.

If a Subcore throws during `Update`, DomCore records an `UpdateFailed` error, stops asynchronous work, shuts down started Subcores in reverse order, and enters `Failed`.

## Shutdown

`Shutdown` is safe to call more than once. DomCore first stops and joins controller-managed threads, then calls Subcore `Shutdown` in reverse initialization order, clears shared services, and enters `Stopped`.

`Shutdown` is `noexcept`; Subcores must handle their own cleanup failures. Dedicated worker functions should regularly check `ThreadStopToken::StopRequested()` so shutdown can complete cooperatively.
