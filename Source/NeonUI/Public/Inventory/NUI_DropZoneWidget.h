// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_DropZoneWidget.generated.h"

class UNItemDragOperation;

DECLARE_DELEGATE_RetVal_OneParam(bool, FOnInventoryDropZoneDrop, UNItemDragOperation*)

/**
 * 
 */
UCLASS()
class NEONUI_API UNUI_DropZoneWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual bool NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

public:
	FOnInventoryDropZoneDrop OnDropZoneDrop;
};
