# UI Performance Toolkit for Unreal Engine 5

A small, self-contained Unreal Engine plugin that demonstrates a set of **runtime UI/HUD
performance patterns** I have applied while shipping commercial titles on
hardware-constrained console and handheld platforms, where a tight CPU budget makes the cost of
on-screen UI matter.

These are not micro-optimisations for their own sake. Each pattern targets a specific, measurable
cost that *scales with the number of on-screen actors* — exactly the kind of cost that quietly
eats your frame budget once a scene fills up with enemies, pickups and objectives on a device with
a tight CPU and a small power envelope.

> **Why this repo exists.** Every pattern here is a clean-room reimplementation — written from
> scratch as a generic, compilable reference, independent of any specific project. The goal is to
> show the *reasoning* behind each optimisation, not to ship a finished game system.

Target engine: **UE 5.7** · Module type: Runtime · Language: C++ (Blueprint-exposed)

---

## TL;DR — the patterns

| # | Pattern | Problem it solves | Where to look |
|---|---------|-------------------|---------------|
| 1 | **Tick-to-Timer migration** | `NativeTick` runs every frame per widget; cost scales with FPS times instances | [`TimerDrivenWidget`](UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Widgets/TimerDrivenWidget.h), [`PerfHealthBarWidget`](UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Widgets/PerfHealthBarWidget.h), [`PerfDamageNumberWidget`](UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Widgets/PerfDamageNumberWidget.h) · [docs](docs/01-tick-to-timer.md) |
| 2 | **Hot/Cold path split** | Not all per-marker work needs the same update rate | [`WorldMarkerSubsystem`](UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Markers/WorldMarkerSubsystem.h) · [docs](docs/02-hot-cold-split.md) |
| 3 | **State-adaptive throttling** | The right update rate depends on current frame load | [`AdaptiveCompassWidget`](UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Widgets/AdaptiveCompassWidget.h) · [docs](docs/03-adaptive-throttling.md) |
| 4 | **Distance-based culling** | Far-away UI still pays layout/paint cost | [`WorldMarkerSubsystem`](UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Markers/WorldMarkerSubsystem.h) · [docs](docs/04-distance-culling.md) |
| 5 | **Thread-safe state dispatch** | Off-thread callers mutating game-thread state cause races/crashes | [`ThreadSafeStateActor`](UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Threading/ThreadSafeStateActor.h) · [docs](docs/05-gamethread-dispatch.md) |
| 6 | **Profiling CVars** | Isolating one subsystem's cost without recompiling | [`UIPerfCVars`](UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/UIPerfCVars.h) · [docs](docs/06-debug-cvars.md) |
| 7 | **Parallel projection** | Large batches of pure math left serial on the game thread; *and when not to parallelise* | [`ParallelMarkerProjection`](UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Markers/ParallelMarkerProjection.h) · [docs](docs/07-parallel-projection.md) |

---

## 1. Tick-to-Timer migration

`UUserWidget::NativeTick` is called **once per rendered frame, per widget**. At 120 FPS a widget
ticks 120 times a second whether or not anything visibly changed, and the cost multiplies by every
instance — dozens of enemy health bars, floating damage numbers and status icons in a busy fight.

The fix is to drive time-based widgets from an `FTimerManager` timer at a fixed rate instead, so
the update cost is **decoupled from frame rate** and stays flat as FPS climbs.

```
NativeTick @120 FPS:   ████████████████████████  120 updates/sec/widget
Timer @10 Hz:          ██                          10 updates/sec/widget   (12x fewer)
Timer @33 Hz:          ███████                     33 updates/sec/widget   (about 3.6x fewer)
```

The crucial detail: interpolation math must use the **fixed timer step** (`GetUpdateDelta()`),
not a frame `DeltaTime`, or animation speed changes with the update rate. `UTimerDrivenWidget` is
the reusable base class; pick the rate per widget:

- `UPerfHealthBarWidget` uses **0.03 s (about 33 Hz)** — a draining bar must look fluid.
- `UPerfDamageNumberWidget` uses **0.1 s (10 Hz)** — curve-sampled drift hides the low rate.

