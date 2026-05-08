// Fill out your copyright notice in the Description page of Project Settings.


#include "Inventory/NUI_ItemDragVisualWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Overlay.h"

UTexture2D* UNUI_ItemDragVisualWidget::ResolveRarityFrameTexture(ENItemRarity Rarity) const
{
	switch (Rarity)
	{
	case ENItemRarity::Common:
		return CommonRarityFrameTexture;
	case ENItemRarity::Rare:
		return RareRarityFrameTexture;
	case ENItemRarity::Unique:
		return UniqueRarityFrameTexture;
	case ENItemRarity::Epic:
		return EpicRarityFrameTexture;
	default:
		return DefaultRarityFrameTexture;
	}
}

void UNUI_ItemDragVisualWidget::SetItemIcon(TSoftObjectPtr<UTexture2D> p_Texture)
{
	if (Item_Icon && !p_Texture.IsNull())
	{
		Item_Icon->SetRenderOpacity(1.f);
		Item_Icon->SetBrushFromSoftTexture(p_Texture);
	}
	else
	{
		Item_Icon->SetRenderOpacity(0.f);
	}
}

void UNUI_ItemDragVisualWidget::SetItemQuantity(int32 p_Quantity)
{
	if (Quantity_Text)
	{
		if (p_Quantity <= 1)
		{
			Quantity_Text->SetRenderOpacity(0.f);
			return;
		}
		else
		{
			Quantity_Text->SetRenderOpacity(1.f);
		}

		FText qtext = FText::FromString(FString::FromInt(p_Quantity));
		Quantity_Text->SetText(qtext);
	}
}

void UNUI_ItemDragVisualWidget::SetItemRarityColor(ENItemRarity p_Rarity)
{
	if (!Item_RarityColor)
	{
		return;
	}

	if (UTexture2D* RarityFrameTexture = ResolveRarityFrameTexture(p_Rarity))
	{
		Item_RarityColor->SetBrushFromTexture(RarityFrameTexture, true);
		Item_RarityColor->SetColorAndOpacity(FLinearColor::White);
	}
	else if (UTexture2D* DefaultFrameTexture = DefaultRarityFrameTexture)
	{
		Item_RarityColor->SetBrushFromTexture(DefaultFrameTexture, true);
		Item_RarityColor->SetColorAndOpacity(FLinearColor::White);
	}
	else
	{
		FSlateBrush brush;

		switch (p_Rarity)
		{
		case ENItemRarity::Common:
			brush.TintColor = FColor::Green;
			break;
		case ENItemRarity::Rare:
			brush.TintColor = FColor::Blue;
			break;
		case ENItemRarity::Unique:
			brush.TintColor = FColor::Yellow;
			break;
		case ENItemRarity::Epic:
			brush.TintColor = FColor::Red;
			break;
		default:
			brush.TintColor = FColor::White;
			break;
		}

		Item_RarityColor->SetBrush(brush);
	}

	Item_RarityColor->SetRenderOpacity(RarityFrameOpacity);
}

void UNUI_ItemDragVisualWidget::SetDragOverlayOpacity(float p_Opacity)
{
	if (DragOverlay)
	{
		DragOverlay->SetRenderOpacity(p_Opacity);
	}
}
