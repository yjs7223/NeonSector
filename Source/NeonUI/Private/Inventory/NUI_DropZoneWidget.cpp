// Fill out your copyright notice in the Description page of Project Settings.


#include "Inventory/NUI_DropZoneWidget.h"
#include "Inventory/NItemDragOperation.h"
#include "NInventoryComponent.h"

void UNUI_DropZoneWidget::NativeConstruct()
{
	Super::NativeConstruct();

}

void UNUI_DropZoneWidget::NativeOnDragCancelled(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragCancelled(InDragDropEvent, InOperation);

}

bool UNUI_DropZoneWidget::NativeOnDragOver(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragOver(InGeometry, InDragDropEvent, InOperation);

	const bool bAcceptsDrag = Cast<UNItemDragOperation>(InOperation) != nullptr;
	if (bAcceptsDrag)
	{
	}

	return bAcceptsDrag;
}

bool UNUI_DropZoneWidget::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);

	UNItemDragOperation* DragOperation = Cast<UNItemDragOperation>(InOperation);
	if (!DragOperation)
	{
		return false;
	}

	const bool bDropped = OnDropZoneDrop.IsBound()
		? OnDropZoneDrop.Execute(DragOperation)
		: false;
	return bDropped;
}
