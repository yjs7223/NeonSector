// Fill out your copyright notice in the Description page of Project Settings.


#include "NUI_HideoutWidget.h"

#include "Components/EditableTextBox.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

#include "System/NGameInstance_Neon.h"
#include "System/NCoopSubsystem.h"   
#include "System/NHideoutLocalPlayerSubsystem.h"
#include "PlayerController/NPlayerController_Hideout.h"
#include "NPlayerState.h"

namespace
{
    static const TCHAR* BoolToHideoutText(bool bValue)
    {
        return bValue ? TEXT("true") : TEXT("false");
    }
}

void UNUI_HideoutWidget::NativeConstruct()
{
    Super::NativeConstruct();

    CachedInteractiveVisibility = GetVisibility();

    if (ANPlayerController_Hideout* PC = Cast<ANPlayerController_Hideout>(GetOwningPlayer()))
    {
        PC->OnOpenMenuRootTab.AddUObject(this, &UNUI_HideoutWidget::HandleMenuRootOpened);
        PC->OnCloseMenuRoot.AddUObject(this, &UNUI_HideoutWidget::HandleMenuRootClosed);
        PC->OnHideoutInviteStatusChanged.AddUObject(this, &UNUI_HideoutWidget::HandleInviteStatusChanged);
    }

    InitHideoutWidget();

}

FReply UNUI_HideoutWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

    return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UNUI_HideoutWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
    const FVector2D LocalClickPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());

    return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UNUI_HideoutWidget::NativeDestruct()
{
    if (ANPlayerController_Hideout* PC = Cast<ANPlayerController_Hideout>(GetOwningPlayer()))
    {
        PC->OnOpenMenuRootTab.RemoveAll(this);
        PC->OnCloseMenuRoot.RemoveAll(this);
        PC->OnHideoutInviteStatusChanged.RemoveAll(this);
    }

    if (Button_Ready)
    {
        Button_Ready->OnClicked.RemoveDynamic(this, 
            &UNUI_HideoutWidget::OnClicked_Ready);
    }

    Super::NativeDestruct();
}

void UNUI_HideoutWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    if (!bCompleteInit)
    {
        bCompleteInit = InitHideoutWidget();
    }
}


void UNUI_HideoutWidget::UpdateReadyText(const TArray<FPlayerProfileData>& p_RaedyArray)
{
    const FPlayerProfileData* p1Data = p_RaedyArray.Num() > 0 ? &p_RaedyArray[0] : nullptr;
    const FPlayerProfileData* p2Data = p_RaedyArray.Num() > 1 ? &p_RaedyArray[1] : nullptr;

    if (Host_ReadyText)
    {
        if (p1Data)
        {
            Host_ReadyText->SetText(FText::FromString(p1Data->bIsReady ? "P1 Ready." : "P1 not Ready."));
        }
        else
        {
            Host_ReadyText->SetText(FText::FromString("P1 not exist."));
        }
    }

    if (Client_ReadyText)
    {
        if (p2Data)
        {
            Client_ReadyText->SetText(FText::FromString(p2Data->bIsReady ? "P2 Ready." : "P2 not Ready."));
        }
        else
        {
            Client_ReadyText->SetText(FText::FromString("P2 not exist."));
        }
    }

    // 내 Ready 상태 캐시도 최신화(내 PC의 PlayerState 기준)
    if (APlayerController* PC = GetOwningPlayer())
    {
        if (ANPlayerState* PS = PC->GetPlayerState<ANPlayerState>())
        {
            bIsLocalReady = PS->GetIsReady();

        }
    }
}

void UNUI_HideoutWidget::OnClicked_Ready()
{
    //레디변수 수정
    ANPlayerController_Hideout* PC = Cast<ANPlayerController_Hideout>(GetOwningPlayer());
    if (!PC) return;

    // 토글
    const bool bNewReady = !bIsLocalReady;
    PC->Request_SetReady(bNewReady);
}

void UNUI_HideoutWidget::OnClicked_Start()
{
    if (!GetOwningPlayer()->HasAuthority())
    {
        return;
    }

    UNGameInstance_Neon* gi = Cast<UNGameInstance_Neon>(GetGameInstance());
    if (!gi) return;

    UNCoopSubsystem* cs = gi->GetSubsystem<UNCoopSubsystem>();
    if (!cs) return;
    
    if (cs->CheckAllReady())
    {
        gi->ServerTravelToRaid(0);
    }
}

bool UNUI_HideoutWidget::InitHideoutWidget()
{
    if (ANPlayerController_Hideout* PC = Cast<ANPlayerController_Hideout>(GetOwningPlayer()))
    {
        bCanSendInvite = PC->HasAuthority();

        if (ANPlayerState* PS = PC->GetPlayerState<ANPlayerState>())
        {
            bIsLocalReady = PS->GetIsReady();
            PC->OnUpdateReadyChanged.AddUObject(this, &UNUI_HideoutWidget::UpdateReadyText);
            PC->Request_SetReady(false);
            PC->Request_RegisterHideoutData();

        }
        else
        {
            return false;
        }
    }
    else
    {
        return false;
    }

    if (Button_StartRaid)
    {
        if (!Button_StartRaid->OnClicked.IsBound())
        {
            Button_StartRaid->OnClicked.AddDynamic(this, &UNUI_HideoutWidget::OnClicked_Start);
        }
    }

    if (Button_Ready)
    {
        if (!Button_Ready->OnClicked.IsBound())
        {
            Button_Ready->OnClicked.AddDynamic(this, &UNUI_HideoutWidget::OnClicked_Ready);
        }
    }

    UpdateInviteWidgetState();

    return true;
}

void UNUI_HideoutWidget::HandleMenuRootOpened(int32 TabIndex)
{
    if (!bMenuRootInputSuppressed)
    {
        CachedInteractiveVisibility = GetVisibility();
        bCachedInteractiveEnabled = GetIsEnabled();
        CachedInteractiveOpacity = GetRenderOpacity();
        bMenuRootInputSuppressed = true;
    }

    SetIsEnabled(false);
    SetRenderOpacity(0.f);
    SetVisibility(ESlateVisibility::HitTestInvisible);

}

void UNUI_HideoutWidget::HandleMenuRootClosed()
{
    if (!bMenuRootInputSuppressed)
    {
        return;
    }

    SetIsEnabled(bCachedInteractiveEnabled);
    SetRenderOpacity(CachedInteractiveOpacity);
    SetVisibility(CachedInteractiveVisibility);
    bMenuRootInputSuppressed = false;

}

void UNUI_HideoutWidget::HandleInviteStatusChanged(const FString& InMessage)
{
    SetInviteStatus(InMessage);
}

void UNUI_HideoutWidget::UpdateInviteWidgetState()
{
    if (Button_Invite)
    {
        Button_Invite->SetIsEnabled(false);
        Button_Invite->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (Invite_StatusText)
    {
        Invite_StatusText->SetVisibility(ESlateVisibility::Visible);
        Invite_StatusText->SetText(FText::FromString(bCanSendInvite
            ? TEXT("Use invite key to open Steam invite.")
            : TEXT("Waiting for host invite.")));
    }
}

void UNUI_HideoutWidget::SetInviteStatus(const FString& InMessage)
{
    if (Invite_StatusText)
    {
        Invite_StatusText->SetText(FText::FromString(InMessage));
    }
}
