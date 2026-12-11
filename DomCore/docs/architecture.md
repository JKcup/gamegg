# DomCore architecture

## Responsibility boundary

DomCore is the runtime foundation of GamEgg. It owns the lifecycle of registered
Subcores and establishes a small set of rules for their cooperation.

DomCore is not the place where game-engine features are implemented.

| Concern | Owner |
|---|---|
| Engine startup and shutdown coordination | DomCore |
| Subcore registration and lifecycle | DomCore |
| Subcore dependency ordering | DomCore |
| Typed service lookup between Subcores | DomCore infrastructure |
| Input handling | Future Input Subcore |
| Rendering | Future Rendering Subcore |
| Physics | Future Physics Subcore |
| Entities and objects | Future relevant Subcores |
| Chunks, blocks, editable spatial representation | Future Spatial/Object Subcore design |
| SDL window and OS integration | Future platform-facing system |

## The three central concepts

### DomCore

The stable foundation. It controls when systems start, update, and stop.

### Subcore

A replaceable functional system. A Subcore owns its own implementation and resources.
It may depend on other Subcores, but it does not own them.

### Service

A typed interface or object made available by one Subcore to other Subcores.
The first implementation uses a non-owning registry. DomCore does not create or
delete service instances.

## Dependency direction

A dependency means that the provider must initialize before the consumer.

For example:

```text
FoundationSubcore
       |
       v
InputSubcore
       |
       v
Gameplay-facing Subcore
```

The dependency graph is used for initialization and update order. Shutdown uses
the reverse order.

Dependencies should describe real initialization requirements, not merely
convenient access. Avoid creating circular dependencies. If two systems need
each other, their shared contract may belong in a separate service/interface
or their responsibilities may need to be reconsidered.

## Replacement principle

A Subcore is replaceable when its replacement honours the contracts expected by
the rest of the engine.

DomCore does not require a particular implementation of rendering, physics,
input, or spatial representation. It only requires each registered Subcore to
follow the lifecycle contract and declare its dependencies.

## Deliberate limitations of version 0.1.0

- Subcores are registered in code, not discovered dynamically.
- Services are registered by C++ type, with one instance per type.
- Services are non-owning.
- Lifecycle operations are single-threaded.
- There is no event bus.
- There is no cross-thread execution model.
- There is no plugin ABI or binary compatibility promise.

These are explicit limits, not accidental omissions.
