// Fill out your copyright notice in the Description page of Project Settings.


#include "Inventory/NUI_ItemTooltipWidget.h"
#include "NItemDefinition.h"
#include "System/ItemDefinitionSubsystem.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

namespace
{
	FText BuildTooltipCategoryText(const UNItemDefinition* Item)
	{
		if (!Item)
		{
			return FText::GetEmpty();
		}

		FString ItemTypeText;
		switch (Item->ItemType)
		{
		case ENItemType::Ammo:
			ItemTypeText = TEXT("AMMUNITION");
			break;
		case ENItemType::Equip:
			ItemTypeText = Item->EquipSlotType == ENEquipType::Weapon ? TEXT("WEAPON") : TEXT("EQUIPMENT");
			break;
		default:
			if (const UEnum* ItemTypeEnum = StaticEnum<ENItemType>())
			{
				ItemTypeText = ItemTypeEnum->GetDisplayNameTextByValue(static_cast<int64>(Item->ItemType)).ToString().ToUpper();
			}
			break;
		}

		return FText::FromString(ItemTypeText);
	}

	FText MakeStackText(const FItemSlot& InSlot)
	{
		if (InSlot.IsEmpty() || InSlot.GetQuantity() <= 0)
		{
			return FText::GetEmpty();
		}

		return FText::FromString(FString::Printf(TEXT("x%d"), InSlot.GetQuantity()));
	}

	void ApplyText(UTextBlock* TextBlock, const FText& InText)
	{
		if (!TextBlock)
		{
			return;
		}

		TextBlock->SetText(InText);
		TextBlock->SetRenderOpacity(InText.IsEmpty() ? 0.f : 1.f);
	}
}

void UNUI_ItemTooltipWidget::UpdateItemTooltipWidget(const FItemSlot& InSlot)
{
	if (InSlot.IsEmpty())
	{
		ClearTooltipData();
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		ClearTooltipData();
		return;
	}

	UGameInstance* GameInstance = World->GetGameInstance();
	if (!GameInstance)
	{
		ClearTooltipData();
		return;
	}

	UItemDefinitionSubsystem* ItemDefs = GameInstance->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefs)
	{
		ClearTooltipData();
		return;
	}

	const UNItemDefinition* Item = ItemDefs->FindItemDefinition(InSlot.GetDefId());
	if (!Item)
	{
		ClearTooltipData();
		return;
	}

	FItemTooltipViewData ViewData;
	ViewData.Icon = Item->Icon;
	ViewData.Name = Item->DisplayName;
	ViewData.Category = BuildTooltipCategoryText(Item);
	ViewData.Description = Item->Description;
	ViewData.Caliber = Item->TooltipCaliber;
	ViewData.Rarity = Item->ItemRarity;
	ViewData.Type = OnResolveTypeText.IsBound() ? OnResolveTypeText.Execute(InSlot) : FText::GetEmpty();
	ViewData.Damage = FText::GetEmpty();
	ViewData.Stack = OnResolveStackText.IsBound() ? OnResolveStackText.Execute(InSlot) : MakeStackText(InSlot);

	ApplyTooltipData(ViewData);
}

