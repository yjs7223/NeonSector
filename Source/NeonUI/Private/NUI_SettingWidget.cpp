#include "NUI_SettingWidget.h"

#include "MainMenu/UNUI_SettingsContentWidget.h"
#include "NUI_MenuRootWidget.h"
#include "NPlayerState.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "PlayerController/NPlayerController.h"
#include "System/NGameInstance_Neon.h"
#include "System/NMenuActionSubsystem.h"
#include "System/NSaveManagementSubsystem.h"

void UNUI_SettingWidget::SetMenuRootWidget(UNUI_MenuRootWidget* InMenuRoot)
{
	CachedMenuRoot = InMenuRoot;
}

void UNUI_SettingWidget::OpenSettingsPanel()
{
	ShowSettingsPanel();
	if (SettingsContentWidget)
	{
		SettingsContentWidget->OpenSettings();
	}

	SetVisibility(ESlateVisibility::Visible);
	SetIsEnabled(true);
}

void UNUI_SettingWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ApplyDefaultLabels();
	BindEscMenuEvents();
	BindSettingsContentEvents();
	ShowEscMenu();
}

void UNUI_SettingWidget::NativeDestruct()
{
	if (PendingQuitSaveSubsystem)
	{
		PendingQuitSaveSubsystem->OnPlayerSaveFinished.RemoveAll(this);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(QuitSaveTimeoutHandle);
		World->GetTimerManager().ClearTimer(MainMenuSaveTimeoutHandle);
	}

	Super::NativeDestruct();
}

void UNUI_SettingWidget::OnClickedContinue()
{

	if (UNUI_MenuRootWidget* MenuRoot = ResolveMenuRoot())
	{
		MenuRoot->CloseMenu();
	}
	else
	{
		RemoveFromParent();
	}
}

void UNUI_SettingWidget::OnClickedSettings()
{
	OpenSettingsPanel();
}

void UNUI_SettingWidget::OnClickedMainMenu()
{
	UNUI_MenuRootWidget* MenuRoot = ResolveMenuRoot();
	if (MenuRoot && MenuRoot->ResolveCurrentGamePhase() == ENGamePhase::Hideout)
	{
		BeginMainMenuAfterHideoutSave();
		return;
	}

	ReturnToMainMenuNow();
}

void UNUI_SettingWidget::ReturnToMainMenuNow()
{
	if (UNGameInstance_Neon* NeonGameInstance = GetGameInstance<UNGameInstance_Neon>())
	{
		NeonGameInstance->ReturnToMainMenuWithMessage(TEXT(""), false);
		return;
	}

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UNMenuActionSubsystem* MenuActionSubsystem = GameInstance->GetSubsystem<UNMenuActionSubsystem>())
		{
			MenuActionSubsystem->RequestOpenMainMenuLevel(this);
			return;
		}
	}

	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Level/L_MainMenuLevel")));
}

void UNUI_SettingWidget::OnClickedQuit()
{
	UNUI_MenuRootWidget* MenuRoot = ResolveMenuRoot();
	if (MenuRoot && MenuRoot->ResolveCurrentGamePhase() == ENGamePhase::Hideout)
	{
		BeginQuitAfterHideoutSave();
		return;
	}

	QuitGameNow();
}

void UNUI_SettingWidget::HandleSettingsContentClosed()
{
	ShowEscMenu();
}

