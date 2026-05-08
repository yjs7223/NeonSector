#include "NUI_RaidStartLobbyWidget.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "NHideoutRaidStartZone.h"
#include "NPlayerState.h"
#include "PlayerController/NPlayerController_Hideout.h"
#include "System/NGameInstance_Neon.h"

void UNUI_RaidStartLobbyWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ANPlayerController_Hideout* HideoutPC = Cast<ANPlayerController_Hideout>(GetOwningPlayer()))
	{
		HideoutPC->OnOpenRaidStartLobby.AddUObject(this, &UNUI_RaidStartLobbyWidget::HandleOpenRaidStartLobby);
		HideoutPC->OnUpdateRaidStartLobby.AddUObject(this, &UNUI_RaidStartLobbyWidget::HandleUpdateRaidStartLobby);
		HideoutPC->OnCloseRaidStartLobby.AddUObject(this, &UNUI_RaidStartLobbyWidget::HandleCloseRaidStartLobby);
	}

	if (Button_StartRaid && !Button_StartRaid->OnClicked.IsBound())
	{
		Button_StartRaid->OnClicked.AddDynamic(this, &UNUI_RaidStartLobbyWidget::OnClicked_StartRaid);
	}

	if (Button_Close && !Button_Close->OnClicked.IsBound())
	{
		Button_Close->OnClicked.AddDynamic(this, &UNUI_RaidStartLobbyWidget::OnClicked_Close);
	}

	SetVisibility(ESlateVisibility::Collapsed);
}

void UNUI_RaidStartLobbyWidget::NativeDestruct()
{
	if (ANPlayerController_Hideout* HideoutPC = Cast<ANPlayerController_Hideout>(GetOwningPlayer()))
	{
		HideoutPC->OnOpenRaidStartLobby.RemoveAll(this);
		HideoutPC->OnUpdateRaidStartLobby.RemoveAll(this);
		HideoutPC->OnCloseRaidStartLobby.RemoveAll(this);
	}

	if (Button_StartRaid)
	{
		Button_StartRaid->OnClicked.RemoveDynamic(this, &UNUI_RaidStartLobbyWidget::OnClicked_StartRaid);
	}

	if (Button_Close)
	{
		Button_Close->OnClicked.RemoveDynamic(this, &UNUI_RaidStartLobbyWidget::OnClicked_Close);
	}

	Super::NativeDestruct();
}

void UNUI_RaidStartLobbyWidget::HandleOpenRaidStartLobby(ANHideoutRaidStartZone* RaidStartZone)
{
	CurrentRaidStartZone = RaidStartZone;
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

}

void UNUI_RaidStartLobbyWidget::HandleUpdateRaidStartLobby(const FHideoutRaidLobbySnapshot& Snapshot)
{
	CachedSnapshot = Snapshot;
	CurrentRaidStartZone = Snapshot.Zone;
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	RefreshFromSnapshot();

}

void UNUI_RaidStartLobbyWidget::HandleCloseRaidStartLobby(ANHideoutRaidStartZone* RaidStartZone)
{
	if (CurrentRaidStartZone && RaidStartZone && CurrentRaidStartZone != RaidStartZone)
	{
		return;
	}


	CurrentRaidStartZone = nullptr;
	CachedSnapshot = FHideoutRaidLobbySnapshot();
	SetVisibility(ESlateVisibility::Collapsed);

	if (ANPlayerController_Hideout* HideoutPC = Cast<ANPlayerController_Hideout>(GetOwningPlayer()))
	{
		HideoutPC->SetCursorUIReason(ANPlayerController::ECursorUIReason::RaidStartLobby, false);
	}
}

void UNUI_RaidStartLobbyWidget::OnClicked_StartRaid()
{
	ANPlayerController_Hideout* HideoutPC = Cast<ANPlayerController_Hideout>(GetOwningPlayer());
	ANPlayerState* PlayerState = HideoutPC ? HideoutPC->GetPlayerState<ANPlayerState>() : nullptr;
	if (!HideoutPC || !PlayerState)
	{
		return;
	}

	if (!HideoutPC->HasAuthority())
	{
		if (Text_Status)
		{
			Text_Status->SetText(FText::FromString(TEXT("Host can start the raid.")));
		}
		return;
	}

	UNGameInstance_Neon* GI = Cast<UNGameInstance_Neon>(GetGameInstance());
	if (!GI)
	{
		return;
	}

	if (Text_Status)
	{
		Text_Status->SetText(FText::FromString(TEXT("Starting raid...")));
	}

	GI->ServerTravelToRaid(CachedSnapshot.RaidMapIndex);
}

void UNUI_RaidStartLobbyWidget::OnClicked_Close()
{
	SetVisibility(ESlateVisibility::Collapsed);

	if (ANPlayerController_Hideout* HideoutPC = Cast<ANPlayerController_Hideout>(GetOwningPlayer()))
	{
		HideoutPC->SetCursorUIReason(ANPlayerController::ECursorUIReason::RaidStartLobby, false);
	}

	if (Text_Status)
	{
		Text_Status->SetText(FText::FromString(TEXT("Raid lobby closed locally.")));
	}
}

