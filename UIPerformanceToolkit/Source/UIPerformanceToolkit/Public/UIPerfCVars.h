// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

/**
 * Console variables used to isolate and toggle UI cost while profiling.
 *
 * When chasing a frame-time regression you want to subtract UI subsystems one at a time and watch
 * the GPU/CPU cost move. These toggles do exactly that without recompiling or editing content.
 * They compile out of Shipping builds, so they cost nothing in the shipped game.
 *
 * Usage in console:
 *   uiperf.Markers 0      - disable world-marker updates
 *   uiperf.HUDWidgets 0   - disable timer-driven HUD widget updates
 */
namespace UIPerfCVars
{
	/** True unless markers have been disabled via uiperf.Markers 0. Always true in Shipping. */
	UIPERFORMANCETOOLKIT_API bool AreMarkersEnabled();

	/** True unless HUD widgets have been disabled via uiperf.HUDWidgets 0. Always true in Shipping. */
	UIPERFORMANCETOOLKIT_API bool AreHUDWidgetsEnabled();
}