void UNUI_SettingWidget::QuitGameNow()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UNUI_SettingWidget::BeginMainMenuAfterHideoutSave()
{
	if (bPendingMainMenuAfterSave || bPendingQuitAfterSave)
	{
		return;
	}

	ANPlayerState* LocalPlayerState = GetOwningPlayerState<ANPlayerState>();
	if (!LocalPlayerState)
	{
		ReturnToMainMenuNow();
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		ReturnToMainMenuNow();
		return;
	}

	UNSaveManagementSubsystem* SaveSubsystem = GI->GetSubsystem<UNSaveManagementSubsystem>();
	if (!SaveSubsystem)
	{
		ReturnToMainMenuNow();
		return;
	}

	const FString LocalPlayerId = LocalPlayerState->GetLocalPlayerId();
	if (LocalPlayerId.IsEmpty())
	{
		ReturnToMainMenuNow();
		return;
	}

	bPendingMainMenuAfterSave = true;
	PendingQuitSavePlayerState = LocalPlayerState;
	PendingQuitSaveSubsystem = SaveSubsystem;
	PendingQuitSaveSubsystem->OnPlayerSaveFinished.RemoveAll(this);
	PendingQuitSaveSubsystem->OnPlayerSaveFinished.AddUObject(this, &UNUI_SettingWidget::HandleMainMenuSaveFinished);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MainMenuSaveTimeoutHandle);
		World->GetTimerManager().SetTimer(
			MainMenuSaveTimeoutHandle,
			this,
			&UNUI_SettingWidget::HandleMainMenuSaveTimeout,
			3.0f,
			false);
	}

	LocalPlayerState->Request_SavePlayerData();
}

void UNUI_SettingWidget::BeginQuitAfterHideoutSave()
{
	if (bPendingQuitAfterSave || bPendingMainMenuAfterSave)
	{
		return;
	}

	ANPlayerState* LocalPlayerState = GetOwningPlayerState<ANPlayerState>();
	if (!LocalPlayerState)
	{
		QuitGameNow();
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		QuitGameNow();
		return;
	}

	UNSaveManagementSubsystem* SaveSubsystem = GI->GetSubsystem<UNSaveManagementSubsystem>();
	if (!SaveSubsystem)
	{
		QuitGameNow();
		return;
	}

	const FString LocalPlayerId = LocalPlayerState->GetLocalPlayerId();
	if (LocalPlayerId.IsEmpty())
	{
		QuitGameNow();
		return;
	}

	bPendingQuitAfterSave = true;
	PendingQuitSavePlayerState = LocalPlayerState;
	PendingQuitSaveSubsystem = SaveSubsystem;
	PendingQuitSaveSubsystem->OnPlayerSaveFinished.RemoveAll(this);
	PendingQuitSaveSubsystem->OnPlayerSaveFinished.AddUObject(this, &UNUI_SettingWidget::HandleQuitSaveFinished);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(QuitSaveTimeoutHandle);
		World->GetTimerManager().SetTimer(
			QuitSaveTimeoutHandle,
			this,
			&UNUI_SettingWidget::HandleQuitSaveTimeout,
			3.0f,
			false);
	}

	LocalPlayerState->Request_SavePlayerData();
}

void UNUI_SettingWidget::HandleQuitSaveFinished(const FString& InPlayerId, bool bSuccess)
{
	if (!bPendingQuitAfterSave || !PendingQuitSavePlayerState)
	{
		return;
	}

	if (InPlayerId != PendingQuitSavePlayerState->GetLocalPlayerId())
	{
		return;
	}


	if (PendingQuitSaveSubsystem)
	{
		PendingQuitSaveSubsystem->OnPlayerSaveFinished.RemoveAll(this);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(QuitSaveTimeoutHandle);
	}

	bPendingQuitAfterSave = false;
	PendingQuitSavePlayerState = nullptr;
	PendingQuitSaveSubsystem = nullptr;
	QuitGameNow();
}

void UNUI_SettingWidget::HandleMainMenuSaveFinished(const FString& InPlayerId, bool bSuccess)
{
	if (!bPendingMainMenuAfterSave || !PendingQuitSavePlayerState)
	{
		return;
	}

	if (InPlayerId != PendingQuitSavePlayerState->GetLocalPlayerId())
	{
		return;
	}

	if (PendingQuitSaveSubsystem)
	{
		PendingQuitSaveSubsystem->OnPlayerSaveFinished.RemoveAll(this);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MainMenuSaveTimeoutHandle);
	}

	bPendingMainMenuAfterSave = false;
	PendingQuitSavePlayerState = nullptr;
	PendingQuitSaveSubsystem = nullptr;
	ReturnToMainMenuNow();
}

