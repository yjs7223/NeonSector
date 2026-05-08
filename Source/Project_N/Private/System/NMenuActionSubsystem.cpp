#include "System/NMenuActionSubsystem.h"

#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	const TCHAR* MainMenuLevelPath = TEXT("/Game/Level/L_MainMenuLevel");
}

void UNMenuActionSubsystem::RequestShowTitleMainPage()
{
	OnShowTitleMainPageRequested.Broadcast();
	OnMenuFocusTargetRequested.Broadcast(EMenuFocusTarget::TitleMainMenu);
}

void UNMenuActionSubsystem::RequestOpenMainMenuLevel(UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return;
	}

	UGameplayStatics::OpenLevel(WorldContextObject, FName(MainMenuLevelPath));
}

void UNMenuActionSubsystem::RequestFocusTarget(EMenuFocusTarget FocusTarget)
{
	OnMenuFocusTargetRequested.Broadcast(FocusTarget);
}

void UNMenuActionSubsystem::RequestQuit(UObject* WorldContextObject, APlayerController* OwningPlayer)
{
	if (!WorldContextObject)
	{
		return;
	}

	UKismetSystemLibrary::QuitGame(WorldContextObject, OwningPlayer, EQuitPreference::Quit, false);
}
