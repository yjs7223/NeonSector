#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "NeonCoreTypes.h"
#include "NItemDefinition.h"
#include "ItemStructures.h"
#include "NQuestDefinition.h"
#include "System/ItemManagementSubsystem.h"
#include "NPlayerState.generated.h"

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnReadyChanged, ANPlayerState*, bool)
DECLARE_DELEGATE_OneParam(FOnUpdatePlayerName, FString)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnEquipmentSummaryChanged, const FEquipmentSummary&)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnQuickSlotChanged, const TArray<int32>&)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnInventoryActionMessage, const FString&)

class UNInventoryComponent;
class UNSaveGame_Profile;
class ANWorldItem;

UCLASS()
class PROJECT_N_API ANPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ANPlayerState();

	FOnUpdatePlayerName OnUpdatePlayerName;
	FOnEquipmentSummaryChanged OnEquipmentSummaryChanged;
	FOnQuickSlotChanged OnQuickSlotChanged;
	FOnInventoryActionMessage OnInventoryActionMessage;

protected:
	virtual void CopyProperties(class APlayerState* PlayerState) override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 드랍 시 사용할 월드 아이템 BP 클래스
	UPROPERTY(EditDefaultsOnly, Category = "Drop")
	TSubclassOf<ANWorldItem> DroppedWorldItemClass;

