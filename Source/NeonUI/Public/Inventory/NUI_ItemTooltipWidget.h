// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ItemStructures.h"
#include "NUI_ItemTooltipWidget.generated.h"

class UTextBlock;
class UImage;

DECLARE_DELEGATE_RetVal_OneParam(FText, FOnResolveTooltipTypeText, const FItemSlot&);
DECLARE_DELEGATE_RetVal_OneParam(FText, FOnResolveTooltipDamageText, const FItemSlot&);
DECLARE_DELEGATE_RetVal_OneParam(FText, FOnResolveTooltipStackText, const FItemSlot&);

USTRUCT(BlueprintType)
struct FItemTooltipViewData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	FText Category;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	FText Type;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	FText Damage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	FText Caliber;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	FText Stack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	ENItemRarity Rarity = ENItemRarity::Common;
};

/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_ItemTooltipWidget : public UUserWidget
{
	GENERATED_BODY()
	
public:
	void UpdateItemTooltipWidget(const FItemSlot& InSlot);
	void ApplyTooltipData(const FItemTooltipViewData& InData);
	void ClearTooltipData();
	UTexture2D* ResolveRarityImageTexture(ENItemRarity InRarity) const;
	UTexture2D* ResolveTooltipBackTexture(ENItemRarity InRarity) const;
	UTexture2D* ResolveTooltipBorderTexture(ENItemRarity InRarity) const;

	FOnResolveTooltipTypeText OnResolveTypeText;
	FOnResolveTooltipDamageText OnResolveDamageText;
	FOnResolveTooltipStackText OnResolveStackText;

public:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Item_Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> RarityImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> TooltipBackImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> TooltipBorder;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemDesc_Text;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemName_Text;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemCategory_Text;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TypeValue_Text;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DamageValue_Text;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CaliberValue_Text;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StackValue_Text;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Rarity")
	TObjectPtr<UTexture2D> CommonRarityImage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Rarity")
	TObjectPtr<UTexture2D> RareRarityImage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Rarity")
	TObjectPtr<UTexture2D> UniqueRarityImage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Rarity")
	TObjectPtr<UTexture2D> EpicRarityImage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Rarity")
	TObjectPtr<UTexture2D> DefaultRarityImage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Background")
	TObjectPtr<UTexture2D> CommonTooltipBackTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Background")
	TObjectPtr<UTexture2D> RareTooltipBackTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Background")
	TObjectPtr<UTexture2D> UniqueTooltipBackTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Background")
	TObjectPtr<UTexture2D> EpicTooltipBackTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Background")
	TObjectPtr<UTexture2D> DefaultTooltipBackTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Border")
	TObjectPtr<UTexture2D> CommonTooltipBorderTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Border")
	TObjectPtr<UTexture2D> RareTooltipBorderTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Border")
	TObjectPtr<UTexture2D> UniqueTooltipBorderTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Border")
	TObjectPtr<UTexture2D> EpicTooltipBorderTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip|Border")
	TObjectPtr<UTexture2D> DefaultTooltipBorderTexture = nullptr;
};