void UNUI_ItemTooltipWidget::ApplyTooltipData(const FItemTooltipViewData& InData)
{
	if (Item_Icon)
	{
		if (!InData.Icon.IsNull())
		{
			Item_Icon->SetBrushFromSoftTexture(InData.Icon);
			Item_Icon->SetRenderOpacity(1.f);
		}
		else
		{
			Item_Icon->SetRenderOpacity(0.f);
		}
	}

	if (RarityImage)
	{
		if (UTexture2D* RarityTexture = ResolveRarityImageTexture(InData.Rarity))
		{
			RarityImage->SetBrushFromTexture(RarityTexture, true);
			RarityImage->SetRenderOpacity(1.f);
		}
		else
		{
			RarityImage->SetRenderOpacity(0.f);
		}
	}

	if (TooltipBackImage)
	{
		if (UTexture2D* BackTexture = ResolveTooltipBackTexture(InData.Rarity))
		{
			TooltipBackImage->SetBrushFromTexture(BackTexture, true);
			TooltipBackImage->SetRenderOpacity(1.f);
		}
		else
		{
			TooltipBackImage->SetRenderOpacity(0.f);
		}
	}

	if (TooltipBorder)
	{
		if (UTexture2D* BorderTexture = ResolveTooltipBorderTexture(InData.Rarity))
		{
			TooltipBorder->SetBrushFromTexture(BorderTexture, true);
			TooltipBorder->SetRenderOpacity(1.f);
		}
		else
		{
			TooltipBorder->SetRenderOpacity(0.f);
		}
	}

	ApplyText(ItemName_Text, InData.Name);
	ApplyText(ItemCategory_Text, InData.Category);
	ApplyText(ItemDesc_Text, InData.Description);
	ApplyText(TypeValue_Text, InData.Type);
	ApplyText(DamageValue_Text, InData.Damage);
	ApplyText(CaliberValue_Text, InData.Caliber);
	ApplyText(StackValue_Text, InData.Stack);
}

void UNUI_ItemTooltipWidget::ClearTooltipData()
{
	if (Item_Icon)
	{
		Item_Icon->SetRenderOpacity(0.f);
	}

	if (RarityImage)
	{
		RarityImage->SetRenderOpacity(0.f);
	}

	if (TooltipBackImage)
	{
		TooltipBackImage->SetRenderOpacity(0.f);
	}

	if (TooltipBorder)
	{
		TooltipBorder->SetRenderOpacity(0.f);
	}

	const FItemTooltipViewData EmptyData;
	ApplyTooltipData(EmptyData);
}

UTexture2D* UNUI_ItemTooltipWidget::ResolveRarityImageTexture(ENItemRarity InRarity) const
{
	switch (InRarity)
	{
	case ENItemRarity::Common:
		return CommonRarityImage ? CommonRarityImage : DefaultRarityImage;
	case ENItemRarity::Rare:
		return RareRarityImage ? RareRarityImage : DefaultRarityImage;
	case ENItemRarity::Unique:
		return UniqueRarityImage ? UniqueRarityImage : DefaultRarityImage;
	case ENItemRarity::Epic:
		return EpicRarityImage ? EpicRarityImage : DefaultRarityImage;
	default:
		return DefaultRarityImage;
	}
}

UTexture2D* UNUI_ItemTooltipWidget::ResolveTooltipBackTexture(ENItemRarity InRarity) const
{
	switch (InRarity)
	{
	case ENItemRarity::Common:
		return CommonTooltipBackTexture ? CommonTooltipBackTexture : DefaultTooltipBackTexture;
	case ENItemRarity::Rare:
		return RareTooltipBackTexture ? RareTooltipBackTexture : DefaultTooltipBackTexture;
	case ENItemRarity::Unique:
		return UniqueTooltipBackTexture ? UniqueTooltipBackTexture : DefaultTooltipBackTexture;
	case ENItemRarity::Epic:
		return EpicTooltipBackTexture ? EpicTooltipBackTexture : DefaultTooltipBackTexture;
	default:
		return DefaultTooltipBackTexture;
	}
}

UTexture2D* UNUI_ItemTooltipWidget::ResolveTooltipBorderTexture(ENItemRarity InRarity) const
{
	switch (InRarity)
	{
	case ENItemRarity::Common:
		return CommonTooltipBorderTexture ? CommonTooltipBorderTexture : DefaultTooltipBorderTexture;
	case ENItemRarity::Rare:
		return RareTooltipBorderTexture ? RareTooltipBorderTexture : DefaultTooltipBorderTexture;
	case ENItemRarity::Unique:
		return UniqueTooltipBorderTexture ? UniqueTooltipBorderTexture : DefaultTooltipBorderTexture;
	case ENItemRarity::Epic:
		return EpicTooltipBorderTexture ? EpicTooltipBorderTexture : DefaultTooltipBorderTexture;
	default:
		return DefaultTooltipBorderTexture;
	}
}
