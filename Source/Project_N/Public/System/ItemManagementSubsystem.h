#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ItemStructures.h"
#include "ItemManagementSubsystem.generated.h"

class UNInventoryComponent;

USTRUCT(BlueprintType)
struct FItemMoveRequest
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ItemMove")
	AActor* InvenOwner = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ItemMove")
	UNInventoryComponent* InvenRef = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ItemMove")
	int32 Index = INDEX_NONE;

	bool IsValidRequest() const
	{
		return InvenRef != nullptr && Index != INDEX_NONE;
	}

	bool HasValidOwner() const
	{
		return InvenOwner != nullptr;
	}

	bool IsSameInventory(const FItemMoveRequest& Other) const
	{
		return InvenRef != nullptr && InvenRef == Other.InvenRef;
	}

	bool IsSameSlot(const FItemMoveRequest& Other) const
	{
		return IsSameInventory(Other) && Index == Other.Index;
	}

	static FItemMoveRequest Make(AActor* Owner, UNInventoryComponent* Inventory, int32 SlotIndex)
	{
		FItemMoveRequest Req;
		Req.InvenOwner = Owner;
		Req.InvenRef = Inventory;
		Req.Index = SlotIndex;
		return Req;
	}
};

UCLASS()
class PROJECT_N_API UItemManagementSubsystem : public UGameInstanceSubsystem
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
};