#include "MainMenu/NUI_TravelConfirmWidget.h"
#include "System/NTravelSaveSubsystem.h"

void UNUI_TravelConfirmWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Confirm)
	{
		Btn_Confirm->OnClicked.AddDynamic(this, &UNUI_TravelConfirmWidget::OnConfirmClicked);
	}
}

void UNUI_TravelConfirmWidget::OnConfirmClicked()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNTravelSaveSubsystem* TravelSys = GI->GetSubsystem<UNTravelSaveSubsystem>())
		{
			TravelSys->ConfirmTravel();
		}
	}
	RemoveFromParent();
}
