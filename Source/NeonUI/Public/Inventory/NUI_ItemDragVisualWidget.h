// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ItemStructures.h"
#include "NUI_ItemDragVisualWidget.generated.h"


class UTextBlock;
class UImage;
class UOverlay;
class UTexture2D;
/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_ItemDragVisualWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	UTexture2D* ResolveRarityFrameTexture(ENItemRarity Rarity) const;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame")
	TObjectPtr<UTexture2D> CommonRarityFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame")
	TObjectPtr<UTexture2D> RareRarityFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame")
	TObjectPtr<UTexture2D> UniqueRarityFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame")
	TObjectPtr<UTexture2D> EpicRarityFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame")
	TObjectPtr<UTexture2D> DefaultRarityFrameTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlotStyle|RarityFrame", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RarityFrameOpacity = 1.0f;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Item_Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Item_RarityColor;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Quantity_Text;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UOverlay> DragOverlay;
	
public:
	void SetItemIcon(TSoftObjectPtr<UTexture2D> p_Texture);

	void SetItemQuantity(int32 p_Quantity);

	void SetItemRarityColor(ENItemRarity p_Rarity);

	void SetDragOverlayOpacity(float p_Opacity);
};
