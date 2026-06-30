// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TimerDrivenWidget.generated.h"

/**
 * Base class for widgets that must update over time but do NOT need per-frame precision.
 *
 * Rationale
 * ---------
 * UUserWidget::NativeTick runs every rendered frame (60-120+ Hz). For widgets whose visual
 * change is slow relative to the frame rate (status bars, floating numbers, icon grids) this
 * is wasted work, and it scales linearly with the number of instances on screen. On a frame
 * with dozens of enemies you can be paying for dozens of NativeTick calls per frame.
 *
 * This base class replaces NativeTick with an FTimerManager timer running at a fixed
 * UpdateFrequency. The update rate is decoupled from the frame rate, so cost stays flat
 * regardless of FPS. Subclasses override OnTimedUpdate() and use GetUpdateDelta() in place of
 * the frame DeltaTime so time-based interpolation stays correct.
 *
 * Pick UpdateFrequency per widget: fast-moving visuals (a draining health bar) want ~30 Hz,
 * slow ones (a buff timer) are fine at ~10 Hz. See README "Tick to Timer".
 */
UCLASS(Abstract, Blueprintable)
class UIPERFORMANCETOOLKIT_API UTimerDrivenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Seconds between timed updates. The effective update rate is 1 / UpdateFrequency Hz. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Performance", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float UpdateFrequency = 0.1f;

	/** Time step to use in interpolation math, in place of the per-frame DeltaTime. */
	UFUNCTION(BlueprintPure, Category = "Performance")
	float GetUpdateDelta() const { return UpdateFrequency; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/**
	 * Called every UpdateFrequency seconds while the widget is constructed.
	 * Override this instead of NativeTick. Use GetUpdateDelta() for time-based math.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Performance")
	void OnTimedUpdate();
	virtual void OnTimedUpdate_Implementation();

	/** Restart the update timer (e.g. after changing UpdateFrequency at runtime). */
	void RestartUpdateTimer();
	void StopUpdateTimer();

private:
	/** Timer entry point: honours the uiperf.HUDWidgets profiling toggle, then calls OnTimedUpdate. */
	void HandleTimedUpdate();

	FTimerHandle UpdateTimerHandle;
};
