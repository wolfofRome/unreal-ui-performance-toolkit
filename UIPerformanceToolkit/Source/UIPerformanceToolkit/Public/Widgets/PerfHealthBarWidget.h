// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/TimerDrivenWidget.h"
#include "PerfHealthBarWidget.generated.h"

class UProgressBar;

/**
 * Floating health bar that animates a "delayed damage" trail toward the real value.
 *
 * Demonstrates the tick-to-timer pattern on a widget that DOES need to look smooth: it runs at
 * ~33 Hz (UpdateFrequency = 0.03) instead of the full frame rate. That is fast enough that the
 * draining animation reads as fluid, while still cutting update cost by 2-4x versus NativeTick
 * at 60-120 FPS - and the saving multiplies across every enemy bar on screen.
 *
 * All interpolation uses GetUpdateDelta() rather than a frame DeltaTime, so the animation speed
 * is identical regardless of the player's actual frame rate.
 */
UCLASS()
class UIPERFORMANCETOOLKIT_API UPerfHealthBarWidget : public UTimerDrivenWidget
{
	GENERATED_BODY()

public:
	UPerfHealthBarWidget();

	/** Set the bar to a value immediately, with no trailing animation. */
	UFUNCTION(BlueprintCallable, Category = "HealthBar")
	void SetHealthImmediate(float InCurrent, float InMax);

	/** Apply a new current value; the delayed trail animates toward it over time. */
	UFUNCTION(BlueprintCallable, Category = "HealthBar")
	void SetHealth(float InCurrent);

protected:
	virtual void OnTimedUpdate_Implementation() override;

	/** Filled portion, snaps to the real value instantly. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar = nullptr;

	/** Trailing "ghost" portion that lags behind to visualise damage taken. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> DamageTrailBar = nullptr;

	/** Trail catches up to the real value at this fraction per second. */
	UPROPERTY(EditDefaultsOnly, Category = "HealthBar", meta = (ClampMin = "0.0"))
	float TrailCatchUpSpeed = 0.75f;

private:
	float MaxHealth = 1.0f;
	float CurrentPercent = 1.0f;
	float TrailPercent = 1.0f;
};
