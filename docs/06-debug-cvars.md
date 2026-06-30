# Pattern 6 — Profiling CVars

## The idea

When a frame-time regression appears, the fastest way to attribute it is to **subtract subsystems
one at a time** and watch the cost move. Console variables let you do that at runtime, with no
recompile and no content edits — and they compile out of Shipping builds entirely.

```
uiperf.Markers 0      // disable world-marker updates
uiperf.HUDWidgets 0   // disable timer-driven HUD widget updates
```

Toggle one off, read `stat unit` / `stat game`, toggle it back. The delta is that subsystem's cost.

## Implementation

The variables are registered with `FAutoConsoleVariableRef`, bound to static ints, and wrapped in
`#if !UE_BUILD_SHIPPING`. The public accessors return a hard-coded `true` in Shipping so the branch
folds away and the toggle has zero cost in the shipped game.

```cpp
#if !UE_BUILD_SHIPPING
static int32 GMarkersEnabled = 1;
static FAutoConsoleVariableRef CVarMarkersEnabled(
    TEXT("uiperf.Markers"), GMarkersEnabled,
    TEXT("Enable (1) or disable (0) world-marker updates."), ECVF_Default);
#endif

bool UIPerfCVars::AreMarkersEnabled()
{
#if UE_BUILD_SHIPPING
    return true;                 // branch folds away in Shipping
#else
    return GMarkersEnabled != 0;
#endif
}
```

Consumers check the accessor at the top of their update:

```cpp
void UWorldMarkerSubsystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!UIPerfCVars::AreMarkersEnabled()) return;   // skip the whole hot path
    // ...
}
```

## Why this beats commenting code out

- No rebuild loop — toggle live while watching the profiler.
- Works in cooked/Test builds on the actual target device, where the costs that matter on
  constrained hardware actually show up.
- Can be scripted from an exec file or a profiling automation pass.

## Trade-offs

- These are coarse on/off switches for *attribution*, not shipping features. Keep gameplay-facing
  options in your settings system, not in debug CVars.
- Disabling a subsystem can have side effects (markers frozen on screen); read the numbers, then
  turn it back on.

## Reference

- [`UIPerfCVars.h`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/UIPerfCVars.h)
- [`UIPerfCVars.cpp`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Private/UIPerfCVars.cpp)
