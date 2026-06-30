// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AdaptiveCompassWidget.generated.h"

/**
 * A compass/minimap widget whose marker update strategy adapts to the current game load.
 *
 * Key insight: the right update rate is not constant - it depends on what else the frame is doing.
 *
 *   - High-load state (e.g. combat), when the frame budget is tightest: throttle the expensive
 *     marker repositioning to a fixed timer (10 Hz). A slightly coarser compass is imperceptible
 *     amid combat, and the saved milliseconds go where they matter.
 *
 *   - Low-load state (e.g. free roam), when there is budget to spare: update markers every frame
 *     for maximum smoothness.
 *
 * The cheap part - rotating the compass to face the camera - always runs per-frame in NativeTick,
 * because that jitter would be obvious. Only the costly marker pass is gated. The timer is paused
 * and unpaused rather than recreated, so switching states is allocation-free. See README
 * "Adaptive Throttling".
 */
UCLASS(Abstract, Blueprintable)
class UIPERFORMANCETOOLKIT_API UAdaptiveCompassWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Marker update period while in the high-load (throttled) state. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Compass", meta = (ClampMin = "0.0"))
	float ThrottledUpdateFrequency = 0.1f;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/**
	 * Return true when the frame budget is tight and marker updates should be throttled.
	 * Default polls a game state combat flag; override or implement in Blueprint for your project.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Compass")
	bool IsHighLoadState() const;
	virtual bool IsHighLoadState_Implementation() const;

	/** Cheap, per-frame: rotate the compass strip to match the camera yaw. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Compass")
	void UpdateCompassRotation(float DeltaTime);

	/** Expensive: reposition all compass markers. Throttled in high-load, per-frame otherwise. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Compass")
	void UpdateCompassMarkers();

private:
	FTimerHandle MarkerTimerHandle;

	/** Tracks the current strategy so we only pause/unpause on an actual transition. */
	bool bMarkersThrottled = false;

	void SetMarkersThrottled(bool bThrottle);
};
