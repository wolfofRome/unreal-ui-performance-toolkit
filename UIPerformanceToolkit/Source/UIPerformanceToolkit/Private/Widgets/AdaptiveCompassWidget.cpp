// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#include "Widgets/AdaptiveCompassWidget.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UAdaptiveCompassWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UWorld* World = GetWorld())
	{
		// The timer always exists; we pause/unpause it to switch strategies allocation-free.
		World->GetTimerManager().SetTimer(
			MarkerTimerHandle,
			this,
			&UAdaptiveCompassWidget::UpdateCompassMarkers,
			FMath::Max(ThrottledUpdateFrequency, KINDA_SMALL_NUMBER),
			/*bLoop=*/true);
	}

	// Start in the per-frame (low-load) strategy: timer paused.
	bMarkersThrottled = false;
	SetMarkersThrottled(false);
}

void UAdaptiveCompassWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MarkerTimerHandle);
	}
	Super::NativeDestruct();
}

void UAdaptiveCompassWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Cheap work that must never look choppy: always per-frame.
	UpdateCompassRotation(InDeltaTime);

	// Decide the strategy for the expensive marker pass.
	const bool bShouldThrottle = IsHighLoadState();
	if (bShouldThrottle != bMarkersThrottled)
	{
		SetMarkersThrottled(bShouldThrottle);
	}

	// In the low-load strategy the timer is paused, so drive markers per-frame here for smoothness.
	if (!bMarkersThrottled)
	{
		UpdateCompassMarkers();
	}
}

void UAdaptiveCompassWidget::SetMarkersThrottled(bool bThrottle)
{
	bMarkersThrottled = bThrottle;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();
	if (bThrottle)
	{
		// Hand the marker pass to the timer; NativeTick stops calling it directly.
		if (TimerManager.IsTimerPaused(MarkerTimerHandle))
		{
			TimerManager.UnPauseTimer(MarkerTimerHandle);
		}
	}
	else
	{
		// Take the marker pass back to per-frame; pause the timer to avoid double updates.
		if (!TimerManager.IsTimerPaused(MarkerTimerHandle))
		{
			TimerManager.PauseTimer(MarkerTimerHandle);
		}
	}
}

bool UAdaptiveCompassWidget::IsHighLoadState_Implementation() const
{
	// Default heuristic stub: projects should override this (combat flag, enemy count, etc.).
	return false;
}
