// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "WorldMarkerSubsystem.generated.h"

class APlayerController;
class UWidget;

/** One tracked on-screen marker that follows a world actor (waypoint, enemy tag, pickup, etc.). */
USTRUCT()
struct FWorldMarker
{
	GENERATED_BODY()

	/** Actor the marker follows. */
	UPROPERTY()
	TWeakObjectPtr<AActor> Target = nullptr;

	/** Widget that gets repositioned/hidden. Positioned via its CanvasPanelSlot. */
	UPROPERTY()
	TWeakObjectPtr<UWidget> Widget = nullptr;

	/** Local-space offset added to the target location (e.g. lift the tag above the head). */
	UPROPERTY()
	FVector WorldOffset = FVector::ZeroVector;

	/** If true, the marker is culled once farther than HideDistance from the player. */
	UPROPERTY()
	bool bHideAfterDistance = false;

	UPROPERTY()
	float HideDistance = 5000.0f;

	// --- Runtime cache, written by the manager ---
	float DistanceFromPlayer = 0.0f;
	bool bIsShown = true;
	bool bIsOnScreen = false;
};

/**
 * Central manager for world-anchored UI markers, split into a hot path and a cold path.
 *
 * The expensive observation that drives this design: not all per-marker work needs to happen at
 * the same rate.
 *
 *   HOT path  - Tick(), every frame: project the world position to screen and move the widget.
 *               This MUST be per-frame or markers visibly lag/jitter behind moving targets.
 *
 *   COLD path - UpdateMarkers(), on a 10 Hz timer: distance-to-player, distance culling, and
 *               on/off-screen state. These tolerate a coarse update rate; the player cannot
 *               perceive a marker being culled 50 ms "late".
 *
 * Splitting the two keeps the unavoidable per-frame cost as small as possible and pushes the
 * heavier bookkeeping onto a fixed, frame-rate-independent budget. The player controller is
 * cached so the hot path never calls GetFirstPlayerController(). See README "Hot/Cold Split".
 */
UCLASS()
class UIPERFORMANCETOOLKIT_API UWorldMarkerSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Register a marker. Returns a handle used to update or remove it; INDEX_NONE on failure. */
	UFUNCTION(BlueprintCallable, Category = "Markers")
	int32 RegisterMarker(AActor* Target, UWidget* Widget, FVector WorldOffset, bool bHideAfterDistance, float HideDistance);

	UFUNCTION(BlueprintCallable, Category = "Markers")
	void UnregisterMarker(int32 Handle);

	// UTickableWorldSubsystem - HOT path.
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	// UWorldSubsystem
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	/** COLD path: distance + culling + screen-state bookkeeping. Driven by a timer. */
	void UpdateMarkers();

private:
	APlayerController* GetCachedPlayerController();
	void ProjectAndPositionMarker(FWorldMarker& Marker, APlayerController* PC);

	/** Sparse store: handles are indices; removed slots have a null Widget and are reused. */
	UPROPERTY()
	TArray<FWorldMarker> Markers;

	TArray<int32> FreeList;

	UPROPERTY()
	TWeakObjectPtr<APlayerController> CachedPC = nullptr;

	FTimerHandle ColdUpdateTimer;

	/** Cold-path update period in seconds (10 Hz). */
	float ColdUpdateFrequency = 0.1f;
};