void UNUI_SettingWidget::HandleQuitSaveTimeout()
{
	if (PendingQuitSaveSubsystem)
	{
		PendingQuitSaveSubsystem->OnPlayerSaveFinished.RemoveAll(this);
	}

	bPendingQuitAfterSave = false;
	PendingQuitSavePlayerState = nullptr;
	PendingQuitSaveSubsystem = nullptr;
	QuitGameNow();
}

void UNUI_SettingWidget::HandleMainMenuSaveTimeout()
{
	if (PendingQuitSaveSubsystem)
	{
		PendingQuitSaveSubsystem->OnPlayerSaveFinished.RemoveAll(this);
	}

	bPendingMainMenuAfterSave = false;
	PendingQuitSavePlayerState = nullptr;
	PendingQuitSaveSubsystem = nullptr;
	ReturnToMainMenuNow();
}

UNUI_MenuRootWidget* UNUI_SettingWidget::ResolveMenuRoot() const
{
	if (CachedMenuRoot)
	{
		return CachedMenuRoot;
	}

	return GetTypedOuter<UNUI_MenuRootWidget>();
}

void UNUI_SettingWidget::ApplyDefaultLabels()
{
	if (Text_Title)
	{
		Text_Title->SetText(INVTEXT("Settings"));
	}

	if (Text_Continue)
	{
		Text_Continue->SetText(INVTEXT("Continue"));
	}

	if (Text_Settings)
	{
		Text_Settings->SetText(INVTEXT("Settings"));
	}

	if (Text_Quit)
	{
		Text_Quit->SetText(INVTEXT("Quit Game"));
	}
}

void UNUI_SettingWidget::BindEscMenuEvents()
{
	if (Button_Continue)
	{
		Button_Continue->OnClicked.AddDynamic(this, &UNUI_SettingWidget::OnClickedContinue);
	}

	if (Button_Settings)
	{
		Button_Settings->OnClicked.AddDynamic(this, &UNUI_SettingWidget::OnClickedSettings);
	}

	if (Button_MainMenu)
	{
		Button_MainMenu->OnClicked.AddDynamic(this, &UNUI_SettingWidget::OnClickedMainMenu);
	}

	if (Button_Quit)
	{
		Button_Quit->OnClicked.AddDynamic(this, &UNUI_SettingWidget::OnClickedQuit);
	}
}

void UNUI_SettingWidget::BindSettingsContentEvents()
{
	if (!SettingsContentWidget)
	{
		return;
	}

	SettingsContentWidget->OnApplyCompleted.AddDynamic(this, &UNUI_SettingWidget::HandleSettingsContentClosed);
	SettingsContentWidget->OnCancelRequested.AddDynamic(this, &UNUI_SettingWidget::HandleSettingsContentClosed);
}

void UNUI_SettingWidget::ShowEscMenu()
{
	if (MenuSwitcher)
	{
		MenuSwitcher->SetActiveWidgetIndex(0);
	}

	if (Panel_EscMenu)
	{
		Panel_EscMenu->SetVisibility(ESlateVisibility::Visible);
	}

	if (Panel_Settings)
	{
		Panel_Settings->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (CanvasPanel_Settings)
	{
		CanvasPanel_Settings->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UNUI_SettingWidget::ShowSettingsPanel()
{
	if (MenuSwitcher)
	{
		MenuSwitcher->SetActiveWidgetIndex(1);
	}

	if (Panel_EscMenu)
	{
		Panel_EscMenu->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (Panel_Settings)
	{
		Panel_Settings->SetVisibility(ESlateVisibility::Visible);
	}

	if (CanvasPanel_Settings)
	{
		CanvasPanel_Settings->SetVisibility(ESlateVisibility::Visible);
	}
}
