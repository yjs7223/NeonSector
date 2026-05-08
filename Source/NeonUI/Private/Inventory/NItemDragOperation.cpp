// Fill out your copyright notice in the Description page of Project Settings.


#include "Inventory/NItemDragOperation.h"
#include "NInventoryComponent.h"

void UNItemDragOperation::DragCancelled_Implementation(const FPointerEvent& PointerEvent)
{
	Super::DragCancelled_Implementation(PointerEvent);

}

void UNItemDragOperation::Drop_Implementation(const FPointerEvent& PointerEvent)
{
	Super::Drop_Implementation(PointerEvent);

}

