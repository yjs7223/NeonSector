// Fill out your copyright notice in the Description page of Project Settings.

#include "NUI_InfoWidget.h"
#include "Components/Border.h"
#include "Components/Widget.h"
#include "System/NGameInstance_Neon.h"

void UNUI_InfoWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// GameInstance에 저장된 상태를 읽어 초기화 (레벨 이동 후에도 유지)
	if (UNGameInstance_Neon* GI = GetGameInstance<UNGameInstance_Neon>())
	{
		bControllerTextVisible = GI->bHelpUIVisible;
	}

	SetControllerTextVisible(bControllerTextVisible);
}

void UNUI_InfoWidget::ToggleControllerText()
{
	SetControllerTextVisible(!bControllerTextVisible);
}

void UNUI_InfoWidget::SetControllerTextVisible(bool bVisible)
{
	bControllerTextVisible = bVisible;

	// GameInstance에 상태 저장 — 레벨 이동 후에도 유지됨
	if (UNGameInstance_Neon* GI = GetGameInstance<UNGameInstance_Neon>())
	{
		GI->bHelpUIVisible = bVisible;
	}

	if (Text_Controller)
	{
		Text_Controller->SetRenderOpacity(bControllerTextVisible ? 1.f : 0.f);
	}

	if (TextBox)
	{
		TextBox->SetRenderOpacity(bControllerTextVisible ? 1.f : 0.f);
	}

	if (Border_Background)
	{
		Border_Background->SetRenderOpacity(bControllerTextVisible ? 1.f : 0.f);
	}
}