See [docs/01-tick-to-timer.md](docs/01-tick-to-timer.md).

## 2. Hot/Cold path split

Within a single system, different work has different latency requirements. The world-marker
manager splits its per-marker work in two:

- **Hot path** (`Tick`, every frame): project world position to screen and move the widget.
  Must be per-frame or markers lag visibly behind moving targets.
- **Cold path** (timer, 10 Hz): distance-to-player, culling decisions, on/off-screen state.
  The player cannot perceive these being 50 ms late.

This keeps the unavoidable per-frame cost minimal while the heavier bookkeeping runs on a fixed
budget. The player controller is cached so the hot path never calls `GetFirstPlayerController()`.
See [docs/02-hot-cold-split.md](docs/02-hot-cold-split.md).

## 3. State-adaptive throttling

The best update rate is not constant — it depends on what else the frame is doing. The adaptive
compass updates its markers **per-frame when the game is calm**, but **throttles to a timer when
the frame budget is tight** (e.g. combat), exactly when those milliseconds are most valuable. The
cheap part (rotating to face the camera) always runs per-frame. The timer is paused/unpaused
rather than recreated, so switching is allocation-free. See
[docs/03-adaptive-throttling.md](docs/03-adaptive-throttling.md).

## 4. Distance-based culling

Markers farther than a per-marker threshold collapse to `ESlateVisibility::Collapsed`, which makes
Slate skip layout **and** paint, and lets the hot path skip projection for them entirely. A simple
check on the cold path removes the cost of UI the player can barely see. See
[docs/04-distance-culling.md](docs/04-distance-culling.md).

## 5. Thread-safe state dispatch

`ApplyState()` can be called from any thread. If it is not on the game thread it re-dispatches
itself there via `AsyncTask(ENamedThreads::GameThread, …)` and returns, guarded by a
`TWeakObjectPtr` against destruction. Callers stay simple; the safety lives in one place. See
[docs/05-gamethread-dispatch.md](docs/05-gamethread-dispatch.md).

## 6. Profiling CVars

`uiperf.Markers 0` and `uiperf.HUDWidgets 0` let you subtract a subsystem at runtime and watch the
frame time move — the fastest way to attribute cost. They compile out of Shipping builds. See
[docs/06-debug-cvars.md](docs/06-debug-cvars.md).

## 7. Parallel projection — and knowing when not to

`ParallelFor` is worth it only when the batch is large **and** the per-item work is pure (no
`UObject`/Slate/`PlayerController` — those are game-thread-only). The "compute in parallel, apply on
the game thread" kernel here projects a large batch of world positions to screen using pure matrix
maths, with an explicit count threshold below which it stays single-threaded.

The point this pattern makes is deliberate: the per-frame marker hot path (Pattern 2) is *not*
parallelised, because it moves widgets and its count is small. Reduce work first; reach for threads
only for a genuinely large batch of pure work. See
[docs/07-parallel-projection.md](docs/07-parallel-projection.md).

---

## Installation

1. Copy the `UIPerformanceToolkit/` folder into your project's `Plugins/` directory.
2. Regenerate project files and rebuild. The module is `Runtime`, loaded by default.
3. Reparent your UMG widgets to the C++ classes (e.g. a health-bar widget to `UPerfHealthBarWidget`)
   and bind the named sub-widgets (`HealthBar`, `DamageTrailBar`, …).

The plugin depends only on engine modules (`Core`, `CoreUObject`, `Engine`, `UMG`, `Slate`,
`SlateCore`) and contains no content, so it drops cleanly into any UE 5.7 project.

## Repository layout

```
UIPerformanceToolkit/                 # the plugin
  UIPerformanceToolkit.uplugin
  Source/UIPerformanceToolkit/
    Public/  Private/                 # mirrored, grouped by concern:
      Widgets/   Markers/   Threading/   UIPerfCVars
docs/                                 # one deep-dive per pattern
```

## License

MIT — see [LICENSE](LICENSE).