void UNUI_RaidStartLobbyWidget::RefreshFromSnapshot()
{
	const FText RaidNameText = CachedSnapshot.RaidDisplayName.IsEmpty()
		? FText::FromName(CachedSnapshot.RaidId)
		: CachedSnapshot.RaidDisplayName;

	if (Text_RaidName)
	{
		Text_RaidName->SetText(RaidNameText);
	}

	if (Text_MapName)
	{
		Text_MapName->SetText(RaidNameText);
	}

	if (Text_RaidZoneName)
	{
		Text_RaidZoneName->SetText(CachedSnapshot.RaidZoneName);
	}

	if (Text_PlayerCount)
	{
		Text_PlayerCount->SetText(FText::FromString(FString::Printf(
			TEXT("Players in zone: %d / %d"),
			CachedSnapshot.Players.Num(),
			CachedSnapshot.MaxPlayers)));
	}

	if (Text_PlayerList)
	{
		FString PlayerListString;
		for (const FHideoutRaidLobbyPlayerEntry& Entry : CachedSnapshot.Players)
		{
			if (!PlayerListString.IsEmpty())
			{
				PlayerListString.Append(TEXT("\n"));
			}

			PlayerListString.Append(FString::Printf(
				TEXT("%s%s [%s]\nID: %s"),
				*Entry.DisplayName,
				Entry.bIsHost ? TEXT(" (Host)") : TEXT(""),
				Entry.bReady ? TEXT("Ready") : TEXT("Not Ready"),
				*Entry.PlayerId));
		}

		if (PlayerListString.IsEmpty())
		{
			PlayerListString = TEXT("No players in raid zone.");
		}

		Text_PlayerList->SetText(FText::FromString(PlayerListString));
	}

	if (Image_RaidPreview)
	{
		if (!CachedSnapshot.RaidPreviewImage.IsNull())
		{
			if (UTexture2D* PreviewTexture = CachedSnapshot.RaidPreviewImage.LoadSynchronous())
			{
				Image_RaidPreview->SetBrushFromTexture(PreviewTexture, true);
			}
		}
	}

	if (Text_Status)
	{
		Text_Status->SetText(FText::FromString(FString::Printf(
			TEXT("Players in zone: %d / %d"),
			CachedSnapshot.Players.Num(),
			CachedSnapshot.MaxPlayers)));
	}

	RefreshPlayerSlots();
	UpdateStartButtonState();
}

void UNUI_RaidStartLobbyWidget::RefreshPlayerSlots()
{
	UTextBlock* PlayerNameTexts[] =
	{
		Text_PlayerName_0,
		Text_PlayerName_1
	};

	UImage* IconImages[] =
	{
		Image_Icon_0,
		Image_Icon_1
	};

	UImage* HostImages[] =
	{
		Image_Host_0,
		Image_Host_1
	};

	UImage* ReadyImages[] =
	{
		Image_Ready_0,
		Image_Ready_1
	};

	constexpr int32 SlotCount = UE_ARRAY_COUNT(PlayerNameTexts);
	for (int32 SlotIndex = 0; SlotIndex < SlotCount; ++SlotIndex)
	{
		const bool bHasPlayer = CachedSnapshot.Players.IsValidIndex(SlotIndex);
		const FHideoutRaidLobbyPlayerEntry* Entry = bHasPlayer ? &CachedSnapshot.Players[SlotIndex] : nullptr;

		if (PlayerNameTexts[SlotIndex])
		{
			PlayerNameTexts[SlotIndex]->SetVisibility(ESlateVisibility::HitTestInvisible);
			PlayerNameTexts[SlotIndex]->SetText(bHasPlayer ? FText::FromString(Entry->DisplayName) : FText::FromString(TEXT("Waiting...")));
		}

		ApplySlotIcon(IconImages[SlotIndex], bHasPlayer);

		if (HostImages[SlotIndex])
		{
			if (bHasPlayer)
			{
				HostImages[SlotIndex]->SetVisibility(ESlateVisibility::HitTestInvisible);
				HostImages[SlotIndex]->SetRenderOpacity(Entry->bIsHost ? 1.0f : 0.0f);
			}
			else
			{
				HostImages[SlotIndex]->SetVisibility(ESlateVisibility::Collapsed);
				HostImages[SlotIndex]->SetRenderOpacity(1.0f);
			}
		}

		if (ReadyImages[SlotIndex])
		{
			ReadyImages[SlotIndex]->SetVisibility((bHasPlayer && Entry->bReady) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

void UNUI_RaidStartLobbyWidget::ApplySlotIcon(UImage* IconImage, bool bHasPlayer) const
{
	if (!IconImage)
	{
		return;
	}

	UTexture2D* IconTexture = bHasPlayer ? OccupiedSlotIconTexture.Get() : EmptySlotIconTexture.Get();
	if (IconTexture)
	{
		IconImage->SetBrushFromTexture(IconTexture, true);
	}

	IconImage->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNUI_RaidStartLobbyWidget::UpdateStartButtonState()
{
	if (!Button_StartRaid)
	{
		return;
	}

	ANPlayerController_Hideout* HideoutPC = Cast<ANPlayerController_Hideout>(GetOwningPlayer());
	Button_StartRaid->SetIsEnabled(HideoutPC && HideoutPC->HasAuthority() && CachedSnapshot.Players.Num() > 0);
}

void UNUI_RaidStartLobbyWidget::RestoreHideoutCursorState()
{
	ANPlayerController_Hideout* HideoutPC = Cast<ANPlayerController_Hideout>(GetOwningPlayer());
	if (!HideoutPC)
	{
		return;
	}

	HideoutPC->SetCursorUIReason(ANPlayerController::ECursorUIReason::RaidStartLobby, false);
}