public:
	UFUNCTION(BlueprintCallable)
	bool GetIsReady();

	UFUNCTION(BlueprintCallable)
	void SetIsReady(bool p_bIsReady);

	// 2단계: 로컬 초기화 단일 진입점
	UFUNCTION(BlueprintCallable)
	void Request_InitializePlayerData();

	// 2단계: 서버 단일 초기화 루트
	UFUNCTION(Server, Reliable)
	void Server_InitializePlayerData(FPlayerProfileData p_Profile);

	// 로드 완료 후 UI 바인딩만 담당
	UFUNCTION(BlueprintCallable)
	void TryBindInvenWidget();

	UFUNCTION(BlueprintCallable)
	void Request_AddItemByIdToInven(FName p_DefId, int32 p_Amount);

	UFUNCTION(Server, Reliable)
	void Server_AddItemByIdToInven(FName p_DefId, int32 p_Amount);

	UFUNCTION(BlueprintCallable)
	void Request_RemoveItemByIdToInven(FName p_DefId, int32 p_Amount);

	UFUNCTION(Server, Reliable)
	void Server_RemoveItemByIdToInven(FName p_DefId, int32 p_Amount);

	UFUNCTION(BlueprintCallable)
	void Request_RemoveItemBySlotToInven(int32 p_Index, int32 p_Amount);

	UFUNCTION(Server, Reliable)
	void Server_RemoveItemBySlotToInven(int32 p_Index, int32 p_Amount);

	UFUNCTION(Client, Reliable)
	void Client_SyncItemToInven(const TArray<FItemSlot>& Slots, int32 p_SlotCount);

	UFUNCTION(Client, Reliable)
	void Client_SyncItemToEquip(const TArray<FItemSlot>& Slots, int32 p_SlotCount);

	UFUNCTION(Client, Reliable)
	void Client_SyncItemToStash(const TArray<FItemSlot>& Slots, int32 p_SlotCount);

	UFUNCTION(Client, Reliable)
	void Client_SyncItemToItemBox(const TArray<FItemSlot>& Slots, int32 p_SlotCount);

	UFUNCTION(BlueprintCallable)
	void Request_CheckHasItemAtleast(FName p_DefId, int32 p_Amount);

	UFUNCTION(Server, Reliable)
	void Server_CheckHasItemAtleast(FName p_DefId, int32 p_Amount);

	UFUNCTION(Client, Reliable)
	void Client_CheckHasItemAtleast(bool p_bEnough);

	UFUNCTION(BlueprintCallable)
	void Request_SavePlayerData();

	UFUNCTION(BlueprintCallable)
	void Request_SavePlayerDataForTravel();

	UFUNCTION(BlueprintCallable)
	bool Debug_DeleteOwnPlayerSaveData();

	UFUNCTION(Server, Reliable)
	void Server_SavePlayerData(const FString& p_PlayerId);

	UFUNCTION(Client, Reliable)
	void Client_SavePlayerData();

	// 2단계 이후 로컬/호출부에서 직접 안 쓰는 로드 요청
	// 서버 초기화 루트 내부에서만 사용
	UFUNCTION(BlueprintCallable)
	void Request_LoadPlayerData();

	UFUNCTION(BlueprintCallable)
	void Request_LoadPlayerDataForTravel();

	UFUNCTION(Server, Reliable)
	void Server_LoadPlayerData(const FString& p_PlayerId);

	// 사실상 "초기화 완료 후 UI 허용" 신호
	UFUNCTION(Client, Reliable)
	void Client_LoadPlayerData(const FString& p_PlayerId);

	UFUNCTION()
	void Finish_LoadPlayerData(const FString p_PlayerId);

	// legacy 호환용
	UFUNCTION(BlueprintCallable)
	void Request_AddtoPlayerProfileList();

	UFUNCTION(Server, Reliable)
	void Server_AddtoPlayerProfileList(FPlayerProfileData p_Profile);

	UFUNCTION(Client, Reliable)
	void Client_AddtoPlayerProfileList(FPlayerProfileData p_Profile);

	UFUNCTION(BlueprintCallable)
	void Request_MoveItem(FItemMoveRequest p_Src, FItemMoveRequest p_Dest, int32 p_Quantity = -1);

	UFUNCTION(BlueprintCallable)
	void Request_DepositAllToStash();

	UFUNCTION(BlueprintCallable)
	void Request_StoreInventoryItemToStash(int32 SourceSlotIndex);

	UFUNCTION(Server, Reliable)
	void Server_DepositAllToStash();

	UFUNCTION(Server, Reliable)
	void Server_StoreInventoryItemToStash(int32 SourceSlotIndex);

	UFUNCTION(BlueprintCallable)
	void Request_SortHideoutStash();

	UFUNCTION(Server, Reliable)
	void Server_SortHideoutStash();

	UFUNCTION(Server, Reliable)
	void Server_MoveItem(FItemMoveRequest p_Src, FItemMoveRequest p_Dest, int32 p_Quantity = -1);

	UFUNCTION(BlueprintCallable)
	void Request_SortInventory();

	UFUNCTION(Server, Reliable)
	void Server_SortInventory();

	UFUNCTION(BlueprintCallable)
	void Request_EquipItem(FItemMoveRequest p_Src, FItemMoveRequest p_Dest, int32 p_Quantity = -1);

	UFUNCTION(Server, Reliable)
	void Server_EquipItem(FItemMoveRequest p_Src, FItemMoveRequest p_Dest, int32 p_Quantity = -1);

	UFUNCTION(BlueprintCallable)
	void Request_UnEquipItem(FItemMoveRequest p_Src, FItemMoveRequest p_Dest, int32 p_Quantity = -1);

	UFUNCTION(Server, Reliable)
	void Server_UnEquipItem(FItemMoveRequest p_Src, FItemMoveRequest p_Dest, int32 p_Quantity = -1);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Request")
	void Request_DropItem(FItemMoveRequest p_Src, int32 p_Quantity = -1);

	UFUNCTION(Server, Reliable)
	void Server_DropItem(FItemMoveRequest p_Src, int32 p_Quantity = -1);

	bool CheckCanAddItemToInven(FName p_DefId, int32 p_Quant = 1);
	bool TryAddItemInstanceToInventory(const FItemInstance& ItemInstance);

	UFUNCTION(BlueprintCallable)
	void Request_OpenItemBox(UNInventoryComponent* p_ItemBoxinven);

	UFUNCTION(Server, Reliable)
	void Server_OpenItemBox(UNInventoryComponent* p_ItemBoxinven);

	UFUNCTION(Client, Reliable)
	void Client_OpenItemBox(UNInventoryComponent* p_ItemBoxinven);

	UFUNCTION(Client, Reliable)
	void Client_UpdateItemBox(const TArray<FItemSlot>& Slots);

	UFUNCTION(Client, Reliable)
	void Client_ShowInventoryActionMessage(const FString& InMessage);

	UFUNCTION(Client, Reliable)
	void Client_StartItemBoxSlotGenerate(float GenRate, int32 SlotIndex);

	UFUNCTION(BlueprintCallable)
	void GetLocalPlayerDataFromCoopGSS();

	UFUNCTION(BlueprintCallable, Category = "Inventory|Request")
	FItemMoveRequest MakeMoveRequest(UNInventoryComponent* InventoryRef, int32 SlotIndex) const;

	void ClearRaidCarriedInventoryAndEquipment();
	bool DropRaidCarriedInventoryAndEquipmentOnDeath(const FVector& CenterLocation, const FRotator& FacingRotation);

