// Fill out your copyright notice in the Description page of Project Settings.

#include "MainMenu/NUI_MenuFlowWidget.h"

#include "MainMenu/UNUI_SettingsContentWidget.h"
#include "MainMenu/NUI_CreditWidget.h"
#include "Components/WidgetSwitcher.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Animation/WidgetAnimation.h"
#include "Blueprint/UserWidget.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Kismet/KismetSystemLibrary.h"
#include "System/NCoopSubsystem.h"
#include "System/NGameInstance_Neon.h"
#include "System/NMenuActionSubsystem.h"
#include "NPlayerState.h"
#include "TimerManager.h"

namespace
{
    FString ResolveFallbackPlayerId(UEditableTextBox* TextId, const FString& DefaultId)
    {
        if (!TextId)
        {
            return DefaultId;
        }

        const FString Input = TextId->GetText().ToString();
        return Input.IsEmpty() ? DefaultId : Input;
    }

    FPlayerProfileData ResolveOnlinePlayerProfile(UObject* WorldContextObject, UEditableTextBox* TextId, const FString& DefaultId)
    {
        FPlayerProfileData Profile;
        Profile.PlayerId = ResolveFallbackPlayerId(TextId, DefaultId);
        Profile.DisplayName = Profile.PlayerId;

        IOnlineSubsystem* OSS = IOnlineSubsystem::Get();
        if (!OSS)
        {
            return Profile;
        }

        IOnlineIdentityPtr Identity = OSS->GetIdentityInterface();
        if (!Identity.IsValid())
        {
            return Profile;
        }

        const TSharedPtr<const FUniqueNetId> UniqueId = Identity->GetUniquePlayerId(0);
        if (UniqueId.IsValid())
        {
            Profile.PlayerId = UniqueId->ToString();
        }

        const FString NickName = Identity->GetPlayerNickname(0);
        if (!NickName.IsEmpty())
        {
            Profile.DisplayName = NickName;
        }
        else if (!Profile.PlayerId.IsEmpty())
        {
            Profile.DisplayName = Profile.PlayerId;
        }

        return Profile;
    }
}

void UNUI_MenuFlowWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (Btn_StartGame) Btn_StartGame->OnClicked.AddDynamic(this, &UNUI_MenuFlowWidget::OnStartGameClicked);
    if (Btn_Settings)  Btn_Settings->OnClicked.AddDynamic(this,  &UNUI_MenuFlowWidget::OnSettingsClicked);
    if (Btn_Credits)   Btn_Credits->OnClicked.AddDynamic(this,   &UNUI_MenuFlowWidget::OnCreditsClicked);
    if (Btn_Quit)      Btn_Quit->OnClicked.AddDynamic(this,      &UNUI_MenuFlowWidget::OnQuitClicked);

    if (SettingsContentWidget)
    {
        SettingsContentWidget->OnApplyCompleted.AddDynamic(this, &UNUI_MenuFlowWidget::OnSettingsContentClosed);
        SettingsContentWidget->OnCancelRequested.AddDynamic(this, &UNUI_MenuFlowWidget::OnSettingsContentClosed);
    }

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UNMenuActionSubsystem* MenuActionSubsystem = GI->GetSubsystem<UNMenuActionSubsystem>())
        {
            MenuActionSubsystem->OnShowTitleMainPageRequested.AddUObject(this, &UNUI_MenuFlowWidget::HandleReturnToMainMenuRequested);
            MenuActionSubsystem->OnMenuFocusTargetRequested.AddUObject(this, &UNUI_MenuFlowWidget::ApplyRequestedFocus);
        }
    }

    ApplyInputLabelFont(IDText);

    if (UNGameInstance_Neon* NeonGI = Cast<UNGameInstance_Neon>(GetGameInstance()))
    {
        NeonGI->OnSessionStateChanged.AddUObject(this, &UNUI_MenuFlowWidget::HandleSessionStateChanged);

        const FString PendingMessage = NeonGI->ConsumePendingMainMenuMessage();
        SetStatus(PendingMessage.IsEmpty() ? TEXT("Ready.") : PendingMessage);
    }
    else
    {
        SetStatus(TEXT("Ready."));
    }

    if (CreditWidget)
    {
        CreditWidget->OnBackClicked.AddDynamic(this, &UNUI_MenuFlowWidget::OnCreditBackClicked);
    }

    if (Anim_IntroFade)
    {
        PlayAnimation(Anim_IntroFade);
    }

    GetWorld()->GetTimerManager().SetTimer(
        IntroTimerHandle,
        this,
        &UNUI_MenuFlowWidget::OnIntroFinished,
        4.5f,
        false
    );
}

