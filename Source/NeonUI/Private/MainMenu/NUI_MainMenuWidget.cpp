#include "MainMenu/NUI_MainMenuWidget.h"

#include "MainMenu/NUI_MenuFlowWidget.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "System/NCoopSubsystem.h"
#include "System/NGameInstance_Neon.h"
#include "NPlayerState.h"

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


void UNUI_MainMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (BtnHostOnline) BtnHostOnline->OnClicked.AddDynamic(this, &UNUI_MainMenuWidget::OnHostOnlineClicked);
    if (BtnJoin) BtnJoin->OnClicked.AddDynamic(this, &UNUI_MainMenuWidget::OnJoinClicked);
    if (Btn_Back) Btn_Back->OnClicked.AddDynamic(this, &UNUI_MainMenuWidget::OnBackClicked);

    if (BtnHostLan)
    {
        BtnHostLan->SetIsEnabled(false);
        BtnHostLan->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (BtnJoinLan)
    {
        BtnJoinLan->SetIsEnabled(false);
        BtnJoinLan->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (TxtIP)
    {
        TxtIP->SetIsEnabled(false);
        TxtIP->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (IPText)
    {
        IPText->SetVisibility(ESlateVisibility::Collapsed);
    }

    ApplyInputLabelFont(IPText);
    ApplyInputLabelFont(IDText);

    
    if (UNGameInstance_Neon* GI = Cast<UNGameInstance_Neon>(GetGameInstance()))
    {
        GI->OnSessionStateChanged.AddUObject(this, &UNUI_MainMenuWidget::HandleSessionStateChanged);
    }

    SetStatus("Ready.");
}

void UNUI_MainMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (UNGameInstance_Neon* GI = Cast<UNGameInstance_Neon>(GetGameInstance()))
    {
        const FString PendingMessage = GI->ConsumePendingMainMenuMessage();
        if (!PendingMessage.IsEmpty())
        {
            SetStatus(PendingMessage);
        }
    }
}

void UNUI_MainMenuWidget::SetStatus(const FString& Msg)
{
    if (TxtStatus) TxtStatus->SetText(FText::FromString(Msg));
}

void UNUI_MainMenuWidget::ApplyInputLabelFont(UTextBlock* TargetText) const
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

void UNUI_MainMenuWidget::OnHostOnlineClicked()
{
    if (UNGameInstance_Neon* GI = Cast<UNGameInstance_Neon>(GetGameInstance()))
    {
        if (UNCoopSubsystem* CoopSubsystem = GI->GetSubsystem<UNCoopSubsystem>())
        {
            CoopSubsystem->SetLocalPlayerProfile(ResolveOnlinePlayerProfile(this, TextId, TEXT("PlayerID_0")));
        }

        SetStatus("Hosting_OnlineSession");

        GI->StartHosting();
    }
}

void UNUI_MainMenuWidget::OnHostLanClicked()
{
    SetStatus("LAN hosting is disabled. Use Steam online host.");
}

void UNUI_MainMenuWidget::OnJoinClicked()
{
    UNGameInstance_Neon* GI = Cast<UNGameInstance_Neon>(GetGameInstance());
    if (!GI) return;

    UNCoopSubsystem* cs = GI->GetSubsystem<UNCoopSubsystem>();
    if (cs)
    {
        cs->SetLocalPlayerProfile(ResolveOnlinePlayerProfile(this, TextId, TEXT("PlayerID_1")));
    }

    SetStatus("Waiting_SteamInvite.");
}

void UNUI_MainMenuWidget::OnJoinLanClicked()
{
    SetStatus("LAN join is disabled. Join through Steam invite.");
}

void UNUI_MainMenuWidget::OnBackClicked()
{
    TSubclassOf<UNUI_MenuFlowWidget> TargetMenuFlowClass = MenuFlowWidgetClass;
    if (!TargetMenuFlowClass)
    {
        TargetMenuFlowClass = LoadClass<UNUI_MenuFlowWidget>(
            nullptr,
            TEXT("/Game/UI/MainMenu/WBP_MenuFlow.WBP_MenuFlow_C"));
    }

    if (!TargetMenuFlowClass)
    {
        return;
    }

    UNUI_MenuFlowWidget* MenuFlow = CreateWidget<UNUI_MenuFlowWidget>(GetOwningPlayer(), TargetMenuFlowClass);
    if (!MenuFlow)
    {
        return;
    }

    RemoveFromParent();
    MenuFlow->AddToViewport();
    MenuFlow->ShowMainMenuPage();
}

void UNUI_MainMenuWidget::HandleSessionStateChanged(int32 NewState)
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
        SetStatus("Ready.");
        break;
    case EOnlineSessionFlowState::Hosting:
        SetStatus("Hosting_OnlineSession");
        break;
    case EOnlineSessionFlowState::Hosted:
        SetStatus("Hosted_OnlineSession");
        break;
    case EOnlineSessionFlowState::Finding:
        SetStatus("Finding_OnlineSession.");
        break;
    case EOnlineSessionFlowState::Joining:
        SetStatus("Joining_OnlineSession.");
        break;
    case EOnlineSessionFlowState::Joined:
        SetStatus("Joined_OnlineSession");
        break;
    case EOnlineSessionFlowState::Travelling:
        SetStatus("Travelling.");
        break;
    case EOnlineSessionFlowState::Closing:
        SetStatus("Closing_Session.");
        break;
    case EOnlineSessionFlowState::Failed:
        SetStatus("Session_Failed.");
        break;
    default:
        break;
    }
}
