#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ItemStructures.h"
#include "System/ItemManagementSubsystem.h"
#include "InventoryRuleSubsystem.generated.h"

class UNInventoryComponent;

/**
 * 인벤토리 이동/장착/해제 규칙 전용 서브시스템
 */
UCLASS()
class PROJECT_N_API UInventoryRuleSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable)
	EItemMoveResult MoveItem(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest, int32 p_Quantity = -1);

	UFUNCTION(BlueprintCallable)
	EItemMoveResult EquipItem(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest, int32 p_Quantity = -1);

	UFUNCTION(BlueprintCallable)
	EItemMoveResult UnEquipItem(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest, int32 p_Quantity = -1);

	UFUNCTION(BlueprintCallable)
	void PrintLogMoveResult(EItemMoveResult p_result);

private:
	EItemMoveResult ValidateCommonRequest(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest) const;
	EItemMoveResult ValidateSourceSlotNotEmpty(const FItemMoveRequest& p_Src) const;
	EItemMoveResult ValidateEquipRequest(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest) const;

	EItemMoveResult ApplyMoveToEmptySlot(FItemSlot& SrcSlot, FItemSlot& DestSlot, int32 p_Quantity);
	EItemMoveResult ApplyStackOrSwap(FItemSlot& SrcSlot, FItemSlot& DestSlot);
	EItemMoveResult ApplySwap(FItemSlot& SrcSlot, FItemSlot& DestSlot);

	bool IsValidInventoryIndex(const UNInventoryComponent* Inventory, int32 Index) const;
	int32 ResolveMoveQuantity(const FItemSlot& SrcSlot, int32 p_Quantity) const;
	bool CanEquipItemToSlot(const FItemSlot& SrcSlot, const FItemSlot& DestSlot) const;
};