void UNUI_MenuFlowWidget::NativeDestruct()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UNMenuActionSubsystem* MenuActionSubsystem = GI->GetSubsystem<UNMenuActionSubsystem>())
        {
            MenuActionSubsystem->OnShowTitleMainPageRequested.RemoveAll(this);
            MenuActionSubsystem->OnMenuFocusTargetRequested.RemoveAll(this);
        }
    }

    if (UNGameInstance_Neon* NeonGI = Cast<UNGameInstance_Neon>(GetGameInstance()))
    {
        NeonGI->OnSessionStateChanged.RemoveAll(this);
    }

    Super::NativeDestruct();
}

void UNUI_MenuFlowWidget::OnIntroFinished()
{
    if (!WidgetSwitcher) return;

    WidgetSwitcher->SetActiveWidgetIndex(1);

    if (Anim_TitleIn)       PlayAnimation(Anim_TitleIn);
    if (Anim_ContinueBlink) PlayAnimation(Anim_ContinueBlink, 0.f, 0);
}

FReply UNUI_MenuFlowWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    if (WidgetSwitcher && WidgetSwitcher->GetActiveWidgetIndex() == 1)
    {
        ShowMainMenuPage();
    }

    return FReply::Handled();
}

void UNUI_MenuFlowWidget::ShowMainMenuPage()
{
    if (!WidgetSwitcher)
    {
        return;
    }

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(IntroTimerHandle);
    }

    if (Anim_IntroFade) StopAnimation(Anim_IntroFade);
    if (Anim_ContinueBlink) StopAnimation(Anim_ContinueBlink);

    WidgetSwitcher->SetActiveWidgetIndex(2);

    if (Anim_MenuIn) PlayAnimation(Anim_MenuIn);
    FocusMainMenuButton();
}

void UNUI_MenuFlowWidget::HandleReturnToMainMenuRequested()
{
    ShowMainMenuPage();
}

void UNUI_MenuFlowWidget::ApplyRequestedFocus(EMenuFocusTarget FocusTarget)
{
    if (FocusTarget != EMenuFocusTarget::TitleMainMenu)
    {
        return;
    }

    FocusMainMenuButton();
}

void UNUI_MenuFlowWidget::FocusMainMenuButton()
{
    if (Btn_StartGame)
    {
        Btn_StartGame->SetKeyboardFocus();
        return;
    }

    SetKeyboardFocus();
}

void UNUI_MenuFlowWidget::SetStatus(const FString& Msg)
{
    if (TxtStatus)
    {
        TxtStatus->SetText(FText::FromString(Msg));
    }
}

void UNUI_MenuFlowWidget::ApplyInputLabelFont(UTextBlock* TargetText) const
{
    if (!TargetText)
    {
        return;
    }

    UObject* OrbitronBoldFont = LoadObject<UObject>(
        nullptr,
        TEXT("/Game/Asset/Font/Orbitron-Bold_Font.Orbitron-Bold_Font"));
    if (!OrbitronBoldFont)
    {
        return;
    }

    FSlateFontInfo FontInfo = TargetText->GetFont();
    FontInfo.FontObject = OrbitronBoldFont;
    TargetText->SetFont(FontInfo);
}

void UNUI_MenuFlowWidget::HandleSessionStateChanged(int32 NewState)
{
    if (UNGameInstance_Neon* GI = Cast<UNGameInstance_Neon>(GetGameInstance()))
    {
        const FString PendingMessage = GI->ConsumePendingMainMenuMessage();
        if (!PendingMessage.IsEmpty())
        {
            SetStatus(PendingMessage);
            return;
        }
    }

    switch (static_cast<EOnlineSessionFlowState>(NewState))
    {
    case EOnlineSessionFlowState::None:
        SetStatus(TEXT("Ready."));
        break;
    case EOnlineSessionFlowState::Hosting:
        SetStatus(TEXT("Hosting_OnlineSession"));
        break;
    case EOnlineSessionFlowState::Hosted:
        SetStatus(TEXT("Hosted_OnlineSession"));
        break;
    case EOnlineSessionFlowState::Finding:
        SetStatus(TEXT("Finding_OnlineSession."));
        break;
    case EOnlineSessionFlowState::Joining:
        SetStatus(TEXT("Joining_OnlineSession."));
        break;
    case EOnlineSessionFlowState::Joined:
        SetStatus(TEXT("Joined_OnlineSession"));
        break;
    case EOnlineSessionFlowState::Travelling:
        SetStatus(TEXT("Travelling."));
        break;
    case EOnlineSessionFlowState::Closing:
        SetStatus(TEXT("Closing_Session."));
        break;
    case EOnlineSessionFlowState::Failed:
        SetStatus(TEXT("Session_Failed."));
        break;
    default:
        break;
    }
}

