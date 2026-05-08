#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NItemDefinition.h"
#include "ItemStructures.h"
#include "NInventoryComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnUpdateInvenUI)

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT_N_API UNInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNInventoryComponent();

	FOnUpdateInvenUI OnUpdateInvenUI;

protected:
	virtual void BeginPlay() override;

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void InitializeSlot();
	void InitializeSlot(int32 p_SlotCount);
	void InitializeSlot(ENSlotType p_InvenType);
	void InitializeSlot(int32 p_SlotCount, ENSlotType p_InvenType);

	UFUNCTION(BlueprintCallable)
	void Debug_InventoryFunc();

	UFUNCTION(BlueprintCallable)
	void Debug_AddItemFunc(FName p_DefId);

	UFUNCTION(BlueprintCallable)
	FName GetItemDefId(int32 p_SlotIndex);

	UFUNCTION(BlueprintCallable)
	int32 GetItemQuantity(int32 p_SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 GetTotalItemQuantityById(FName p_DefId) const;

	// =========================
	// Core Container API
	// =========================

	UFUNCTION(BlueprintCallable, Category = "Inventory|Slot")
	bool IsValidSlotIndex(int32 Index) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Slot")
	bool TryGetSlot(int32 Index, FItemSlot& OutSlot) const;

	// C++ 내부 전용 포인터 접근
	const FItemSlot* GetSlot(int32 Index) const;
	FItemSlot* GetSlotMutable(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Slot")
	bool IsSlotEmpty(int32 Index) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Slot")
	bool SetSlotItem(int32 Index, const FItemInstance& Item);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Slot")
	bool ClearSlot(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Slot")
	bool SwapSlots(int32 A, int32 B);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Slot")
	bool IncreaseSlotQuantity(int32 Index, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Slot")
	bool DecreaseSlotQuantity(int32 Index, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Query")
	int32 FindFirstEmptySlot() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Query")
	int32 FindFirstSlotByDefId(FName DefId) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Query")
	bool IsEquipmentInventory() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Query")
	ENSlotType GetInventoryType() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Query")
	ENEquipType GetSlotEquipType(int32 Index) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Slot")
	int32 ResizeInventoryPreserveItems(int32 RequestedSlotCount);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Sort")
	bool SortInventoryContents(int32 RequestedSlotCount = -1);

	bool CanSortSlotsFitWithinSlotCount(const TArray<FItemSlot>& SourceSlots, int32 TargetSlotCount, TArray<FItemSlot>* OutSortedSlots = nullptr) const;

	// =========================
	// Legacy / Compatibility API
	// =========================
	// 주의: 아래 함수들은 향후 RuleSubsystem / DefinitionSubsystem 호출부로 교체 예정

	UFUNCTION(BlueprintCallable, Category = "Inventory|Legacy")
	void AddItemById(FName p_DefId, int32 p_Amount = 1);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Legacy")
	void AddItemByIdToSlot(FName p_DefId, int32 p_SlotIndex, int32 p_Amount = 1);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Legacy")
	void RemoveItemById(FName p_DefId, int32 p_Amount = 1);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Legacy")
	void RemoveItemBySlot(int32 p_SlotIndex, int32 p_Amount = 1);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Legacy")
	bool HasItemAtLeast(FName p_DefId, int32 p_Amount = 1);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Legacy")
	int32 GetMaxStack(FName p_DefId) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Legacy")
	const UTexture2D* GetIconTexture(FName p_DefId) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Legacy")
	bool CheckCanAddItem(FName p_DefId, int32 p_Quant = 1);

public:
	UPROPERTY(ReplicatedUsing = OnRep_Slots, BlueprintReadOnly, Category = "Data")
	TArray<FItemSlot> Slots;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config", meta = (ClampMin = "1"))
	int32 SlotCount = 10;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	bool bEquipmentRules = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Config")
	ENSlotType InvenType = ENSlotType::None;

	UFUNCTION()
	void OnRep_Slots();

	bool HasServerAuthority() const;
	const UNItemDefinition* ResolveDef(FName DefId) const;

//private:
	// Legacy 내부 helper
	int32 GetFirstEmptySlot();
	int32 GetFirstItemSlot(FName p_DefId) const;
	bool CheckSlotQuantityIsMax(int32 p_SlotIndex) const;
	int32 GetRemainQuantity(int32 p_SlotIndex) const;
};
