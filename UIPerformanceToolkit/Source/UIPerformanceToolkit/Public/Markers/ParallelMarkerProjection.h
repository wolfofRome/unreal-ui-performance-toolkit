// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

/**
 * Inputs for a batch world-to-screen projection. Everything here is gathered ONCE on the game
 * thread (matrix, viewport, locations) so the parallel kernel touches no engine state.
 */
struct FMarkerProjectionInputs
{
	/** World-space positions to project. */
	TArray<FVector> WorldLocations;

	/** Combined view-projection matrix, read on the game thread (e.g. ULocalPlayer::GetProjectionData). */
	FMatrix ViewProjectionMatrix = FMatrix::Identity;

	/** Render viewport size in pixels. */
	FIntPoint ViewportSize = FIntPoint(1920, 1080);

	/** Player position used for the distance field. */
	FVector PlayerLocation = FVector::ZeroVector;
};

/** Per-marker result. POD so the output array can be SetNumUninitialized and written in parallel. */
struct FMarkerProjectionResult
{
	FVector2D ScreenPosition = FVector2D::ZeroVector;
	float DistanceFromPlayer = 0.0f;
	bool bOnScreen = false;
};

/**
 * Batch world-to-screen projection that parallelises the per-marker maths.
 *
 * This is the "compute in parallel, apply on the game thread" pattern. The kernel below is pure
 * arithmetic on plain data - no UObject, no Slate, no PlayerController - so it is safe to run
 * across worker threads. The caller gathers inputs on the game thread, calls ProjectMarkers, then
 * applies the results to widgets on the game thread in a serial pass.
 *
 * IMPORTANT - this is deliberately NOT what the per-frame WorldMarkerSubsystem hot path uses.
 * There the marker count is small and each iteration must touch Slate (which is game-thread only),
 * so ParallelFor would be both unsafe and slower than the work it replaces. This kernel only earns
 * its keep when the count is large AND the per-item work is pure. See docs/07-parallel-projection.md.
 */
namespace ParallelMarkerProjection
{
	/** Below this many markers, ParallelFor's scheduling overhead outweighs the gain; run serial. */
	constexpr int32 ParallelThreshold = 256;

	/** Projects all WorldLocations into OutResults (resized to match). Blocks until complete. */
	UIPERFORMANCETOOLKIT_API void ProjectMarkers(const FMarkerProjectionInputs& In, TArray<FMarkerProjectionResult>& OutResults);
}
