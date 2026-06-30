// Copyright (c) 2026 Vladyslav Guba. Licensed under the MIT License.

#include "Widgets/PerfDamageNumberWidget.h"
#include "Components/TextBlock.h"
#include "Components/CanvasPanelSlot.h"
#include "Curves/CurveFloat.h"

UPerfDamageNumberWidget::UPerfDamageNumberWidget()
{
	UpdateFrequency = 0.1f; // 10 Hz - drift is curve-sampled so this still looks smooth.
}

void UPerfDamageNumberWidget::Activate(float Damage, FVector2D ScreenPosition, float LifeSeconds)
{
	bIsActive = true;
	ElapsedTime = 0.0f;
	TimeToLive = FMath::Max(LifeSeconds, KINDA_SMALL_NUMBER);
	OriginScreenPosition = ScreenPosition;

	if (DamageText)
	{
		DamageText->SetText(FText::AsNumber(FMath::RoundToInt(Damage)));
	}

	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
	{
		CanvasSlot->SetPosition(OriginScreenPosition);
	}

	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UPerfDamageNumberWidget::OnTimedUpdate_Implementation()
{
	if (!bIsActive)
	{
		return;
	}

	ElapsedTime += GetUpdateDelta();
	const float LifeFraction = ElapsedTime / TimeToLive;

	if (LifeFraction >= 1.0f)
	{
		Deactivate();
		return;
	}

	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
	{
		const float OffsetX = DriftCurveX ? DriftCurveX->GetFloatValue(LifeFraction) * DriftScale : 0.0f;
		const float OffsetY = DriftCurveY ? DriftCurveY->GetFloatValue(LifeFraction) * DriftScale : 0.0f;
		CanvasSlot->SetPosition(OriginScreenPosition + FVector2D(OffsetX, OffsetY));
	}
}

void UPerfDamageNumberWidget::Deactivate()
{
	bIsActive = false;
	// Collapsed (not Hidden) so Slate skips layout and paint entirely while pooled.
	SetVisibility(ESlateVisibility::Collapsed);
}
