# Pattern 2 — Hot/Cold path split

## The idea

Inside one system, different pieces of work have different latency requirements. Lumping them into
a single per-frame loop means the cheapest-tolerance work drags the most expensive work up to its
rate. Split the loop by how fresh each piece of data actually needs to be.

The world-marker manager (on-screen tags that follow world actors) is the example:

| Work | Tolerance | Path |
|------|-----------|------|
| Project world position to screen, move widget | Per-frame — lag is visible on moving targets | **Hot** (`Tick`) |
| Distance-to-player | ~100 ms is fine | **Cold** (timer, 10 Hz) |
| Distance culling decision | ~100 ms is fine | **Cold** (timer, 10 Hz) |
| On/off-screen bookkeeping | ~100 ms is fine | **Cold** (timer, 10 Hz) |

## Why it pays off

The hot path is now as small as it can be: a projection and a slot move. Everything else runs at a
fixed, frame-rate-independent budget. As the marker count grows, the expensive per-marker maths
(distance, culling) grows at 10 Hz instead of 120 Hz — roughly a 12x reduction on that portion.

## Implementation notes

- `UWorldMarkerSubsystem` is a `UTickableWorldSubsystem`: the engine gives it a per-frame `Tick`
  for the hot path, and it starts its own looping timer in `OnWorldBeginPlay` for the cold path.
- The **player controller is cached** (`CachedPC`). The hot path runs for every marker every
  frame; calling `GetFirstPlayerController()` in there would be a needless lookup per marker.
- Markers are stored in a flat `TArray` with a free-list for O(1) add/remove and cache-friendly
  iteration. Handles are indices, so callers hold an `int32`, not a pointer.
- The hot path skips any marker the cold path has already culled (`bIsShown == false`), so culling
  removes work from *both* paths.

```cpp
// HOT — every frame, minimal
for (FWorldMarker& Marker : Markers)
{
    if (!Marker.Widget.IsValid() || !Marker.Target.IsValid() || !Marker.bIsShown) continue;
    ProjectAndPositionMarker(Marker, PC);   // project + move slot only
}

// COLD — 10 Hz timer
for (FWorldMarker& Marker : Markers)
{
    Marker.DistanceFromPlayer = FVector::Distance(...);
    // culling decision here
}
```

## Trade-offs

- State that the cold path owns (culled/visible) is up to ~100 ms stale. For culling at a distance
  the player can barely see, that is imperceptible. Do not put gameplay-critical state on the cold
  path.
- Splitting adds a little structural complexity versus one loop; worth it only when the per-item
  cost and the item count are both non-trivial.

## Reference

- [`WorldMarkerSubsystem.h`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Public/Markers/WorldMarkerSubsystem.h)
- [`WorldMarkerSubsystem.cpp`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Private/Markers/WorldMarkerSubsystem.cpp)
