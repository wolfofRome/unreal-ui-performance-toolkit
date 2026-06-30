# Pattern 4 — Distance-based culling

## The idea

UI anchored to world actors keeps costing CPU even when it is so far away the player can barely
read it: it still projects to screen, lays out, and paints every frame. Cull it past a distance
threshold and that cost disappears.

## Collapsed, not Hidden

The choice of visibility state matters:

| State | Layout | Paint | Hit-test |
|-------|--------|-------|----------|
| `Visible` | yes | yes | yes |
| `HitTestInvisible` | yes | yes | no |
| `Hidden` | **yes** | no | no |
| `Collapsed` | **no** | no | no |

`Hidden` still occupies layout space, so Slate still does layout work for it. `Collapsed` is
treated as if the widget is not there — Slate skips both layout and paint. For a culled marker you
always want **`Collapsed`**.

```cpp
const bool bShouldShow = Marker.DistanceFromPlayer <= Marker.HideDistance;
if (bShouldShow != Marker.bIsShown)               // only on a transition
{
    Marker.bIsShown = bShouldShow;
    Marker.Widget->SetVisibility(bShouldShow
        ? ESlateVisibility::HitTestInvisible
        : ESlateVisibility::Collapsed);
}
```

## It compounds with the hot/cold split

The culling decision lives on the **cold path** (the distance is already computed there, 10 Hz).
The **hot path** then early-outs on any marker with `bIsShown == false`, so a culled marker costs
nothing on either path — no distance maths, no projection, no layout, no paint.

Guarding the `SetVisibility` call behind a state-change check matters too: `SetVisibility` dirties
Slate's layout cache, so calling it every tick with the same value is itself avoidable work.

## Trade-offs

- A marker can pop in/out right at the threshold if the player hovers at that distance. Add a small
  hysteresis band (hide at `D`, show again at `D - margin`) if popping is visible.
- Per-marker thresholds (`HideDistance`) let important markers (active objective) stay visible
  farther than ambient ones — set it when registering the marker.

## Reference

- [`WorldMarkerSubsystem::UpdateMarkers`](../UIPerformanceToolkit/Source/UIPerformanceToolkit/Private/Markers/WorldMarkerSubsystem.cpp)
- Registration: `RegisterMarker(Target, Widget, Offset, bHideAfterDistance, HideDistance)`
