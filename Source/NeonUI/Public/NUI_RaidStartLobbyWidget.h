#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NHideoutRaidTypes.h"
#include "NUI_RaidStartLobbyWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UTexture2D;
class UWidget;
class ANHideoutRaidStartZone;

UCLASS()
class NEONUI_API UNUI_RaidStartLobbyWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	void HandleOpenRaidStartLobby(ANHideoutRaidStartZone* RaidStartZone);
	void HandleUpdateRaidStartLobby(const FHideoutRaidLobbySnapshot& Snapshot);
	void HandleCloseRaidStartLobby(ANHideoutRaidStartZone* RaidStartZone);

	UFUNCTION()
	void OnClicked_StartRaid();

	UFUNCTION()
	void OnClicked_Close();

	void RefreshFromSnapshot();
	void RefreshPlayerSlots();
	void ApplySlotIcon(UImage* IconImage, bool bHasPlayer) const;
	void UpdateStartButtonState();
	void RestoreHideoutCursorState();

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby|Icon")
	TObjectPtr<UTexture2D> OccupiedSlotIconTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby|Icon")
	TObjectPtr<UTexture2D> EmptySlotIconTexture;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_RaidName;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_MapName;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_RaidZoneName;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_PlayerCount;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_PlayerList;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Status;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_RaidPreview;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_PlayerName_0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_PlayerName_1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Icon_0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Icon_1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Host_0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Host_1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Ready_0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Image_Ready_1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_StartRaid;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Close;

	UPROPERTY()
	TObjectPtr<ANHideoutRaidStartZone> CurrentRaidStartZone;

	FHideoutRaidLobbySnapshot CachedSnapshot;
};
