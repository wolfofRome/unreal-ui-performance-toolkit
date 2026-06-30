// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#include "Widgets/TimerDrivenWidget.h"
#include "UIPerfCVars.h"
#include "TimerManager.h"
#include "Engine/World.h"

void UTimerDrivenWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RestartUpdateTimer();
}

void UTimerDrivenWidget::NativeDestruct()
{
	StopUpdateTimer();
	Super::NativeDestruct();
}

void UTimerDrivenWidget::RestartUpdateTimer()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();
	TimerManager.ClearTimer(UpdateTimerHandle);

	// A zero/negative frequency would make the timer fire every frame, defeating the purpose.
	if (UpdateFrequency <= 0.0f)
	{
		ensureMsgf(false, TEXT("%s has UpdateFrequency <= 0; timer not started."), *GetName());
		return;
	}

	TimerManager.SetTimer(
		UpdateTimerHandle,
		this,
		&UTimerDrivenWidget::HandleTimedUpdate,
		UpdateFrequency,
		/*bLoop=*/true);
}

void UTimerDrivenWidget::HandleTimedUpdate()
{
	// Global profiling toggle (uiperf.HUDWidgets). Always enabled in Shipping.
	if (!UIPerfCVars::AreHUDWidgetsEnabled())
	{
		return;
	}
	OnTimedUpdate();
}

void UTimerDrivenWidget::StopUpdateTimer()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(UpdateTimerHandle);
	}
}

void UTimerDrivenWidget::OnTimedUpdate_Implementation()
{
	// Subclasses override. Intentionally empty.
}
