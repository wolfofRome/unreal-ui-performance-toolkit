// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#include "Markers/ParallelMarkerProjection.h"
#include "Async/ParallelFor.h"

namespace ParallelMarkerProjection
{
	void ProjectMarkers(const FMarkerProjectionInputs& In, TArray<FMarkerProjectionResult>& OutResults)
	{
		const int32 Num = In.WorldLocations.Num();

		// Pre-size the output so each iteration writes its own distinct index - no resizing, no
		// shared writes, so no locking is needed inside the parallel body.
		OutResults.SetNumUninitialized(Num);
		if (Num == 0)
		{
			return;
		}

		// Judgement, not dogma: for small batches run single-threaded so we never pay the task
		// scheduling overhead for work that finishes in microseconds anyway.
		const EParallelForFlags Flags = (Num < ParallelThreshold)
			? EParallelForFlags::ForceSingleThread
			: EParallelForFlags::None;

		const FMatrix& ViewProj = In.ViewProjectionMatrix;
		const FIntPoint Viewport = In.ViewportSize;
		const FVector PlayerLocation = In.PlayerLocation;

		ParallelFor(Num, [&In, &OutResults, &ViewProj, Viewport, PlayerLocation](int32 Index)
		{
			// PURE math only. Reading const inputs, writing one distinct output slot. Touching a
			// UObject, a widget, or the PlayerController here would be a data race.
			const FVector World = In.WorldLocations[Index];
			FMarkerProjectionResult& Result = OutResults[Index];

			Result.DistanceFromPlayer = FVector::Distance(World, PlayerLocation);

			const FVector4 Clip = ViewProj.TransformFVector4(FVector4(World, 1.0f));
			if (Clip.W <= KINDA_SMALL_NUMBER)
			{
				// Behind the camera / on the near plane - no valid screen position.
				Result.ScreenPosition = FVector2D::ZeroVector;
				Result.bOnScreen = false;
				return;
			}

			const float InvW = 1.0f / Clip.W;
			const FVector2D NormalizedDeviceCoord(Clip.X * InvW, Clip.Y * InvW); // -1..1 range

			Result.ScreenPosition.X = (NormalizedDeviceCoord.X * 0.5f + 0.5f) * Viewport.X;
			Result.ScreenPosition.Y = (1.0f - (NormalizedDeviceCoord.Y * 0.5f + 0.5f)) * Viewport.Y; // flip Y for screen space

			Result.bOnScreen =
				NormalizedDeviceCoord.X >= -1.0f && NormalizedDeviceCoord.X <= 1.0f &&
				NormalizedDeviceCoord.Y >= -1.0f && NormalizedDeviceCoord.Y <= 1.0f;
		}, Flags);
	}
}