void UNUI_MenuFlowWidget::OnStartGameClicked()
{
    if (UNGameInstance_Neon* GI = Cast<UNGameInstance_Neon>(GetGameInstance()))
    {
        if (UNCoopSubsystem* CoopSubsystem = GI->GetSubsystem<UNCoopSubsystem>())
        {
            CoopSubsystem->SetLocalPlayerProfile(ResolveOnlinePlayerProfile(this, TextId, TEXT("PlayerID_0")));
        }

        SetStatus(TEXT("Hosting_OnlineSession"));
        GI->StartHosting();
    }
}

void UNUI_MenuFlowWidget::OnSettingsClicked()
{
    if (WidgetSwitcher && SettingsPageIndex >= 0 && SettingsPageIndex < WidgetSwitcher->GetChildrenCount())
    {
        WidgetSwitcher->SetActiveWidgetIndex(SettingsPageIndex);
    }

    if (SettingsContentWidget)
    {
        SettingsContentWidget->OpenSettings();
        if (UGameInstance* GI = GetGameInstance())
        {
            if (UNMenuActionSubsystem* MenuActionSubsystem = GI->GetSubsystem<UNMenuActionSubsystem>())
            {
                MenuActionSubsystem->RequestFocusTarget(EMenuFocusTarget::TitleSettings);
            }
        }
        return;
    }

    if (!SettingsContentWidgetClass)
    {
        return;
    }

    SettingsContentWidget = CreateWidget<UUNUI_SettingsContentWidget>(GetOwningPlayer(), SettingsContentWidgetClass);
    if (SettingsContentWidget)
    {
        SettingsContentWidget->OnApplyCompleted.AddDynamic(this, &UNUI_MenuFlowWidget::OnSettingsContentClosed);
        SettingsContentWidget->OnCancelRequested.AddDynamic(this, &UNUI_MenuFlowWidget::OnSettingsContentClosed);
        SettingsContentWidget->AddToViewport();
        SettingsContentWidget->OpenSettings();
        if (UGameInstance* GI = GetGameInstance())
        {
            if (UNMenuActionSubsystem* MenuActionSubsystem = GI->GetSubsystem<UNMenuActionSubsystem>())
            {
                MenuActionSubsystem->RequestFocusTarget(EMenuFocusTarget::TitleSettings);
            }
        }
    }
}

void UNUI_MenuFlowWidget::OnSettingsContentClosed()
{
    if (WidgetSwitcher && WidgetSwitcher->GetActiveWidgetIndex() == SettingsPageIndex)
    {
        WidgetSwitcher->SetActiveWidgetIndex(2);
    }
    else if (SettingsContentWidget)
    {
        SettingsContentWidget->SetVisibility(ESlateVisibility::Collapsed);
    }
}

void UNUI_MenuFlowWidget::OnCreditsClicked()
{
    if (WidgetSwitcher)
    {
        int32 TargetPageIndex = CreditsPageIndex;
        if (CreditWidget)
        {
            const int32 CreditWidgetIndex = WidgetSwitcher->GetChildIndex(CreditWidget);
            if (CreditWidgetIndex != INDEX_NONE)
            {
                TargetPageIndex = CreditWidgetIndex;
            }
        }

        if (TargetPageIndex >= 0 && TargetPageIndex < WidgetSwitcher->GetChildrenCount())
        {
            WidgetSwitcher->SetActiveWidgetIndex(TargetPageIndex);
        }
    }

    if (CreditWidget)
    {
        CreditWidget->StartCreditScroll();
    }
}

void UNUI_MenuFlowWidget::OnCreditBackClicked()
{
    if (WidgetSwitcher)
    {
        WidgetSwitcher->SetActiveWidgetIndex(2);
    }
}

void UNUI_MenuFlowWidget::OnQuitClicked()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UNMenuActionSubsystem* MenuActionSubsystem = GI->GetSubsystem<UNMenuActionSubsystem>())
        {
            MenuActionSubsystem->RequestQuit(this, GetOwningPlayer());
            return;
        }
    }

    UKismetSystemLibrary::QuitGame(GetWorld(), GetOwningPlayer(), EQuitPreference::Quit, false);
}