protected:
	UFUNCTION()
	void OnRep_PlayerKey();

	UFUNCTION()
	void OnRep_PlayerData();

	UFUNCTION()
	void OnRep_QuickSlotInventoryIndices();

	UFUNCTION()
	void OnRep_QuickSlotItemIds();

	void OnUpdateInvenByCache(const FString p_PlayerId);
	void HandleSaveFinished(const FString& InPlayerId, bool bSuccess);
	void HandleLoadFinished(const FString& InPlayerId, bool bSuccess);
	void NotifyTravelSaveFinished(bool bSuccess);
	void NotifyTravelLoadFinished(bool bSuccess);

	UNSaveGame_Profile* BuildProfileSaveData() const;
	void ApplyProfileSaveData(const UNSaveGame_Profile* SaveData);
	FEquipmentSummary BuildEquipmentSummary() const;
	void HandleEquipmentStateChanged();
	void AccumulateEquipmentEffect(FEquipmentSummary& Summary, const FEquipmentEffectEntry& Effect) const;
	int32 GetInventorySlotBonusForItemDef(FName ItemDefId) const;
	int32 GetProjectedInventorySlotCountAfterEquipmentMove(const FItemMoveRequest& Src, const FItemMoveRequest& Dest, bool& bOutCanProject) const;
	bool WillEquipmentMoveExceedInventoryCapacity(const FItemMoveRequest& Src, const FItemMoveRequest& Dest, TArray<FItemSlot>* OutSortedSlots = nullptr) const;
	bool WouldEquipmentMoveDuplicateWeaponType(const FItemMoveRequest& Src, const FItemMoveRequest& Dest) const;
	int32 GetDesiredInventorySlotCountFromEquipment() const;
	void ApplyBackpackInventoryCapacity();

	void SyncOwnedInventories();
	void SyncInventoryToClient(UNInventoryComponent* TargetInventory);
	void SyncItemBoxToClient();
	void BroadcastQuickSlotChanged();
	void EnsureQuickSlotArrayInitialized();
	void EnsureQuickSlotItemIdArrayInitialized();
	int32 FindInventorySlotIndexByQuickSlot(int32 QuickSlotIndex) const;
	FName FindItemIdByQuickSlot(int32 QuickSlotIndex) const;
	void SetQuickSlotInventoryIndexInternal(int32 QuickSlotIndex, int32 InventorySlotIndex);
	void ConfirmCollectedItem(FName ItemId, int32 Quantity);
	void ConfirmCollectedInventoryDelta(FName ItemId, int32 PreviousQuantity);
	void ConfirmCollectedMove(const FItemMoveRequest& Src, const FItemMoveRequest& Dest, int32 RequestedQuantity, EItemMoveResult Result, const FItemSlot& SrcBefore, const FItemSlot& DestBefore);
	bool ShouldConfirmCollectedMove(const FItemMoveRequest& Src, const FItemMoveRequest& Dest) const;
	void TryRestoreSavedQuestProgresses();
	void RestoreSavedQuestProgressesNow();
	void HandleQuestSubsystemLoaded();

	bool ValidateMoveRequests(const FItemMoveRequest& Src, const FItemMoveRequest& Dest) const;
	bool IsOwnedOrOpenedInventory(const UNInventoryComponent* InventoryRef) const;
	FString BuildInventoryActionMessage(EItemMoveResult Result) const;
	void NotifyInventoryActionMessage(EItemMoveResult Result);

