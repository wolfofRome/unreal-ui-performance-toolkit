// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#include "Markers/WorldMarkerSubsystem.h"
#include "UIPerfCVars.h"
#include "Components/Widget.h"
#include "Components/CanvasPanelSlot.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "TimerManager.h"

int32 UWorldMarkerSubsystem::RegisterMarker(AActor* Target, UWidget* Widget, FVector WorldOffset, bool bHideAfterDistance, float HideDistance)
{
	if (!Target || !Widget)
	{
		return INDEX_NONE;
	}

	FWorldMarker NewMarker;
	NewMarker.Target = Target;
	NewMarker.Widget = Widget;
	NewMarker.WorldOffset = WorldOffset;
	NewMarker.bHideAfterDistance = bHideAfterDistance;
	NewMarker.HideDistance = HideDistance;

	// Reuse a freed slot if available, otherwise grow.
	if (FreeList.Num() > 0)
	{
		const int32 Handle = FreeList.Pop(EAllowShrinking::No);
		Markers[Handle] = MoveTemp(NewMarker);
		return Handle;
	}

	return Markers.Add(MoveTemp(NewMarker));
}

void UWorldMarkerSubsystem::UnregisterMarker(int32 Handle)
{
	if (!Markers.IsValidIndex(Handle))
	{
		return;
	}

	Markers[Handle] = FWorldMarker(); // clears the weak ptrs so the slot is inert
	FreeList.Add(Handle);
}

void UWorldMarkerSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Start the cold path on a timer, independent of frame rate.
	InWorld.GetTimerManager().SetTimer(
		ColdUpdateTimer,
		this,
		&UWorldMarkerSubsystem::UpdateMarkers,
		ColdUpdateFrequency,
		/*bLoop=*/true);
}

void UWorldMarkerSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ColdUpdateTimer);
	}
	Markers.Empty();
	FreeList.Empty();
	CachedPC = nullptr;

	Super::Deinitialize();
}

bool UWorldMarkerSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UWorldMarkerSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UWorldMarkerSubsystem, STATGROUP_Tickables);
}

APlayerController* UWorldMarkerSubsystem::GetCachedPlayerController()
{
	if (!CachedPC.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			CachedPC = World->GetFirstPlayerController();
		}
	}
	return CachedPC.Get();
}

void UWorldMarkerSubsystem::Tick(float DeltaTime)
{
	// Note: do NOT call Super::Tick - FTickableGameObject::Tick is pure virtual and has no body.

	// Global kill switch for isolating marker cost while profiling.
	if (!UIPerfCVars::AreMarkersEnabled())
	{
		return;
	}

	APlayerController* PC = GetCachedPlayerController();
	if (!PC)
	{
		return;
	}

	// HOT path: only the per-frame essential - keep each marker glued to its target on screen.
	for (FWorldMarker& Marker : Markers)
	{
		if (!Marker.Widget.IsValid() || !Marker.Target.IsValid())
		{
			continue;
		}
		if (!Marker.bIsShown)
		{
			continue; // culled by the cold path; skip projection entirely
		}
		ProjectAndPositionMarker(Marker, PC);
	}
}

void UWorldMarkerSubsystem::ProjectAndPositionMarker(FWorldMarker& Marker, APlayerController* PC)
{
	const FVector WorldLocation = Marker.Target->GetActorLocation() + Marker.WorldOffset;

	FVector2D ScreenPosition;
	const bool bProjected = PC->ProjectWorldLocationToScreen(WorldLocation, ScreenPosition, /*bPlayerViewportRelative=*/true);

	Marker.bIsOnScreen = bProjected;
	UWidget* Widget = Marker.Widget.Get();

	if (!bProjected)
	{
		// Behind the camera or off the projection plane - hide rather than draw at a garbage spot.
		if (Widget->GetVisibility() != ESlateVisibility::Collapsed)
		{
			Widget->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	if (Widget->GetVisibility() == ESlateVisibility::Collapsed)
	{
		Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Widget->Slot))
	{
		CanvasSlot->SetPosition(ScreenPosition);
	}
}

void UWorldMarkerSubsystem::UpdateMarkers()
{
	APlayerController* PC = GetCachedPlayerController();
	if (!PC)
	{
		return;
	}

	FVector PlayerLocation = FVector::ZeroVector;
	if (const APawn* Pawn = PC->GetPawn())
	{
		PlayerLocation = Pawn->GetActorLocation();
	}

	// COLD path: distance + culling decisions. Tolerates the coarse 10 Hz rate.
	for (FWorldMarker& Marker : Markers)
	{
		if (!Marker.Widget.IsValid() || !Marker.Target.IsValid())
		{
			continue;
		}

		Marker.DistanceFromPlayer = FVector::Distance(Marker.Target->GetActorLocation(), PlayerLocation);

		if (!Marker.bHideAfterDistance)
		{
			continue;
		}

		// Distance-based culling: collapse far markers so the hot path and Slate both skip them.
		const bool bShouldShow = Marker.DistanceFromPlayer <= Marker.HideDistance;
		if (bShouldShow != Marker.bIsShown)
		{
			Marker.bIsShown = bShouldShow;
			Marker.Widget->SetVisibility(bShouldShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}
