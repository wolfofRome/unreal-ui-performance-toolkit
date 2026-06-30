// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/TimerDrivenWidget.h"
#include "PerfDamageNumberWidget.generated.h"

class UTextBlock;
class UCurveFloat;

/**
 * A floating combat-damage number that drifts and fades over a short lifetime, then deactivates.
 *
 * These spawn in bursts (one per hit), so per-instance per-frame work is exactly the cost you do
 * not want to multiply. Driven by a 10 Hz timer; the drift is sampled from a curve by life
 * fraction, so it stays smooth-looking despite the low update rate. When its life expires the
 * widget collapses and stops doing any work until reused (pool-friendly).
 */
UCLASS()
class UIPERFORMANCETOOLKIT_API UPerfDamageNumberWidget : public UTimerDrivenWidget
{
	GENERATED_BODY()

public:
	UPerfDamageNumberWidget();

	/** Activate the number at a screen position with a value and lifetime. */
	UFUNCTION(BlueprintCallable, Category = "DamageNumber")
	void Activate(float Damage, FVector2D ScreenPosition, float LifeSeconds);

	UFUNCTION(BlueprintPure, Category = "DamageNumber")
	bool IsActive() const { return bIsActive; }

protected:
	virtual void OnTimedUpdate_Implementation() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DamageText = nullptr;

	/** Horizontal drift in slate units across the full lifetime, sampled by life fraction. */
	UPROPERTY(EditDefaultsOnly, Category = "DamageNumber")
	TObjectPtr<UCurveFloat> DriftCurveX = nullptr;

	/** Vertical drift in slate units across the full lifetime, sampled by life fraction. */
	UPROPERTY(EditDefaultsOnly, Category = "DamageNumber")
	TObjectPtr<UCurveFloat> DriftCurveY = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "DamageNumber")
	float DriftScale = 64.0f;

private:
	void Deactivate();

	bool bIsActive = false;
	float ElapsedTime = 0.0f;
	float TimeToLive = 1.0f;
	FVector2D OriginScreenPosition = FVector2D::ZeroVector;
};
