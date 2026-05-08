// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "ItemStructures.h"
#include "NItemDefinition.h"
#include "NItemDragOperation.generated.h"

class UNInventoryComponent;
class UNUI_ItemSlotWidget;
/**
 * 
 */
UCLASS()
class NEONUI_API UNItemDragOperation : public UDragDropOperation
{
	GENERATED_BODY()

public:
	virtual void DragCancelled_Implementation(const FPointerEvent& PointerEvent) override;
	virtual void Drop_Implementation(const FPointerEvent& PointerEvent) override;

public:
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UNInventoryComponent> SourceStorage = nullptr;

	UPROPERTY(BlueprintReadWrite)
	int32 SourceSlotIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UNUI_ItemSlotWidget> SourceSlotWidget = nullptr;

	UPROPERTY(BlueprintReadWrite)
	int32 Quantity = 0;

	UPROPERTY(BlueprintReadWrite)
	bool bFromQuickSlot = false;

	UPROPERTY(BlueprintReadWrite)
	int32 SourceQuickSlotIndex = INDEX_NONE;
};