public:
	UPROPERTY(BlueprintReadWrite, ReplicatedUsing = OnRep_PlayerData)
	FPlayerProfileData ProfileData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UNInventoryComponent> Inventory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UNInventoryComponent> Equipment;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UNInventoryComponent> HideoutStash;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UNInventoryComponent> ItemBox;

	UFUNCTION(BlueprintCallable)
	FPlayerProfileData GetPlayerData()
	{
		return ProfileData;
	}

	UFUNCTION(BlueprintCallable)
	void SetPlayerProfile(FPlayerProfileData p_Data)
	{
		ProfileData = p_Data;
	}

	UFUNCTION(BlueprintCallable)
	FString GetLocalPlayerId() const
	{
		return ProfileData.PlayerId;
	}

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	FEquipmentSummary GetEquipmentSummary() const
	{
		return CachedEquipmentSummary;
	}

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	float GetEquipmentAdditiveValue(FGameplayTag EffectTag) const
	{
		return CachedEquipmentSummary.AdditiveValues.FindRef(EffectTag);
	}

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	float GetEquipmentMultiplierValue(FGameplayTag EffectTag) const
	{
		const float Value = CachedEquipmentSummary.Multipliers.FindRef(EffectTag);
		return FMath::IsNearlyZero(Value) ? 1.f : Value;
	}

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	float GetEquipmentOverrideValue(FGameplayTag EffectTag, bool& bHasOverride) const
	{
		if (const float* FoundValue = CachedEquipmentSummary.OverrideValues.Find(EffectTag))
		{
			bHasOverride = true;
			return *FoundValue;
		}

		bHasOverride = false;
		return 0.f;
	}

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool HasEquipmentFlag(FGameplayTag EffectTag) const
	{
		return CachedEquipmentSummary.EnabledFlags.Contains(EffectTag);
	}

	UFUNCTION(BlueprintCallable, Category = "Equipment")
	FName GetEquippedWeaponIdBySlot(int32 SlotIndex) const
	{
		if (CachedEquipmentSummary.WeaponIdsBySlot.IsValidIndex(SlotIndex))
		{
			return CachedEquipmentSummary.WeaponIdsBySlot[SlotIndex];
		}

		return NAME_None;
	}

	const TArray<FName>& GetEquippedWeaponSlots() const
	{
		return CachedEquipmentSummary.WeaponIdsBySlot;
	}

	UFUNCTION(BlueprintCallable, Category = "QuickSlot")
	int32 GetQuickSlotInventoryIndex(int32 QuickSlotIndex) const
	{
		return FindInventorySlotIndexByQuickSlot(QuickSlotIndex);
	}

	UFUNCTION(BlueprintCallable, Category = "QuickSlot")
	FName GetQuickSlotItemId(int32 QuickSlotIndex) const
	{
		return FindItemIdByQuickSlot(QuickSlotIndex);
	}

	UFUNCTION(BlueprintCallable, Category = "QuickSlot")
	void Request_SetQuickSlotIndex(int32 QuickSlotIndex, int32 InventorySlotIndex);

	UFUNCTION(Server, Reliable)
	void Server_SetQuickSlotIndex(int32 QuickSlotIndex, int32 InventorySlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Storage")
	bool IsHideoutPhase() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	bool bHasItem = false;

protected:
	bool bInitRequestSent = false;
	bool bInventoryUIBound = false;
	bool bPlayerDataLoaded = false;
	bool bProfileLoadRequested = false;
	bool bQuestRestoreRequested = false;
	bool bQuestRestoreCompleted = false;
	int32 BaseInventorySlotCount = 10;
	FEquipmentSummary CachedEquipmentSummary;
	TArray<FQuestProgressSyncData> PendingSavedQuestProgresses;

	UPROPERTY(ReplicatedUsing = OnRep_QuickSlotInventoryIndices)
	TArray<int32> QuickSlotInventoryIndices;

	UPROPERTY(ReplicatedUsing = OnRep_QuickSlotItemIds)
	TArray<FName> QuickSlotItemIds;
};
