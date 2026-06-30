// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#include "UIPerfCVars.h"
#include "HAL/IConsoleManager.h"

namespace UIPerfCVars
{
#if !UE_BUILD_SHIPPING
	static int32 GMarkersEnabled = 1;
	static FAutoConsoleVariableRef CVarMarkersEnabled(
		TEXT("uiperf.Markers"),
		GMarkersEnabled,
		TEXT("Enable (1) or disable (0) world-marker updates. Profiling aid; non-shipping only."),
		ECVF_Default);

	static int32 GHUDWidgetsEnabled = 1;
	static FAutoConsoleVariableRef CVarHUDWidgetsEnabled(
		TEXT("uiperf.HUDWidgets"),
		GHUDWidgetsEnabled,
		TEXT("Enable (1) or disable (0) timer-driven HUD widget updates. Profiling aid; non-shipping only."),
		ECVF_Default);
#endif

	bool AreMarkersEnabled()
	{
#if UE_BUILD_SHIPPING
		return true;
#else
		return GMarkersEnabled != 0;
#endif
	}

	bool AreHUDWidgetsEnabled()
	{
#if UE_BUILD_SHIPPING
		return true;
#else
		return GHUDWidgetsEnabled != 0;
#endif
	}
}
