# Pattern 1 — Tick-to-Timer migration

## The cost

`UUserWidget::NativeTick` fires once per rendered frame, per widget instance. Two things make this
expensive on constrained hardware:

1. **It scales with frame rate.** The same widget does 2x the work at 120 FPS that it does at
   60 FPS, even though nothing visible changed faster.
2. **It scales with instance count.** A combat scene can have dozens of health bars, floating
   damage numbers and status-effect icons live at once. Every one of them ticks every frame.

Most of these widgets do not *need* per-frame precision. A buff timer that ticks down over 8
seconds does not look any different updated at 10 Hz versus 120 Hz.

## The fix

Stop overriding `NativeTick`. Instead, start a looping `FTimerManager` timer in `NativeConstruct`
and do the work in the timer callback. The update rate is now a fixed, deliberate number that is
independent of frame rate.

```cpp
// NativeConstruct
GetWorld()->GetTimerManager().SetTimer(
    UpdateTimerHandle, this, &UTimerDrivenWidget::OnTimedUpdate,
    UpdateFrequency, /*bLoop=*/true);

// NativeDestruct
GetWorld()->GetTimerManager().ClearTimer(UpdateTimerHandle);
```

`UTimerDrivenWidget` packages this up. Subclasses override `OnTimedUpdate()` and read
`GetUpdateDelta()` for time math.

## The one trap: use the fixed step in interpolation

Code migrated from tick often reads `InDeltaTime`. If you keep using a frame delta inside a timer
callback, the maths is wrong (the callback no longer runs per-frame). Replace it with the fixed
timer period:

```cpp
// Before (in NativeTick):  ElapsedTime += InDeltaTime;
// After  (in timer):       ElapsedTime += GetUpdateDelta();
```

Now animation speed is identical at any frame rate, which is itself a correctness win.

## Choosing the rate

| Widget | Rate | Why |
|--------|------|-----|
| Health bar (draining trail) | 0.03 s (~33 Hz) | Must read as smooth motion |
| Damage number (drift + fade) | 0.1 s (10 Hz) | Drift is curve-sampled, low rate is invisible |
| Status-effect icons | 0.1 s (10 Hz) | Slow visual change |

Tune per widget. The point is that *most* UI does not deserve a per-frame slot.

## Trade-offs

- A timer has a tiny fixed scheduling overhead; for thousands of *independent* timers that adds up.
  When many instances share an update cadence, prefer one manager ticking them (see Pattern 2)
  over one timer each.
- Input-latency-sensitive widgets (a reticle, an aiming indicator) should stay per-frame.

## Reference

- [`TimerDrivenWidget.h`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Widgets/TimerDrivenWidget.h)
- [`PerfHealthBarWidget.cpp`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Private/Widgets/PerfHealthBarWidget.cpp)
- [`PerfDamageNumberWidget.cpp`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Private/Widgets/PerfDamageNumberWidget.cpp)
