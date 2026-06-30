// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#include "Widgets/PerfHealthBarWidget.h"
#include "Components/ProgressBar.h"

UPerfHealthBarWidget::UPerfHealthBarWidget()
{
	// Health drain needs to read as smooth, so update more often than the slower HUD widgets.
	UpdateFrequency = 0.03f; // ~33 Hz
}

void UPerfHealthBarWidget::SetHealthImmediate(float InCurrent, float InMax)
{
	MaxHealth = FMath::Max(InMax, KINDA_SMALL_NUMBER);
	CurrentPercent = FMath::Clamp(InCurrent / MaxHealth, 0.0f, 1.0f);
	TrailPercent = CurrentPercent;

	if (HealthBar)
	{
		HealthBar->SetPercent(CurrentPercent);
	}
	if (DamageTrailBar)
	{
		DamageTrailBar->SetPercent(TrailPercent);
	}
}

void UPerfHealthBarWidget::SetHealth(float InCurrent)
{
	CurrentPercent = FMath::Clamp(InCurrent / MaxHealth, 0.0f, 1.0f);

	// The filled bar snaps immediately; the trail bar will animate down on the timer.
	if (HealthBar)
	{
		HealthBar->SetPercent(CurrentPercent);
	}
}

void UPerfHealthBarWidget::OnTimedUpdate_Implementation()
{
	// Nothing to animate once the trail has caught up - early out so idle bars cost nothing.
	if (FMath::IsNearlyEqual(TrailPercent, CurrentPercent, KINDA_SMALL_NUMBER))
	{
		return;
	}

	// Use the fixed timer delta, NOT a frame delta, so speed is frame-rate independent.
	TrailPercent = FMath::FInterpConstantTo(TrailPercent, CurrentPercent, GetUpdateDelta(), TrailCatchUpSpeed);

	if (DamageTrailBar)
	{
		DamageTrailBar->SetPercent(TrailPercent);
	}
}
