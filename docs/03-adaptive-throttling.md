# Pattern 3 — State-adaptive throttling

## The idea

Throttling (Patterns 1 and 2) picks one fixed update rate. But the *right* rate is not constant —
it depends on what else the frame is doing. The cheapest way to find spare milliseconds is to
spend the budget where it matters and reclaim it where it does not.

The adaptive compass switches strategy based on game load:

| Game state | Frame budget | Marker update strategy |
|------------|--------------|------------------------|
| Calm / free roam | Plenty to spare | **Per-frame** (maximum smoothness) |
| Combat / high load | Tight | **Throttled to a 10 Hz timer** |

Counter-intuitively, the expensive work is throttled *exactly when the scene is busiest* — which
is precisely when you need those milliseconds for gameplay, VFX and AI, and when a slightly coarser
compass is least noticeable.

## What stays per-frame

The cheap, jitter-sensitive part — rotating the compass strip to match the camera yaw — always
runs in `NativeTick`. Only the costly marker repositioning is gated. Mixing the two in one widget
is fine because they have genuinely different tolerances.

```cpp
void UAdaptiveCompassWidget::NativeTick(const FGeometry& G, float DeltaTime)
{
    Super::NativeTick(G, DeltaTime);

    UpdateCompassRotation(DeltaTime);          // always per-frame (cheap)

    const bool bThrottle = IsHighLoadState();  // e.g. combat flag
    if (bThrottle != bMarkersThrottled) SetMarkersThrottled(bThrottle);

    if (!bMarkersThrottled) UpdateCompassMarkers();  // per-frame in the calm state
}
```

When throttled, the timer drives `UpdateCompassMarkers`; when not, `NativeTick` drives it directly.

## Allocation-free switching

The timer is created once and **paused/unpaused** on transition, never recreated:

```cpp
if (bThrottle)  TimerManager.UnPauseTimer(MarkerTimerHandle);  // hand markers to the timer
else            TimerManager.PauseTimer(MarkerTimerHandle);    // take them back to per-frame
```

The `bMarkersThrottled` guard ensures pause/unpause only happens on an actual state change, not
every frame.

## Generalising the trigger

`IsHighLoadState()` is a `BlueprintNativeEvent` returning a stub `false`. Real projects drive it
from whatever predicts load best: a combat flag, on-screen enemy count, a cinematic flag, or a
`Scalability`/dynamic-resolution signal. The pattern is the trigger-source-agnostic part.

## Trade-offs

- Needs a reliable, cheap load signal. If `IsHighLoadState()` itself is expensive or flaps rapidly,
  add hysteresis (e.g. require N frames in a state before switching).
- Two code paths for the same work means two things to keep correct; keep the shared work in one
  function (here, `UpdateCompassMarkers`) called from both.

## Reference

- [`AdaptiveCompassWidget.h`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Widgets/AdaptiveCompassWidget.h)
- [`AdaptiveCompassWidget.cpp`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Private/Widgets/AdaptiveCompassWidget.cpp)
