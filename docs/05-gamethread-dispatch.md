# Pattern 5 — Thread-safe state dispatch

## The problem

Game state often arrives from a thread that is **not** the game thread:

- a physics substep / async-tick callback computing a vehicle pose,
- an async simulation or animation task,
- a network receive thread delivering a replicated snapshot.

Mutating `UObject`/`AActor` state, moving components, or broadcasting delegates from a worker
thread is a data race. It usually "works" in testing and then crashes intermittently in the field
— the worst kind of bug to chase on a console submission.

## The pattern

Put the safety in one place: the setter checks the thread and re-dispatches to the game thread if
needed. Callers never have to know which thread they are on.

```cpp
void AThreadSafeStateActor::ApplyState(const FVehicleStateSnapshot& InState)
{
    if (!IsInGameThread())
    {
        TWeakObjectPtr<AThreadSafeStateActor> WeakThis(this);
        AsyncTask(ENamedThreads::GameThread, [WeakThis, InState]()
        {
            if (AThreadSafeStateActor* StrongThis = WeakThis.Get())
            {
                StrongThis->ApplyState(InState);   // now on the game thread
            }
        });
        return;
    }

    // Game thread from here down: safe to touch UObject state and fire events.
    CurrentState = InState;
    OnStateApplied(CurrentState);
}
```

## Why each piece is there

- **`IsInGameThread()` guard** — when already on the game thread (the common case) there is zero
  overhead; we do the work inline. No always-queue cost.
- **Capture `InState` by value** — the worker's copy may go out of scope before the task runs.
  Copying into the lambda keeps the data alive.
- **`TWeakObjectPtr` guard** — between enqueue and execution the actor may be destroyed (level
  unload, despawn). `WeakThis.Get()` returns null and we safely drop the update instead of writing
  into freed memory.
- **Re-call the same function** — the re-dispatched call re-enters `ApplyState`, this time passing
  the `IsInGameThread()` check, so the apply logic exists in exactly one place.

## Trade-offs

- Off-thread calls incur one frame of latency (the task runs on the next game-thread service). For
  state consumed by rendering/UI that is fine; for anything that must be exact *this* substep, push
  it through the proper physics/replication channel instead.
- If updates can arrive faster than the game thread drains them, coalesce (keep only the latest
  pending snapshot) rather than queuing every one.

## Reference

- [`ThreadSafeStateActor.h`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Threading/ThreadSafeStateActor.h)
- [`ThreadSafeStateActor.cpp`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Private/Threading/ThreadSafeStateActor.cpp)
