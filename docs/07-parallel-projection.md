# Pattern 7 — Parallel projection (compute in parallel, apply on the game thread)

## When parallelism actually helps

`ParallelFor` spreads a loop across worker threads. It is a win only when **both** are true:

1. **The item count is large** — enough work to amortise the task-scheduling overhead.
2. **The per-item work is pure** — no `UObject`, no Slate, no `PlayerController`. Those are
   game-thread-only; touching them from a worker is a data race.

If either is false, `ParallelFor` is slower (overhead) or unsafe (races). The per-frame
`WorldMarkerSubsystem` hot path (Pattern 2) fails both tests — few markers, and the body moves
widgets — so it stays single-threaded on purpose. This pattern is the case where parallelism *does*
pay: a large batch of pure projection maths.

## The shape: gather, then compute, then apply

```
GAME THREAD       gather inputs (matrix, viewport, world locations) once
   |
WORKER THREADS    ParallelFor: project + distance, pure math, distinct output slots
   |
GAME THREAD       apply results to widgets serially
```

The kernel never touches engine state, so it is trivially correct under threading. The only
game-thread work is the cheap gather and the apply.

## Gathering the inputs (game thread)

The view-projection matrix and viewport come from the local player:

```cpp
FMarkerProjectionInputs Inputs;
if (ULocalPlayer* LP = PC->GetLocalPlayer())
{
    FSceneViewProjectionData ProjData;
    if (LP->GetProjectionData(LP->ViewportClient->Viewport, ProjData))
    {
        Inputs.ViewProjectionMatrix = ProjData.ComputeViewProjectionMatrix();
        Inputs.ViewportSize = ProjData.GetConstrainedViewRect().Size();
    }
}
Inputs.PlayerLocation = PC->GetPawn() ? PC->GetPawn()->GetActorLocation() : FVector::ZeroVector;
Inputs.WorldLocations = /* gather marker target locations */;
```

## The parallel kernel

Pre-size the output so every iteration writes its own index — no shared writes, no locking:

```cpp
OutResults.SetNumUninitialized(Num);

const EParallelForFlags Flags = (Num < ParallelThreshold)   // 256
    ? EParallelForFlags::ForceSingleThread                  // small batch: skip the overhead
    : EParallelForFlags::None;

ParallelFor(Num, [&](int32 Index)
{
    const FVector World = In.WorldLocations[Index];
    FMarkerProjectionResult& R = OutResults[Index];

    R.DistanceFromPlayer = FVector::Distance(World, PlayerLocation);

    const FVector4 Clip = ViewProj.TransformFVector4(FVector4(World, 1.0f));
    if (Clip.W <= KINDA_SMALL_NUMBER) { R.bOnScreen = false; return; } // behind camera
    const float InvW = 1.0f / Clip.W;
    // NDC -1..1, then to pixels (flip Y for screen space)
    R.ScreenPosition.X = (Clip.X * InvW * 0.5f + 0.5f) * Viewport.X;
    R.ScreenPosition.Y = (1.0f - (Clip.Y * InvW * 0.5f + 0.5f)) * Viewport.Y;
    R.bOnScreen = /* NDC within [-1,1] on both axes */;
}, Flags);
```

`ParallelFor` blocks until the whole batch is done, so the captured references stay valid and the
results are ready to apply the moment it returns.

## The explicit threshold

`ParallelThreshold` (256) encodes the judgement: below it, run single-threaded. This avoids the
classic mistake of parallelising a 12-element loop and making it slower. Tune the number to the
work per item and the target hardware.

## Why this matters on constrained hardware

On a console with few cores (some reserved for the OS), worker threads are scarce and contended.
The takeaway is not "parallelise everything" — it is: reduce work first (Patterns 1-4), and only
reach for threads when you have a genuinely large batch of pure work that the game thread would
otherwise grind through serially. Knowing when *not* to parallelise is the skill.

## Reference

- [`ParallelMarkerProjection.h`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Markers/ParallelMarkerProjection.h)
- [`ParallelMarkerProjection.cpp`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Private/Markers/ParallelMarkerProjection.cpp)
