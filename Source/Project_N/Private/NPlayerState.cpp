#include "NPlayerState.h"

#include "Kismet/GameplayStatics.h"
#include "PlayerController/NPlayerController.h"
#include "PlayerController/NPlayerController_Raid.h"
#include "System/NCoopSubsystem.h"
#include "System/NHideoutLocalPlayerSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "NInventoryComponent.h"
#include "PlayerCharacter.h"
#include "System/NSaveManagementSubsystem.h"
#include "NSaveGame_Profile.h"
#include "System/InventoryRuleSubsystem.h"
#include "System/ItemDefinitionSubsystem.h"
#include "System/QuestManagementSubsystem.h"
#include "System/NTravelSaveSubsystem.h"
#include "NWorldItem.h"
#include "Project_N/Data/WeaponDataAsset.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	EWeaponType GetWeaponTypeFromEquipmentItemId(FName ItemId)
	{
		static const FName RifleId(TEXT("item_common_m4x"));
		static const FName PistolId(TEXT("item_common_model11"));
		static const FName ShotgunId(TEXT("item_common_rs12"));
		static const FName SniperId(TEXT("item_common_n700"));

		if (ItemId == RifleId)
		{
			return EWeaponType::Rifle;
		}

		if (ItemId == PistolId)
		{
			return EWeaponType::Pistol;
		}

		if (ItemId == ShotgunId)
		{
			return EWeaponType::Shotgun;
		}

		if (ItemId == SniperId)
		{
			return EWeaponType::Sniper;
		}

		return EWeaponType::None;
	}

	struct FDeathDropEntry
	{
		TObjectPtr<UNItemDefinition> ItemDef = nullptr;
		FItemInstance ItemInstance;
	};
}

ANPlayerState::ANPlayerState()
{
	bReplicates = true;

	// 드랍 아이템도 루팅 아이템과 같은 BP를 기본으로 사용한다.
	static ConstructorHelpers::FClassFinder<ANWorldItem> DroppedWorldItemBPClass(
		TEXT("/Game/BluePrint/WorldItem/BP_WorldItem"));
	if (DroppedWorldItemBPClass.Succeeded())
	{
		DroppedWorldItemClass = DroppedWorldItemBPClass.Class;
	}

	Inventory = CreateDefaultSubobject<UNInventoryComponent>(TEXT("InventoryComponent"));
	BaseInventorySlotCount = Inventory->SlotCount;

	Equipment = CreateDefaultSubobject<UNInventoryComponent>(TEXT("EquipmentComponent"));
	Equipment->bEquipmentRules = true;

	HideoutStash = CreateDefaultSubobject<UNInventoryComponent>(TEXT("HideoutStashComponent"));
	HideoutStash->SlotCount = 100;
	HideoutStash->InvenType = ENSlotType::Stash;

	QuickSlotInventoryIndices.Init(INDEX_NONE, 4);
	QuickSlotItemIds.Init(NAME_None, 4);
}

void ANPlayerState::CopyProperties(APlayerState* PlayerState)
{
	Super::CopyProperties(PlayerState);

	ANPlayerState* MyPlayerState = Cast<ANPlayerState>(PlayerState);
	if (MyPlayerState)
	{
		MyPlayerState->ProfileData = ProfileData;
	}
}

void ANPlayerState::BeginPlay()
{
	Super::BeginPlay();

	EnsureQuickSlotArrayInitialized();
	EnsureQuickSlotItemIdArrayInitialized();

	if (Inventory && BaseInventorySlotCount <= 0)
	{
		BaseInventorySlotCount = FMath::Max(1, Inventory->SlotCount);
	}

	UE_LOG(LogTemp, Log, TEXT("[PS]BeginPlay : BeginPlay"));
}

void ANPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ANPlayerState, ProfileData);
	DOREPLIFETIME(ANPlayerState, QuickSlotInventoryIndices);
	DOREPLIFETIME(ANPlayerState, QuickSlotItemIds);
}

bool ANPlayerState::GetIsReady()
{
	return ProfileData.bIsReady;
}

void ANPlayerState::SetIsReady(bool p_bIsReady)
{
	ProfileData.bIsReady = p_bIsReady;

	if (HasAuthority())
	{
		OnRep_PlayerData();
	}
}

void ANPlayerState::Request_InitializePlayerData()
{
	AController* Ctrl = GetOwningController();
	if (!Ctrl || !Ctrl->IsLocalPlayerController())
	{
		return;
	}

	if (bInitRequestSent)
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return;
	}

	UNCoopSubsystem* CS = GI->GetSubsystem<UNCoopSubsystem>();
	if (!CS)
	{
		return;
	}

	FPlayerProfileData LocalProfile = CS->GetLocalPlayerProfile();
	if (LocalProfile.PlayerId == NONE_PLAYERKEY)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PS]Request_InitializePlayerData: LocalProfile.PlayerId is NONE_PLAYERKEY"));
		return;
	}

	bInitRequestSent = true;
	Server_InitializePlayerData(LocalProfile);
}

void ANPlayerState::Server_InitializePlayerData_Implementation(FPlayerProfileData p_Profile)
{
	if (!HasAuthority())
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return;
	}

	UNCoopSubsystem* CS = GI->GetSubsystem<UNCoopSubsystem>();
	if (!CS)
	{
		return;
	}

	// 서버 authoritative ProfileData 확정
	SetPlayerProfile(p_Profile);

	// 서버 매치 프로필 목록에 등록
	CS->AddPlayerProfile(p_Profile);

	bool bTravelLoadWillHandleProfile = false;
	if (UNTravelSaveSubsystem* TravelSys = GI->GetSubsystem<UNTravelSaveSubsystem>())
	{
		bTravelLoadWillHandleProfile = TravelSys->IsLoadingAfterTravel();
	}

	if (!bTravelLoadWillHandleProfile)
	{
		Server_LoadPlayerData(ProfileData.PlayerId);
	}
	else
	{
		UE_LOG(LogTemp, Log,
			TEXT("[PS]Server_InitializePlayerData: Defer load to TravelSave. PlayerId=%s"),
			*ProfileData.PlayerId);
	}

	UE_LOG(LogTemp, Log, TEXT("[PS]Server_InitializePlayerData: PlayerId=%s DisplayName=%s"),
		*ProfileData.PlayerId, *ProfileData.DisplayName);
}

void ANPlayerState::TryBindInvenWidget()
{
	AController* Ctrl = GetOwningController();
	if (!Ctrl || !Ctrl->IsLocalPlayerController())
	{
		return;
	}

	if (bInventoryUIBound)
	{
		return;
	}

	ANPlayerController* PC = Cast<ANPlayerController>(Ctrl);
	if (!PC)
	{
		return;
	}

	bInventoryUIBound = true;

	PC->OnBindInvenComp.Broadcast(Inventory);
	PC->OnBindEquipComp.Broadcast(Equipment);
	PC->OnBindStashComp.Broadcast(HideoutStash);
}

void ANPlayerState::Request_AddItemByIdToInven(FName p_DefId, int32 p_Amount)
{
	Server_AddItemByIdToInven(p_DefId, p_Amount);
}

void ANPlayerState::Server_AddItemByIdToInven_Implementation(FName p_DefId, int32 p_Amount)
{
	if (!HasAuthority() || !Inventory) return;

	const int32 PreviousQuantity = Inventory->GetTotalItemQuantityById(p_DefId);
	Inventory->AddItemById(p_DefId, p_Amount);
	ConfirmCollectedInventoryDelta(p_DefId, PreviousQuantity);
	SyncOwnedInventories();
}

void ANPlayerState::Request_RemoveItemByIdToInven(FName p_DefId, int32 p_Amount)
{
	Server_RemoveItemByIdToInven(p_DefId, p_Amount);
}

void ANPlayerState::Server_RemoveItemByIdToInven_Implementation(FName p_DefId, int32 p_Amount)
{
	if (!HasAuthority() || !Inventory) return;

	Inventory->RemoveItemById(p_DefId, p_Amount);
	SyncOwnedInventories();
}

void ANPlayerState::Request_RemoveItemBySlotToInven(int32 p_Index, int32 p_Amount)
{
	Server_RemoveItemBySlotToInven(p_Index, p_Amount);
}

void ANPlayerState::Server_RemoveItemBySlotToInven_Implementation(int32 p_Index, int32 p_Amount)
{
	if (!HasAuthority() || !Inventory) return;

	Inventory->RemoveItemBySlot(p_Index, p_Amount);
	SyncOwnedInventories();
}

void ANPlayerState::Client_SyncItemToInven_Implementation(const TArray<FItemSlot>& Slots, int32 p_SlotCount)
{
	if (!Inventory) return;

	Inventory->InitializeSlot(p_SlotCount, ENSlotType::Inventory);

	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FItemSlot& S = Slots[Index];
		// 복제된 SlotIndex 값 대신 실제 배열 위치를 기준으로 동기화한다.
		if (!S.IsEmpty() && Inventory->IsValidSlotIndex(Index))
		{
			Inventory->Slots[Index].SetItem(S.Item);
		}
	}

	Inventory->OnUpdateInvenUI.Broadcast();
}

void ANPlayerState::Client_SyncItemToEquip_Implementation(const TArray<FItemSlot>& Slots, int32 p_SlotCount)
{
	if (!Equipment) return;

	Equipment->InitializeSlot(ENSlotType::Equipment);

	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FItemSlot& S = Slots[Index];
		// 장비 슬롯 swap 이후에도 현재 배열 위치가 곧 실제 슬롯 번호가 되도록 맞춘다.
		if (!S.IsEmpty() && Equipment->IsValidSlotIndex(Index))
		{
			Equipment->Slots[Index].SetItem(S.Item);
		}
	}

	// 클라이언트도 장비 슬롯 변경 직후 캐시를 다시 만들어야 1,2번 입력이 최신 슬롯을 본다.
	HandleEquipmentStateChanged();
	Equipment->OnUpdateInvenUI.Broadcast();
}

void ANPlayerState::Client_SyncItemToStash_Implementation(const TArray<FItemSlot>& Slots, int32 p_SlotCount)
{
	if (!HideoutStash) return;

	HideoutStash->InitializeSlot(p_SlotCount, ENSlotType::Stash);

	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FItemSlot& S = Slots[Index];
		// stash도 동일하게 실제 배열 인덱스를 기준으로 복원한다.
		if (!S.IsEmpty() && HideoutStash->IsValidSlotIndex(Index))
		{
			HideoutStash->Slots[Index].SetItem(S.Item);
		}
	}

	HideoutStash->OnUpdateInvenUI.Broadcast();
}

void ANPlayerState::Client_SyncItemToItemBox_Implementation(const TArray<FItemSlot>& Slots, int32 p_SlotCount)
{
	if (!ItemBox) return;

	ItemBox->InitializeSlot(p_SlotCount, ENSlotType::ItemBox);

	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (!ItemBox->IsValidSlotIndex(Index))
		{
			continue;
		}

		ItemBox->Slots[Index] = Slots[Index];
		ItemBox->Slots[Index].SlotIndex = Index;
	}

	ItemBox->OnUpdateInvenUI.Broadcast();
}

void ANPlayerState::Request_CheckHasItemAtleast(FName p_DefId, int32 p_Amount)
{
	Server_CheckHasItemAtleast(p_DefId, p_Amount);
}

void ANPlayerState::Server_CheckHasItemAtleast_Implementation(FName p_DefId, int32 p_Amount)
{
	if (!HasAuthority() || !Inventory) return;

	const bool bEnough = Inventory->HasItemAtLeast(p_DefId, p_Amount);
	bHasItem = bEnough;
	Client_CheckHasItemAtleast(bEnough);
}

void ANPlayerState::Client_CheckHasItemAtleast_Implementation(bool p_bEnough)
{
	bHasItem = p_bEnough;
}

void ANPlayerState::Request_SavePlayerData()
{
	Server_SavePlayerData(GetLocalPlayerId());
}

void ANPlayerState::Request_SavePlayerDataForTravel()
{
	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		NotifyTravelSaveFinished(false);
		return;
	}

	UNSaveManagementSubsystem* SMS = GI->GetSubsystem<UNSaveManagementSubsystem>();
	if (!SMS)
	{
		NotifyTravelSaveFinished(false);
		return;
	}

	if (!SMS->OnPlayerSaveFinished.IsBoundToObject(this))
	{
		SMS->OnPlayerSaveFinished.AddUObject(this, &ANPlayerState::HandleSaveFinished);
	}

	Server_SavePlayerData(GetLocalPlayerId());
}

bool ANPlayerState::Debug_DeleteOwnPlayerSaveData()
{
	AController* Ctrl = GetOwningController();
	if (!Ctrl || !Ctrl->IsLocalPlayerController())
	{
		return false;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return false;
	}

	UNSaveManagementSubsystem* SMS = GI->GetSubsystem<UNSaveManagementSubsystem>();
	if (!SMS)
	{
		return false;
	}

	const FString LocalPlayerId = GetLocalPlayerId();
	if (LocalPlayerId.IsEmpty())
	{
		return false;
	}

	return SMS->Debug_DeletePlayerProfileData(LocalPlayerId);
}

void ANPlayerState::Server_SavePlayerData_Implementation(const FString& p_PlayerId)
{
	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	UNSaveManagementSubsystem* SMS = GI->GetSubsystem<UNSaveManagementSubsystem>();
	if (!SMS) return;

	UNSaveGame_Profile* Save = BuildProfileSaveData();
	if (!Save)
	{
		NotifyTravelSaveFinished(false);
		return;
	}

	SMS->SavePlayerProfileData(p_PlayerId, Save);
}

void ANPlayerState::Client_SavePlayerData_Implementation()
{
}

void ANPlayerState::Request_LoadPlayerData()
{
	Server_LoadPlayerData(GetLocalPlayerId());
}

void ANPlayerState::Request_LoadPlayerDataForTravel()
{
	Request_LoadPlayerData();
}

void ANPlayerState::Server_LoadPlayerData_Implementation(const FString& p_PlayerId)
{
	if (p_PlayerId.IsEmpty() || p_PlayerId == NONE_PLAYERKEY)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[PS]Server_LoadPlayerData: Skip invalid PlayerId=%s"),
			*p_PlayerId);
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	if (bPlayerDataLoaded && p_PlayerId == GetLocalPlayerId())
	{
		UE_LOG(LogTemp, Log,
			TEXT("[PS]Server_LoadPlayerData: Already loaded. PlayerId=%s"),
			*p_PlayerId);

		if (UNTravelSaveSubsystem* TravelSys = GI->GetSubsystem<UNTravelSaveSubsystem>())
		{
			if (TravelSys->IsLoadingAfterTravel())
			{
				NotifyTravelLoadFinished(true);
			}
		}
		return;
	}

	if (bProfileLoadRequested && p_PlayerId == GetLocalPlayerId())
	{
		UE_LOG(LogTemp, Log,
			TEXT("[PS]Server_LoadPlayerData: Already requested. PlayerId=%s"),
			*p_PlayerId);
		return;
	}

	UNSaveManagementSubsystem* SMS = GI->GetSubsystem<UNSaveManagementSubsystem>();
	if (!SMS) return;

	if (!SMS->OnUpdateSlotByCache.IsBoundToObject(this))
	{
		SMS->OnUpdateSlotByCache.AddUObject(this, &ANPlayerState::Finish_LoadPlayerData);
	}

	if (!SMS->OnPlayerLoadFinished.IsBoundToObject(this))
	{
		SMS->OnPlayerLoadFinished.AddUObject(this, &ANPlayerState::HandleLoadFinished);
	}

	bProfileLoadRequested = true;
	SMS->LoadPlayerProfileData(p_PlayerId);
}

void ANPlayerState::Client_LoadPlayerData_Implementation(const FString& p_PlayerId)
{
	TryBindInvenWidget();
}

void ANPlayerState::Finish_LoadPlayerData(const FString p_PlayerId)
{
	if (p_PlayerId != GetLocalPlayerId())
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	UNSaveManagementSubsystem* SMS = GI->GetSubsystem<UNSaveManagementSubsystem>();
	if (!SMS) return;

	UNSaveGame_Profile* LoadProfile = SMS->GetProfileCacheDataById(GetLocalPlayerId());
	if (!LoadProfile)
	{
		UE_LOG(LogTemp, Log,
			TEXT("[PS]Finish_LoadPlayerData: New profile defaults. PlayerId=%s SaveSlotKey=%s InternalProfileId=%s"),
			*p_PlayerId,
			*GetLocalPlayerId(),
			*ProfileData.PlayerId);
		ApplyProfileSaveData(nullptr);
		bPlayerDataLoaded = true;
		bProfileLoadRequested = false;
		HandleEquipmentStateChanged();
		SyncOwnedInventories();
		Client_LoadPlayerData(p_PlayerId);

		UE_LOG(LogTemp, Log,
			TEXT("[PS]Finish_LoadPlayerData: Completed default profile PlayerId=%s InventorySlots=%d StashSlots=%d"),
			*p_PlayerId,
			Inventory ? Inventory->SlotCount : -1,
			HideoutStash ? HideoutStash->SlotCount : -1);
		return;
	}

	ApplyProfileSaveData(LoadProfile);
	bPlayerDataLoaded = true;
	bProfileLoadRequested = false;
	HandleEquipmentStateChanged();

	if (AController* OwningController = GetOwningController())
	{
		if (APlayerCharacter* PlayerChr = Cast<APlayerCharacter>(OwningController->GetPawn()))
		{
			if (LoadProfile && LoadProfile->bHasSavedPlayerStats)
			{
				PlayerChr->ApplyPersistentStatsFromSave(*LoadProfile);
				PlayerChr->ApplyPersistentWeaponAmmoFromSave(*LoadProfile);
			}
			else
			{
				// 레거시 세이브는 저장된 스탯이 없으므로 기존처럼 최대치로 초기화한다.
				PlayerChr->RestoreVitalsToMax();
			}

			// 저장 스탯 적용이 끝난 시점의 레벨/경험치를 레이드 결과 UI의 시작값으로 동기화한다.
			if (ANPlayerController_Raid* RaidPC = Cast<ANPlayerController_Raid>(OwningController))
			{
				RaidPC->Client_SetRaidStartProgress(
					PlayerChr->GetPlayerLevel(),
					PlayerChr->GetCurrentExp(),
					PlayerChr->GetExpToNextLevel());
			}
		}
	}

	TryRestoreSavedQuestProgresses();

	// 데이터 먼저 sync
	SyncOwnedInventories();

	// 그 다음 UI 바인딩 허용
	Client_LoadPlayerData(p_PlayerId);

	UE_LOG(LogTemp, Log,
		TEXT("[PS]Finish_LoadPlayerData: Completed PlayerId=%s InventorySlots=%d StashSlots=%d"),
		*p_PlayerId,
		Inventory ? Inventory->SlotCount : -1,
		HideoutStash ? HideoutStash->SlotCount : -1);
}

void ANPlayerState::TryRestoreSavedQuestProgresses()
{
	if (!HasAuthority())
	{
		return;
	}

	if (bQuestRestoreCompleted || bQuestRestoreRequested || PendingSavedQuestProgresses.Num() == 0)
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return;
	}

	UQuestManagementSubsystem* QuestSubsystem = GI->GetSubsystem<UQuestManagementSubsystem>();
	if (!QuestSubsystem)
	{
		return;
	}

	APlayerState* QuestOwnerPlayerState = QuestSubsystem->GetQuestOwnerPlayerState();
	if (QuestOwnerPlayerState && QuestOwnerPlayerState != this)
	{
		return;
	}

	if (QuestSubsystem->IsLoaded())
	{
		bQuestRestoreRequested = true;
		RestoreSavedQuestProgressesNow();
		return;
	}

	if (!QuestSubsystem->OnQuestLoaded.IsBoundToObject(this))
	{
		QuestSubsystem->OnQuestLoaded.AddUObject(this, &ANPlayerState::HandleQuestSubsystemLoaded);
	}

	bQuestRestoreRequested = true;
}

void ANPlayerState::HandleQuestSubsystemLoaded()
{
	RestoreSavedQuestProgressesNow();
}

void ANPlayerState::ClearRaidCarriedInventoryAndEquipment()
{
	if (!HasAuthority())
	{
		return;
	}

	EnsureQuickSlotArrayInitialized();
	EnsureQuickSlotItemIdArrayInitialized();

	if (Equipment)
	{
		Equipment->InitializeSlot(ENSlotType::Equipment);
	}

	HandleEquipmentStateChanged();

	if (Inventory)
	{
		const int32 DesiredInventorySlotCount = FMath::Max(1, GetDesiredInventorySlotCountFromEquipment());
		Inventory->InitializeSlot(DesiredInventorySlotCount, ENSlotType::Inventory);
	}

	QuickSlotInventoryIndices.Init(INDEX_NONE, 4);
	QuickSlotItemIds.Init(NAME_None, 4);
	BroadcastQuickSlotChanged();

	UE_LOG(LogTemp, Log,
		TEXT("[PS]ClearRaidCarriedInventoryAndEquipment: PlayerId=%s InventorySlots=%d EquipmentSlots=%d"),
		*GetLocalPlayerId(),
		Inventory ? Inventory->SlotCount : -1,
		Equipment ? Equipment->SlotCount : -1);

	SyncOwnedInventories();
}

bool ANPlayerState::DropRaidCarriedInventoryAndEquipmentOnDeath(const FVector& CenterLocation, const FRotator& FacingRotation)
{
	if (!HasAuthority() || IsHideoutPhase())
	{
		return false;
	}

	if (!GetWorld())
	{
		return false;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return false;
	}

	UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys)
	{
		return false;
	}

	TArray<FDeathDropEntry> PendingDrops;
	bool bHasMissingItemDefinition = false;
	auto CollectDropsFromInventory = [&](UNInventoryComponent* SourceInventory)
	{
		if (!SourceInventory)
		{
			return;
		}

		for (const FItemSlot& Slot : SourceInventory->Slots)
		{
			if (Slot.IsEmpty())
			{
				continue;
			}

			const UNItemDefinition* ItemDef = ItemDefSys->FindItemDefinition(Slot.GetDefId());
			if (!ItemDef)
			{
				bHasMissingItemDefinition = true;
				continue;
			}

			if (!Slot.Item.IsValid())
			{
				continue;
			}

			FDeathDropEntry& Entry = PendingDrops.AddDefaulted_GetRef();
			Entry.ItemDef = const_cast<UNItemDefinition*>(ItemDef);
			Entry.ItemInstance = Slot.Item;
		}
	};

	CollectDropsFromInventory(Inventory);
	CollectDropsFromInventory(Equipment);

	if (bHasMissingItemDefinition)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[PS]DropRaidCarriedInventoryAndEquipmentOnDeath: Aborted due to missing item definition. PlayerId=%s"),
			*GetLocalPlayerId());
		return false;
	}

	if (PendingDrops.Num() == 0)
	{
		return false;
	}

	UClass* WorldItemClassToSpawn = DroppedWorldItemClass ? DroppedWorldItemClass.Get() : ANWorldItem::StaticClass();
	if (!WorldItemClassToSpawn)
	{
		return false;
	}

	const FVector ForwardVector = FacingRotation.Vector().GetSafeNormal2D();
	const FVector FallbackForward = ForwardVector.IsNearlyZero() ? FVector::ForwardVector : ForwardVector;
	const float AngleStepDegrees = 360.f / static_cast<float>(PendingDrops.Num());
	const float BaseRadius = FMath::Clamp(90.f + PendingDrops.Num() * 5.f, 90.f, 180.f);
	const FVector SpawnCenter = CenterLocation + FVector(0.f, 0.f, 30.f);

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetPawn();
	SpawnParams.Instigator = Cast<APawn>(GetPawn());
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	TArray<ANWorldItem*> SpawnedItems;
	SpawnedItems.Reserve(PendingDrops.Num());

	for (int32 Index = 0; Index < PendingDrops.Num(); ++Index)
	{
		const FDeathDropEntry& Entry = PendingDrops[Index];
		if (!Entry.ItemDef || !Entry.ItemInstance.IsValid())
		{
			continue;
		}

		const float AngleDegrees = FacingRotation.Yaw + AngleStepDegrees * static_cast<float>(Index);
		const FVector RadialDirection = PendingDrops.Num() == 1
			? FallbackForward
			: FRotator(0.f, AngleDegrees, 0.f).Vector().GetSafeNormal2D();
		const float RadiusJitter = FMath::FRandRange(-12.f, 12.f);
		const FVector SpawnLocation = SpawnCenter + RadialDirection * (BaseRadius + RadiusJitter);
		const FRotator SpawnRotation = RadialDirection.Rotation();

		ANWorldItem* DroppedItem = GetWorld()->SpawnActor<ANWorldItem>(
			WorldItemClassToSpawn,
			SpawnLocation,
			SpawnRotation,
			SpawnParams);
		if (!DroppedItem)
		{
			for (ANWorldItem* SpawnedItem : SpawnedItems)
			{
				if (IsValid(SpawnedItem))
				{
					SpawnedItem->Destroy();
				}
			}

			UE_LOG(LogTemp, Warning,
				TEXT("[PS]DropRaidCarriedInventoryAndEquipmentOnDeath: Failed to spawn world item. PlayerId=%s Index=%d"),
				*GetLocalPlayerId(),
				Index);
			return false;
		}

		DroppedItem->InitItemInstance(Entry.ItemInstance, Entry.ItemDef);
		SpawnedItems.Add(DroppedItem);
	}

	UE_LOG(LogTemp, Log,
		TEXT("[PS]DropRaidCarriedInventoryAndEquipmentOnDeath: PlayerId=%s DroppedItems=%d Center=%s"),
		*GetLocalPlayerId(),
		SpawnedItems.Num(),
		*SpawnCenter.ToCompactString());

	ClearRaidCarriedInventoryAndEquipment();
	return true;
}

bool ANPlayerState::TryAddItemInstanceToInventory(const FItemInstance& ItemInstance)
{
	if (!HasAuthority() || !Inventory || !ItemInstance.IsValid())
	{
		return false;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return false;
	}

	UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys)
	{
		return false;
	}

	const UNItemDefinition* ItemDef = ItemDefSys->FindItemDefinition(ItemInstance.DefId);
	if (!ItemDef)
	{
		return false;
	}

	if (!CheckCanAddItemToInven(ItemInstance.DefId, ItemInstance.Quantity))
	{
		return false;
	}

	int32 RemainingQuantity = ItemInstance.Quantity;
	if (ItemDef->IsStackable())
	{
		const int32 MaxStack = ItemDef->GetMaxStack();
		for (FItemSlot& Slot : Inventory->Slots)
		{
			if (RemainingQuantity <= 0)
			{
				break;
			}

			if (Slot.IsEmpty() || Slot.GetDefId() != ItemInstance.DefId)
			{
				continue;
			}

			const int32 CurrentQuantity = FMath::Max(0, Slot.GetQuantity());
			const int32 AddableQuantity = FMath::Clamp(MaxStack - CurrentQuantity, 0, RemainingQuantity);
			if (AddableQuantity <= 0)
			{
				continue;
			}

			Slot.Item.Quantity = CurrentQuantity + AddableQuantity;
			RemainingQuantity -= AddableQuantity;
		}
	}

	while (RemainingQuantity > 0)
	{
		const int32 EmptySlotIndex = Inventory->FindFirstEmptySlot();
		if (EmptySlotIndex == INDEX_NONE)
		{
			return false;
		}

		FItemInstance NewItemInstance = ItemInstance;
		if (ItemDef->IsStackable())
		{
			const int32 MaxStack = ItemDef->GetMaxStack();
			NewItemInstance.Quantity = FMath::Clamp(RemainingQuantity, 1, MaxStack);
			NewItemInstance.EnsureGuid();
		}
		else
		{
			NewItemInstance.Quantity = 1;
		}

		Inventory->SetSlotItem(EmptySlotIndex, NewItemInstance);
		RemainingQuantity -= NewItemInstance.Quantity;
	}

	SyncOwnedInventories();
	return true;
}

void ANPlayerState::RestoreSavedQuestProgressesNow()
{
	if (!HasAuthority())
	{
		return;
	}

	if (bQuestRestoreCompleted || PendingSavedQuestProgresses.Num() == 0)
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return;
	}

	UQuestManagementSubsystem* QuestSubsystem = GI->GetSubsystem<UQuestManagementSubsystem>();
	if (!QuestSubsystem)
	{
		return;
	}

	if (!QuestSubsystem->IsLoaded())
	{
		if (!QuestSubsystem->OnQuestLoaded.IsBoundToObject(this))
		{
			QuestSubsystem->OnQuestLoaded.AddUObject(this, &ANPlayerState::HandleQuestSubsystemLoaded);
		}
		return;
	}

	QuestSubsystem->OnQuestLoaded.RemoveAll(this);

	for (const FQuestProgressSyncData& SyncData : PendingSavedQuestProgresses)
	{
		QuestSubsystem->ApplyQuestSyncData(SyncData);
	}

	UE_LOG(LogTemp, Log, TEXT("[PS]RestoreSavedQuestProgressesNow: Restored %d quests for PlayerId=%s"),
		PendingSavedQuestProgresses.Num(),
		*GetLocalPlayerId());

	PendingSavedQuestProgresses.Reset();
	bQuestRestoreRequested = false;
	bQuestRestoreCompleted = true;
}

void ANPlayerState::Request_AddtoPlayerProfileList()
{
	// 2단계부터는 legacy 호환용으로만 유지
	Request_InitializePlayerData();
}

void ANPlayerState::Server_AddtoPlayerProfileList_Implementation(FPlayerProfileData p_Profile)
{
	// 2단계부터는 legacy 호환용으로만 유지
	Server_InitializePlayerData(p_Profile);
}

void ANPlayerState::Client_AddtoPlayerProfileList_Implementation(FPlayerProfileData p_Profile)
{
	// 2단계부터는 더 이상 직접 로드 체인을 시작하지 않음
	SetPlayerProfile(p_Profile);
	OnUpdatePlayerName.ExecuteIfBound(p_Profile.DisplayName);
}

FItemMoveRequest ANPlayerState::MakeMoveRequest(UNInventoryComponent* InventoryRef, int32 SlotIndex) const
{
	return FItemMoveRequest::Make(const_cast<ANPlayerState*>(this), InventoryRef, SlotIndex);
}

void ANPlayerState::Request_MoveItem(FItemMoveRequest p_Src, FItemMoveRequest p_Dest, int32 p_Quantity)
{
	Server_MoveItem(p_Src, p_Dest, p_Quantity);
}

void ANPlayerState::Request_DepositAllToStash()
{
	Server_DepositAllToStash();
}

void ANPlayerState::Request_StoreInventoryItemToStash(int32 SourceSlotIndex)
{
	Server_StoreInventoryItemToStash(SourceSlotIndex);
}

void ANPlayerState::Request_SortHideoutStash()
{
	Server_SortHideoutStash();
}

void ANPlayerState::Request_SortInventory()
{
	Server_SortInventory();
}

void ANPlayerState::Request_SetQuickSlotIndex(int32 QuickSlotIndex, int32 InventorySlotIndex)
{
	Server_SetQuickSlotIndex(QuickSlotIndex, InventorySlotIndex);
}

void ANPlayerState::Server_MoveItem_Implementation(FItemMoveRequest p_Src, FItemMoveRequest p_Dest, int32 p_Quantity)
{
	UE_LOG(LogTemp, Log,
		TEXT("[PS]Server_MoveItem: SrcType=%d SrcIndex=%d DestType=%d DestIndex=%d Quantity=%d"),
		p_Src.InvenRef ? static_cast<int32>(p_Src.InvenRef->InvenType) : -1,
		p_Src.Index,
		p_Dest.InvenRef ? static_cast<int32>(p_Dest.InvenRef->InvenType) : -1,
		p_Dest.Index,
		p_Quantity);

	if (!HasAuthority())
	{
		return;
	}

	if (!ValidateMoveRequests(p_Src, p_Dest))
	{
		Client_ShowInventoryActionMessage(TEXT("Invalid inventory action."));
		SyncOwnedInventories();
		return;
	}

	if (p_Src.IsSameSlot(p_Dest))
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	UInventoryRuleSubsystem* RuleSys = GI->GetSubsystem<UInventoryRuleSubsystem>();
	if (!RuleSys) return;

	if (WouldEquipmentMoveDuplicateWeaponType(p_Src, p_Dest))
	{
		Client_ShowInventoryActionMessage(TEXT("Same weapon type is already equipped."));
		SyncOwnedInventories();
		return;
	}

	const FItemSlot* SrcBeforePtr = p_Src.InvenRef->GetSlot(p_Src.Index);
	const FItemSlot* DestBeforePtr = p_Dest.InvenRef->GetSlot(p_Dest.Index);
	if (!SrcBeforePtr || !DestBeforePtr)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[PS]Server_MoveItem: Invalid slot after validation. SrcSlots=%d SrcIndex=%d DestSlots=%d DestIndex=%d"),
			p_Src.InvenRef ? p_Src.InvenRef->Slots.Num() : -1,
			p_Src.Index,
			p_Dest.InvenRef ? p_Dest.InvenRef->Slots.Num() : -1,
			p_Dest.Index);
		Client_ShowInventoryActionMessage(TEXT("Invalid inventory action."));
		SyncOwnedInventories();
		return;
	}

	const FItemSlot SrcBefore = *SrcBeforePtr;
	const FItemSlot DestBefore = *DestBeforePtr;
	const EItemMoveResult Result = RuleSys->MoveItem(p_Src, p_Dest, p_Quantity);
	RuleSys->PrintLogMoveResult(Result);
	NotifyInventoryActionMessage(Result);
	ConfirmCollectedMove(p_Src, p_Dest, p_Quantity, Result, SrcBefore, DestBefore);

	if (Result == EItemMoveResult::Success)
	{
		if (p_Src.InvenRef && p_Src.InvenRef->InvenType == ENSlotType::ItemBox && p_Src.InvenRef->IsValidSlotIndex(p_Src.Index))
		{
			FItemSlot& SrcSlot = p_Src.InvenRef->Slots[p_Src.Index];
			if (!SrcSlot.IsEmpty())
			{
				SrcSlot.bIdentified = true;
			}
		}

		if (p_Dest.InvenRef && p_Dest.InvenRef->InvenType == ENSlotType::ItemBox && p_Dest.InvenRef->IsValidSlotIndex(p_Dest.Index))
		{
			FItemSlot& DestSlot = p_Dest.InvenRef->Slots[p_Dest.Index];
			if (!DestSlot.IsEmpty())
			{
				DestSlot.bIdentified = true;
			}
		}
	}

	SyncOwnedInventories();
}

void ANPlayerState::Server_SortInventory_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("[PS]Server_SortInventory"));

	if (!HasAuthority() || !Inventory)
	{
		return;
	}

	Inventory->SortInventoryContents(GetDesiredInventorySlotCountFromEquipment());
	SyncOwnedInventories();
}

void ANPlayerState::Server_DepositAllToStash_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("[PS]Server_DepositAllToStash"));

	if (!HasAuthority() || !Inventory || !HideoutStash || !IsHideoutPhase())
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	UInventoryRuleSubsystem* RuleSys = GI->GetSubsystem<UInventoryRuleSubsystem>();
	if (!RuleSys) return;

	for (int32 SlotIndex = 0; SlotIndex < Inventory->SlotCount; ++SlotIndex)
	{
		if (!Inventory->IsValidSlotIndex(SlotIndex))
		{
			continue;
		}

		const FItemSlot* SourceSlot = Inventory->GetSlot(SlotIndex);
		if (!SourceSlot || SourceSlot->IsEmpty())
		{
			continue;
		}

		int32 DestIndex = HideoutStash->GetFirstItemSlot(SourceSlot->GetDefId());
		if (DestIndex == INDEX_NONE)
		{
			DestIndex = HideoutStash->GetFirstEmptySlot();
		}

		if (DestIndex == INDEX_NONE)
		{
			continue;
		}

		FItemMoveRequest Src = MakeMoveRequest(Inventory, SlotIndex);
		FItemMoveRequest Dest = MakeMoveRequest(HideoutStash, DestIndex);
		const EItemMoveResult Result = RuleSys->MoveItem(Src, Dest, -1);
		RuleSys->PrintLogMoveResult(Result);
	}

	HideoutStash->SortInventoryContents(HideoutStash->SlotCount);
	Inventory->SortInventoryContents(Inventory->SlotCount);
	SyncOwnedInventories();
}

void ANPlayerState::Server_StoreInventoryItemToStash_Implementation(int32 SourceSlotIndex)
{
	UE_LOG(LogTemp, Log, TEXT("[PS]Server_StoreInventoryItemToStash: SourceSlotIndex=%d"), SourceSlotIndex);

	if (!HasAuthority() || !Inventory || !HideoutStash || !IsHideoutPhase())
	{
		return;
	}

	if (!Inventory->IsValidSlotIndex(SourceSlotIndex))
	{
		Client_ShowInventoryActionMessage(TEXT("Invalid inventory action."));
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return;
	}

	UInventoryRuleSubsystem* RuleSys = GI->GetSubsystem<UInventoryRuleSubsystem>();
	if (!RuleSys)
	{
		return;
	}

	bool bMovedAnyItem = false;

	while (Inventory->IsValidSlotIndex(SourceSlotIndex))
	{
		const FItemSlot* SourceSlot = Inventory->GetSlot(SourceSlotIndex);
		if (!SourceSlot || SourceSlot->IsEmpty())
		{
			break;
		}

		int32 DestIndex = HideoutStash->GetFirstItemSlot(SourceSlot->GetDefId());
		if (DestIndex == INDEX_NONE)
		{
			DestIndex = HideoutStash->GetFirstEmptySlot();
		}

		if (DestIndex == INDEX_NONE)
		{
			Client_ShowInventoryActionMessage(TEXT("Stash is full."));
			break;
		}

		FItemMoveRequest Src = MakeMoveRequest(Inventory, SourceSlotIndex);
		FItemMoveRequest Dest = MakeMoveRequest(HideoutStash, DestIndex);
		const EItemMoveResult Result = RuleSys->MoveItem(Src, Dest, SourceSlot->GetQuantity());
		RuleSys->PrintLogMoveResult(Result);

		if (Result != EItemMoveResult::Success)
		{
			if (!bMovedAnyItem)
			{
				if (Result == EItemMoveResult::DestFull)
				{
					Client_ShowInventoryActionMessage(TEXT("Stash is full."));
				}
				else
				{
					NotifyInventoryActionMessage(Result);
				}
			}
			break;
		}

		bMovedAnyItem = true;
	}

	SyncOwnedInventories();
}

void ANPlayerState::Server_SortHideoutStash_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("[PS]Server_SortHideoutStash"));

	if (!HasAuthority() || !HideoutStash || !IsHideoutPhase())
	{
		return;
	}

	HideoutStash->SortInventoryContents(HideoutStash->SlotCount);
	SyncOwnedInventories();
}

void ANPlayerState::Server_SetQuickSlotIndex_Implementation(int32 QuickSlotIndex, int32 InventorySlotIndex)
{
	EnsureQuickSlotArrayInitialized();
	EnsureQuickSlotItemIdArrayInitialized();

	if (!QuickSlotInventoryIndices.IsValidIndex(QuickSlotIndex))
	{
		return;
	}

	if (InventorySlotIndex != INDEX_NONE)
	{
		if (!Inventory || !Inventory->IsValidSlotIndex(InventorySlotIndex))
		{
			return;
		}

		UGameInstance* GI = GetGameInstance();
		if (!GI)
		{
			return;
		}

		UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
		if (!ItemDefSys)
		{
			return;
		}

		const FItemSlot& TargetSlot = Inventory->Slots[InventorySlotIndex];
		if (TargetSlot.IsEmpty())
		{
			return;
		}

		const UNItemDefinition* ItemDef = ItemDefSys->FindItemDefinition(TargetSlot.GetDefId());
		if (!ItemDef || !ItemDef->IsUsable())
		{
			return;
		}
	}

	SetQuickSlotInventoryIndexInternal(QuickSlotIndex, InventorySlotIndex);
}

void ANPlayerState::Request_EquipItem(FItemMoveRequest p_Src, FItemMoveRequest p_Dest, int32 p_Quantity)
{
	Server_EquipItem(p_Src, p_Dest, p_Quantity);
}

void ANPlayerState::Server_EquipItem_Implementation(FItemMoveRequest p_Src, FItemMoveRequest p_Dest, int32 p_Quantity)
{
	UE_LOG(LogTemp, Log,
		TEXT("[PS]Server_EquipItem: SrcType=%d SrcIndex=%d DestType=%d DestIndex=%d Quantity=%d"),
		p_Src.InvenRef ? static_cast<int32>(p_Src.InvenRef->InvenType) : -1,
		p_Src.Index,
		p_Dest.InvenRef ? static_cast<int32>(p_Dest.InvenRef->InvenType) : -1,
		p_Dest.Index,
		p_Quantity);

	if (!HasAuthority())
	{
		return;
	}

	if (!ValidateMoveRequests(p_Src, p_Dest))
	{
		return;
	}

	if (p_Src.IsSameSlot(p_Dest))
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	UInventoryRuleSubsystem* RuleSys = GI->GetSubsystem<UInventoryRuleSubsystem>();
	if (!RuleSys) return;

	if (WillEquipmentMoveExceedInventoryCapacity(p_Src, p_Dest))
	{
		RuleSys->PrintLogMoveResult(EItemMoveResult::InventoryCapacityExceeded);
		NotifyInventoryActionMessage(EItemMoveResult::InventoryCapacityExceeded);
		SyncOwnedInventories();
		return;
	}

	if (WouldEquipmentMoveDuplicateWeaponType(p_Src, p_Dest))
	{
		Client_ShowInventoryActionMessage(TEXT("Same weapon type is already equipped."));
		SyncOwnedInventories();
		return;
	}

	const EItemMoveResult Result = RuleSys->EquipItem(p_Src, p_Dest, p_Quantity);
	RuleSys->PrintLogMoveResult(Result);
	NotifyInventoryActionMessage(Result);

	if (Result == EItemMoveResult::Success)
	{
		HandleEquipmentStateChanged();
	}

	SyncOwnedInventories();
}

void ANPlayerState::Request_UnEquipItem(FItemMoveRequest p_Src, FItemMoveRequest p_Dest, int32 p_Quantity)
{
	Server_UnEquipItem(p_Src, p_Dest, p_Quantity);
}

void ANPlayerState::Request_DropItem(FItemMoveRequest p_Src, int32 p_Quantity)
{
	Server_DropItem(p_Src, p_Quantity);
}

void ANPlayerState::Server_UnEquipItem_Implementation(FItemMoveRequest p_Src, FItemMoveRequest p_Dest, int32 p_Quantity)
{
	UE_LOG(LogTemp, Log,
		TEXT("[PS]Server_UnEquipItem: SrcType=%d SrcIndex=%d DestType=%d DestIndex=%d Quantity=%d"),
		p_Src.InvenRef ? static_cast<int32>(p_Src.InvenRef->InvenType) : -1,
		p_Src.Index,
		p_Dest.InvenRef ? static_cast<int32>(p_Dest.InvenRef->InvenType) : -1,
		p_Dest.Index,
		p_Quantity);

	if (!HasAuthority())
	{
		return;
	}

	if (!ValidateMoveRequests(p_Src, p_Dest))
	{
		return;
	}

	if (p_Src.IsSameSlot(p_Dest))
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	UInventoryRuleSubsystem* RuleSys = GI->GetSubsystem<UInventoryRuleSubsystem>();
	if (!RuleSys) return;

	if (WillEquipmentMoveExceedInventoryCapacity(p_Src, p_Dest))
	{
		RuleSys->PrintLogMoveResult(EItemMoveResult::InventoryCapacityExceeded);
		NotifyInventoryActionMessage(EItemMoveResult::InventoryCapacityExceeded);
		SyncOwnedInventories();
		return;
	}

	const EItemMoveResult Result = RuleSys->UnEquipItem(p_Src, p_Dest, p_Quantity);
	RuleSys->PrintLogMoveResult(Result);
	NotifyInventoryActionMessage(Result);

	if (Result == EItemMoveResult::Success)
	{
		HandleEquipmentStateChanged();
	}

	SyncOwnedInventories();
}

void ANPlayerState::Server_DropItem_Implementation(FItemMoveRequest p_Src, int32 p_Quantity)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!p_Src.IsValidRequest() || !IsOwnedOrOpenedInventory(p_Src.InvenRef))
	{
		return;
	}

	if (p_Src.InvenRef != Inventory && p_Src.InvenRef != Equipment)
	{
		return;
	}

	if (!p_Src.InvenRef->IsValidSlotIndex(p_Src.Index))
	{
		return;
	}

	FItemSlot& SourceSlot = p_Src.InvenRef->Slots[p_Src.Index];
	if (SourceSlot.IsEmpty())
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return;
	}

	UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys)
	{
		return;
	}

	const UNItemDefinition* ItemDef = ItemDefSys->FindItemDefinition(SourceSlot.GetDefId());
	if (!ItemDef)
	{
		return;
	}

	APlayerController* OwningPC = GetPlayerController();
	APlayerCharacter* OwnerCharacter = OwningPC ? Cast<APlayerCharacter>(OwningPC->GetPawn()) : nullptr;
	if (!OwnerCharacter || !GetWorld())
	{
		return;
	}

	const int32 DropQuantity = p_Quantity <= 0
		? SourceSlot.GetQuantity()
		: FMath::Min(SourceSlot.GetQuantity(), p_Quantity);
	if (DropQuantity <= 0)
	{
		return;
	}

	FVector ForwardVector = OwnerCharacter->GetActorForwardVector().GetSafeNormal2D();
	if (ForwardVector.IsNearlyZero())
	{
		ForwardVector = FVector::ForwardVector;
	}

	const FVector SpawnLocation = OwnerCharacter->GetActorLocation() + ForwardVector * 120.f + FVector(0.f, 0.f, 30.f);
	const FRotator SpawnRotation = OwnerCharacter->GetActorRotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = OwnerCharacter;
	SpawnParams.Instigator = OwnerCharacter;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	// BP가 지정되어 있으면 그 클래스를, 없으면 C++ 기본 클래스를 사용한다.
	UClass* WorldItemClassToSpawn =
		DroppedWorldItemClass ? DroppedWorldItemClass.Get() : ANWorldItem::StaticClass();

	ANWorldItem* DroppedItem = GetWorld()->SpawnActor<ANWorldItem>(
		WorldItemClassToSpawn,
		SpawnLocation,
		SpawnRotation,
		SpawnParams);
	if (!DroppedItem)
	{
		return;
	}

	FItemInstance DroppedItemInstance = SourceSlot.Item;
	DroppedItemInstance.Quantity = DropQuantity;
	DroppedItem->InitItemInstance(DroppedItemInstance, const_cast<UNItemDefinition*>(ItemDef));

	p_Src.InvenRef->RemoveItemBySlot(p_Src.Index, DropQuantity);
	HandleEquipmentStateChanged();
	SyncOwnedInventories();
}

bool ANPlayerState::CheckCanAddItemToInven(FName p_DefId, int32 p_Quant)
{
	return Inventory ? Inventory->CheckCanAddItem(p_DefId, p_Quant) : false;
}

void ANPlayerState::Request_OpenItemBox(UNInventoryComponent* p_ItemBoxinven)
{
	Server_OpenItemBox(p_ItemBoxinven);
}

void ANPlayerState::Server_OpenItemBox_Implementation(UNInventoryComponent* p_ItemBoxinven)
{
	ItemBox = p_ItemBoxinven;
	Client_OpenItemBox(p_ItemBoxinven);
	SyncItemBoxToClient();
}

void ANPlayerState::Client_OpenItemBox_Implementation(UNInventoryComponent* p_ItemBoxinven)
{
	ItemBox = p_ItemBoxinven;

	ANPlayerController* PC = Cast<ANPlayerController>(GetPlayerController());
	if (!PC) return;

	PC->OnBindItemBoxComp.Broadcast(ItemBox);
	PC->OpenPlayerInvenWithItemBox();
}

void ANPlayerState::Client_UpdateItemBox_Implementation(const TArray<FItemSlot>& Slots)
{
	if (!ItemBox)
	{
		return;
	}

	Client_SyncItemToItemBox(Slots, ItemBox->SlotCount);
}

void ANPlayerState::Client_StartItemBoxSlotGenerate_Implementation(float GenRate, int32 SlotIndex)
{
	ANPlayerController* PC = Cast<ANPlayerController>(GetPlayerController());
	if (!PC)
	{
		return;
	}

	PC->StartGen(GenRate, SlotIndex);
}

void ANPlayerState::GetLocalPlayerDataFromCoopGSS()
{
	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	UNCoopSubsystem* CS = GI->GetSubsystem<UNCoopSubsystem>();
	if (!CS) return;
}

void ANPlayerState::OnRep_PlayerKey()
{
}

void ANPlayerState::OnRep_PlayerData()
{
	OnUpdatePlayerName.ExecuteIfBound(ProfileData.DisplayName);

	UGameInstance* GI = GetGameInstance();
	if (!GI) return;
}

void ANPlayerState::OnRep_QuickSlotInventoryIndices()
{
	EnsureQuickSlotArrayInitialized();
	EnsureQuickSlotItemIdArrayInitialized();
	BroadcastQuickSlotChanged();
}

void ANPlayerState::OnRep_QuickSlotItemIds()
{
	EnsureQuickSlotArrayInitialized();
	EnsureQuickSlotItemIdArrayInitialized();
	BroadcastQuickSlotChanged();
}

void ANPlayerState::OnUpdateInvenByCache(const FString p_PlayerId)
{
}

void ANPlayerState::HandleSaveFinished(const FString& InPlayerId, bool bSuccess)
{
	if (InPlayerId != GetLocalPlayerId())
	{
		return;
	}

	NotifyTravelSaveFinished(bSuccess);
}

void ANPlayerState::HandleLoadFinished(const FString& InPlayerId, bool bSuccess)
{
	if (InPlayerId != GetLocalPlayerId())
	{
		return;
	}

	bProfileLoadRequested = false;
	NotifyTravelLoadFinished(bSuccess);
}

void ANPlayerState::NotifyTravelSaveFinished(bool bSuccess)
{
	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return;
	}

	UNTravelSaveSubsystem* TravelSys = GI->GetSubsystem<UNTravelSaveSubsystem>();
	if (!TravelSys)
	{
		return;
	}

	TravelSys->NotifyPlayerSaveFinished(GetLocalPlayerId(), bSuccess);
}

void ANPlayerState::NotifyTravelLoadFinished(bool bSuccess)
{
	bPlayerDataLoaded = bSuccess;
	if (!bSuccess)
	{
		bProfileLoadRequested = false;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return;
	}

	UNTravelSaveSubsystem* TravelSys = GI->GetSubsystem<UNTravelSaveSubsystem>();
	if (!TravelSys)
	{
		return;
	}

	TravelSys->NotifyPlayerLoadFinished(GetLocalPlayerId(), bSuccess);
}

UNSaveGame_Profile* ANPlayerState::BuildProfileSaveData() const
{
	UNSaveGame_Profile* Save = Cast<UNSaveGame_Profile>(
		UGameplayStatics::CreateSaveGameObject(UNSaveGame_Profile::StaticClass()));
	if (!Save)
	{
		return nullptr;
	}

	Save->PlayerID = GetLocalPlayerId();
	Save->PlayerDisplayName = ProfileData.DisplayName;

	if (Inventory)
	{
		Save->InvenSlots = Inventory->Slots;
		Save->InvenSlotCount = Inventory->SlotCount;
	}

	if (Equipment)
	{
		Save->EquipSlots = Equipment->Slots;
	}

	if (HideoutStash)
	{
		Save->StashSlots = HideoutStash->Slots;
		Save->StashSlotCount = HideoutStash->SlotCount;
	}

	Save->QuickSlotItemIds = QuickSlotItemIds;
	Save->QuickSlotInventoryIndices.Init(INDEX_NONE, 4);
	for (int32 QuickSlotIndex = 0; QuickSlotIndex < Save->QuickSlotInventoryIndices.Num(); ++QuickSlotIndex)
	{
		Save->QuickSlotInventoryIndices[QuickSlotIndex] = FindInventorySlotIndexByQuickSlot(QuickSlotIndex);
	}

	if (HasAuthority())
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UQuestManagementSubsystem* QuestSubsystem = GI->GetSubsystem<UQuestManagementSubsystem>())
			{
				APlayerState* QuestOwnerPlayerState = QuestSubsystem->GetQuestOwnerPlayerState();
				APlayerState* MutableThisPlayerState = const_cast<ANPlayerState*>(this);
				if (QuestOwnerPlayerState == MutableThisPlayerState)
				{
					TArray<UNQuestProgress*> PlayerQuests;
					QuestSubsystem->GetPlayerQuests(MutableThisPlayerState, PlayerQuests);

					for (UNQuestProgress* Progress : PlayerQuests)
					{
						if (!IsValid(Progress) || Progress->QuestId.IsNone())
						{
							continue;
						}

						FQuestProgressSyncData SyncData;
						if (QuestSubsystem->BuildQuestSyncData(MutableThisPlayerState, Progress->QuestId, SyncData))
						{
							Save->SavedQuestProgresses.Add(MoveTemp(SyncData));
						}
					}
				}
			}
		}
	}

	if (AController* OwningController = GetOwningController())
	{
		if (APlayerCharacter* PlayerChr = Cast<APlayerCharacter>(OwningController->GetPawn()))
		{
			PlayerChr->AppendPersistentStatsToSave(*Save);
		}
	}

	return Save;
}

void ANPlayerState::ApplyProfileSaveData(const UNSaveGame_Profile* SaveData)
{
	if (!Inventory || !Equipment || !HideoutStash)
	{
		return;
	}

	if (SaveData)
	{
		Inventory->InitializeSlot(SaveData->InvenSlotCount, ENSlotType::Inventory);
		Inventory->Slots = SaveData->InvenSlots;

		Equipment->InitializeSlot(ENSlotType::Equipment);
		Equipment->Slots = SaveData->EquipSlots;

		HideoutStash->InitializeSlot(FMath::Max(1, SaveData->StashSlotCount), ENSlotType::Stash);
		HideoutStash->Slots = SaveData->StashSlots;

		QuickSlotInventoryIndices = SaveData->QuickSlotInventoryIndices;
		EnsureQuickSlotArrayInitialized();
		QuickSlotItemIds = SaveData->QuickSlotItemIds;
		EnsureQuickSlotItemIdArrayInitialized();
		if (SaveData->QuickSlotItemIds.Num() == 0)
		{
			for (int32 QuickSlotIndex = 0; QuickSlotIndex < QuickSlotInventoryIndices.Num(); ++QuickSlotIndex)
			{
				const int32 LegacyInventoryIndex = SaveData->QuickSlotInventoryIndices.IsValidIndex(QuickSlotIndex)
					? SaveData->QuickSlotInventoryIndices[QuickSlotIndex]
					: INDEX_NONE;
				if (Inventory && Inventory->IsValidSlotIndex(LegacyInventoryIndex))
				{
					QuickSlotInventoryIndices[QuickSlotIndex] = LegacyInventoryIndex;
					QuickSlotItemIds[QuickSlotIndex] = Inventory->Slots[LegacyInventoryIndex].GetDefId();
				}
				else
				{
					QuickSlotInventoryIndices[QuickSlotIndex] = INDEX_NONE;
					QuickSlotItemIds[QuickSlotIndex] = NAME_None;
				}
			}
		}
		else
		{
			for (int32 QuickSlotIndex = 0; QuickSlotIndex < QuickSlotInventoryIndices.Num(); ++QuickSlotIndex)
			{
				QuickSlotInventoryIndices[QuickSlotIndex] = FindInventorySlotIndexByQuickSlot(QuickSlotIndex);
			}
		}
		PendingSavedQuestProgresses = SaveData->SavedQuestProgresses;
		bQuestRestoreRequested = false;
		bQuestRestoreCompleted = PendingSavedQuestProgresses.Num() == 0;

		if (!SaveData->PlayerDisplayName.IsEmpty())
		{
			ProfileData.DisplayName = SaveData->PlayerDisplayName;
		}

		BroadcastQuickSlotChanged();
		return;
	}

	Inventory->InitializeSlot(ENSlotType::Inventory);
	Equipment->InitializeSlot(ENSlotType::Equipment);
	HideoutStash->InitializeSlot(HideoutStash->SlotCount, ENSlotType::Stash);
	EnsureQuickSlotArrayInitialized();
	EnsureQuickSlotItemIdArrayInitialized();
	PendingSavedQuestProgresses.Reset();
	bQuestRestoreRequested = false;
	bQuestRestoreCompleted = false;
	BroadcastQuickSlotChanged();
}

FEquipmentSummary ANPlayerState::BuildEquipmentSummary() const
{
	FEquipmentSummary Summary;

	if (!Equipment)
	{
		return Summary;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return Summary;
	}

	UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys)
	{
		return Summary;
	}

	Summary.WeaponIdsBySlot.Init(NAME_None, Equipment->SlotCount);

	for (int32 SlotIndex = 0; SlotIndex < Equipment->Slots.Num(); ++SlotIndex)
	{
		const FItemSlot& EquipItemSlot = Equipment->Slots[SlotIndex];

		if (EquipItemSlot.IsEmpty())
		{
			continue;
		}

		const FName DefId = EquipItemSlot.GetDefId();
		if (DefId.IsNone())
		{
			continue;
		}

		const UNItemDefinition* ItemDef = ItemDefSys->FindItemDefinition(DefId);
		if (!ItemDef)
		{
			continue;
		}

		if (EquipItemSlot.GetEquipType() == ENEquipType::Weapon)
		{
			// 무기 슬롯 요약은 FItemSlot 내부 인덱스가 아니라 실제 장비 배열 인덱스를 사용한다.
			if (Summary.WeaponIdsBySlot.IsValidIndex(SlotIndex))
			{
				Summary.WeaponIdsBySlot[SlotIndex] = DefId;
			}
		}

		for (const FEquipmentEffectEntry& Effect : ItemDef->EquipEffects)
		{
			if (!Effect.IsValid())
			{
				continue;
			}

			Summary.Effects.Add(Effect);
			AccumulateEquipmentEffect(Summary, Effect);
		}
	}

	return Summary;
}

void ANPlayerState::HandleEquipmentStateChanged()
{
	// 현재 장착 슬롯 기준으로 장비 효과 캐시를 다시 만든다.
	CachedEquipmentSummary = BuildEquipmentSummary();
	ApplyBackpackInventoryCapacity();

	if (HasAuthority())
	{
		if (AController* OwningController = GetOwningController())
		{
			if (APlayerCharacter* PlayerChr = Cast<APlayerCharacter>(OwningController->GetPawn()))
			{
				// 계산된 장비 효과를 실제 캐릭터 스탯에 반영하는 지점이다.
				PlayerChr->ApplyEquipmentStatSummary(CachedEquipmentSummary);
				// 장비 슬롯에서 현재 들고 있는 무기가 빠졌는지도 여기서 함께 정리한다.
				PlayerChr->RefreshWeaponEquipStateFromEquipment();
			}
		}
	}

	OnEquipmentSummaryChanged.Broadcast(CachedEquipmentSummary);
}

void ANPlayerState::AccumulateEquipmentEffect(FEquipmentSummary& Summary, const FEquipmentEffectEntry& Effect) const
{
	switch (Effect.Operation)
	{
	case EEquipmentEffectOp::Add:
		Summary.AdditiveValues.FindOrAdd(Effect.EffectTag) += Effect.Magnitude;
		break;

	case EEquipmentEffectOp::Multiply:
	{
		float& Value = Summary.Multipliers.FindOrAdd(Effect.EffectTag);
		if (FMath::IsNearlyZero(Value))
		{
			Value = 1.f;
		}
		Value *= Effect.Magnitude;
		break;
	}

	case EEquipmentEffectOp::Override:
		Summary.OverrideValues.FindOrAdd(Effect.EffectTag) = Effect.Magnitude;
		break;

	case EEquipmentEffectOp::Enable:
		Summary.EnabledFlags.Add(Effect.EffectTag);
		break;

	default:
		break;
	}
}

int32 ANPlayerState::GetInventorySlotBonusForItemDef(FName ItemDefId) const
{
	if (ItemDefId.IsNone())
	{
		return 0;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return 0;
	}

	const UItemDefinitionSubsystem* ItemDefSys = GI->GetSubsystem<UItemDefinitionSubsystem>();
	if (!ItemDefSys)
	{
		return 0;
	}

	const UNItemDefinition* ItemDef = ItemDefSys->FindItemDefinition(ItemDefId);
	if (!ItemDef)
	{
		return 0;
	}

	const FGameplayTag SlotBonusTag = FGameplayTag::RequestGameplayTag(TEXT("Effect.Inventory.SlotBonus"), false);
	if (!SlotBonusTag.IsValid())
	{
		return 0;
	}

	int32 SlotBonus = 0;
	for (const FEquipmentEffectEntry& Effect : ItemDef->EquipEffects)
	{
		if (Effect.Operation == EEquipmentEffectOp::Add && Effect.EffectTag == SlotBonusTag)
		{
			SlotBonus += FMath::RoundToInt(Effect.Magnitude);
		}
	}

	return SlotBonus;
}

int32 ANPlayerState::GetProjectedInventorySlotCountAfterEquipmentMove(const FItemMoveRequest& Src, const FItemMoveRequest& Dest, bool& bOutCanProject) const
{
	bOutCanProject = false;

	if (!Equipment)
	{
		return GetDesiredInventorySlotCountFromEquipment();
	}

	const bool bTouchesEquipment = Src.InvenRef == Equipment || Dest.InvenRef == Equipment;
	if (!bTouchesEquipment)
	{
		return GetDesiredInventorySlotCountFromEquipment();
	}

	if (!Src.InvenRef || !Dest.InvenRef)
	{
		return GetDesiredInventorySlotCountFromEquipment();
	}

	if (!Src.InvenRef->Slots.IsValidIndex(Src.Index) || !Dest.InvenRef->Slots.IsValidIndex(Dest.Index))
	{
		return GetDesiredInventorySlotCountFromEquipment();
	}

	int32 CurrentSlotBonus = GetDesiredInventorySlotCountFromEquipment() - BaseInventorySlotCount;
	int32 ProjectedSlotBonus = CurrentSlotBonus;

	const FItemSlot& SrcSlot = Src.InvenRef->Slots[Src.Index];
	const FItemSlot& DestSlot = Dest.InvenRef->Slots[Dest.Index];

	if (Src.InvenRef == Equipment)
	{
		ProjectedSlotBonus -= GetInventorySlotBonusForItemDef(SrcSlot.GetDefId());
	}

	if (Dest.InvenRef == Equipment)
	{
		ProjectedSlotBonus += GetInventorySlotBonusForItemDef(SrcSlot.GetDefId());

		if (!DestSlot.IsEmpty())
		{
			ProjectedSlotBonus -= GetInventorySlotBonusForItemDef(DestSlot.GetDefId());
		}
	}
	else if (Dest.InvenRef == Inventory && !DestSlot.IsEmpty() && Src.InvenRef == Equipment)
	{
		ProjectedSlotBonus += GetInventorySlotBonusForItemDef(DestSlot.GetDefId());
	}

	bOutCanProject = true;
	return FMath::Max(1, BaseInventorySlotCount + ProjectedSlotBonus);
}

bool ANPlayerState::WillEquipmentMoveExceedInventoryCapacity(const FItemMoveRequest& Src, const FItemMoveRequest& Dest, TArray<FItemSlot>* OutSortedSlots) const
{
	if (!Inventory)
	{
		return false;
	}

	bool bCanProject = false;
	const int32 ProjectedSlotCount = GetProjectedInventorySlotCountAfterEquipmentMove(Src, Dest, bCanProject);
	if (!bCanProject)
	{
		return false;
	}

	TArray<FItemSlot> ProjectedInventorySlots = Inventory->Slots;
	if (!ProjectedInventorySlots.IsValidIndex(Src.Index) && Src.InvenRef == Inventory)
	{
		return false;
	}

	if (!ProjectedInventorySlots.IsValidIndex(Dest.Index) && Dest.InvenRef == Inventory)
	{
		return false;
	}

	FItemInstance SourceItem;
	FItemInstance DestItem;

	if (Src.InvenRef && Src.InvenRef->Slots.IsValidIndex(Src.Index))
	{
		SourceItem = Src.InvenRef->Slots[Src.Index].Item;
	}

	if (Dest.InvenRef && Dest.InvenRef->Slots.IsValidIndex(Dest.Index))
	{
		DestItem = Dest.InvenRef->Slots[Dest.Index].Item;
	}

	const bool bDestEmpty = !DestItem.IsValid();
	if (Src.InvenRef == Inventory)
	{
		if (bDestEmpty)
		{
			ProjectedInventorySlots[Src.Index].Clear();
		}
		else
		{
			ProjectedInventorySlots[Src.Index].SetItem(DestItem);
		}
	}

	if (Dest.InvenRef == Inventory)
	{
		ProjectedInventorySlots[Dest.Index].SetItem(SourceItem);
	}

	TArray<FItemSlot> SortedProjectedSlots;
	const bool bCanFitAfterSort = Inventory->CanSortSlotsFitWithinSlotCount(ProjectedInventorySlots, ProjectedSlotCount, &SortedProjectedSlots);
	if (OutSortedSlots)
	{
		*OutSortedSlots = MoveTemp(SortedProjectedSlots);
	}

	return !bCanFitAfterSort;
}

bool ANPlayerState::WouldEquipmentMoveDuplicateWeaponType(const FItemMoveRequest& Src, const FItemMoveRequest& Dest) const
{
	if (!Equipment || Dest.InvenRef != Equipment)
	{
		return false;
	}

	if (!Src.IsValidRequest() || !Dest.IsValidRequest())
	{
		return false;
	}

	if (!Src.InvenRef->Slots.IsValidIndex(Src.Index) || !Dest.InvenRef->Slots.IsValidIndex(Dest.Index))
	{
		return false;
	}

	const FItemSlot& DestSlot = Dest.InvenRef->Slots[Dest.Index];
	if (DestSlot.GetEquipType() != ENEquipType::Weapon)
	{
		return false;
	}

	const FItemSlot& SrcSlot = Src.InvenRef->Slots[Src.Index];
	if (SrcSlot.IsEmpty() || GetWeaponTypeFromEquipmentItemId(SrcSlot.GetDefId()) == EWeaponType::None)
	{
		return false;
	}

	TArray<FName> ProjectedWeaponIds;
	ProjectedWeaponIds.Init(NAME_None, Equipment->Slots.Num());
	for (int32 SlotIndex = 0; SlotIndex < Equipment->Slots.Num(); ++SlotIndex)
	{
		const FItemSlot& EquipmentSlot = Equipment->Slots[SlotIndex];
		if (EquipmentSlot.GetEquipType() == ENEquipType::Weapon && !EquipmentSlot.IsEmpty())
		{
			ProjectedWeaponIds[SlotIndex] = EquipmentSlot.GetDefId();
		}
	}

	if (Src.InvenRef == Equipment && ProjectedWeaponIds.IsValidIndex(Src.Index))
	{
		ProjectedWeaponIds[Src.Index] = DestSlot.IsEmpty() ? NAME_None : DestSlot.GetDefId();
	}

	if (ProjectedWeaponIds.IsValidIndex(Dest.Index))
	{
		ProjectedWeaponIds[Dest.Index] = SrcSlot.GetDefId();
	}

	TSet<uint8> EquippedWeaponTypes;
	for (const FName WeaponId : ProjectedWeaponIds)
	{
		const EWeaponType WeaponType = GetWeaponTypeFromEquipmentItemId(WeaponId);
		if (WeaponType == EWeaponType::None)
		{
			continue;
		}

		const uint8 WeaponTypeValue = static_cast<uint8>(WeaponType);
		if (EquippedWeaponTypes.Contains(WeaponTypeValue))
		{
			return true;
		}

		EquippedWeaponTypes.Add(WeaponTypeValue);
	}

	return false;
}

int32 ANPlayerState::GetDesiredInventorySlotCountFromEquipment() const
{
	const FGameplayTag SlotBonusTag = FGameplayTag::RequestGameplayTag(TEXT("Effect.Inventory.SlotBonus"), false);
	const int32 SlotBonus = SlotBonusTag.IsValid()
		? FMath::RoundToInt(CachedEquipmentSummary.AdditiveValues.FindRef(SlotBonusTag))
		: 0;

	return FMath::Max(1, BaseInventorySlotCount + SlotBonus);
}

void ANPlayerState::ApplyBackpackInventoryCapacity()
{
	if (!Inventory)
	{
		return;
	}

	const int32 DesiredSlotCount = GetDesiredInventorySlotCountFromEquipment();
	if (Inventory->SlotCount == DesiredSlotCount)
	{
		return;
	}

	int32 HighestOccupiedIndex = INDEX_NONE;
	for (int32 Index = Inventory->Slots.Num() - 1; Index >= 0; --Index)
	{
		if (!Inventory->Slots[Index].IsEmpty())
		{
			HighestOccupiedIndex = Index;
			break;
		}
	}

	if (DesiredSlotCount > Inventory->SlotCount)
	{
		Inventory->ResizeInventoryPreserveItems(DesiredSlotCount);
		return;
	}

	const bool bCanShrinkWithoutReordering = HighestOccupiedIndex < DesiredSlotCount;
	if (bCanShrinkWithoutReordering)
	{
		Inventory->ResizeInventoryPreserveItems(DesiredSlotCount);
		return;
	}

	UE_LOG(LogTemp, Log,
		TEXT("[PS]ApplyBackpackInventoryCapacity: Shrink requires sorting. CurrentSlotCount=%d DesiredSlotCount=%d HighestOccupiedIndex=%d"),
		Inventory->SlotCount,
		DesiredSlotCount,
		HighestOccupiedIndex);

	Inventory->SortInventoryContents(DesiredSlotCount);
}

void ANPlayerState::SyncOwnedInventories()
{
	if (Inventory)
	{
		Client_SyncItemToInven(Inventory->Slots, Inventory->SlotCount);
	}

	if (Equipment)
	{
		Client_SyncItemToEquip(Equipment->Slots, Equipment->SlotCount);
	}

	if (HideoutStash)
	{
		Client_SyncItemToStash(HideoutStash->Slots, HideoutStash->SlotCount);
	}

	SyncItemBoxToClient();
}

void ANPlayerState::SyncInventoryToClient(UNInventoryComponent* TargetInventory)
{
	if (!TargetInventory)
	{
		return;
	}

	if (TargetInventory == Inventory)
	{
		Client_SyncItemToInven(Inventory->Slots, Inventory->SlotCount);
		return;
	}

	if (TargetInventory == Equipment)
	{
		Client_SyncItemToEquip(Equipment->Slots, Equipment->SlotCount);
		return;
	}

	if (TargetInventory == HideoutStash)
	{
		Client_SyncItemToStash(HideoutStash->Slots, HideoutStash->SlotCount);
		return;
	}

	if (TargetInventory == ItemBox)
	{
		SyncItemBoxToClient();
	}
}

void ANPlayerState::SyncItemBoxToClient()
{
	if (ItemBox)
	{
		Client_SyncItemToItemBox(ItemBox->Slots, ItemBox->SlotCount);
	}
}

void ANPlayerState::BroadcastQuickSlotChanged()
{
	EnsureQuickSlotArrayInitialized();
	EnsureQuickSlotItemIdArrayInitialized();

	TArray<int32> ResolvedQuickSlotIndices;
	ResolvedQuickSlotIndices.Init(INDEX_NONE, QuickSlotInventoryIndices.Num());
	for (int32 QuickSlotIndex = 0; QuickSlotIndex < ResolvedQuickSlotIndices.Num(); ++QuickSlotIndex)
	{
		ResolvedQuickSlotIndices[QuickSlotIndex] = FindInventorySlotIndexByQuickSlot(QuickSlotIndex);
	}

	OnQuickSlotChanged.Broadcast(ResolvedQuickSlotIndices);
}

void ANPlayerState::EnsureQuickSlotArrayInitialized()
{
	if (QuickSlotInventoryIndices.Num() != 4)
	{
		QuickSlotInventoryIndices.Init(INDEX_NONE, 4);
		return;
	}

	for (int32& QuickSlotInventoryIndex : QuickSlotInventoryIndices)
	{
		if (QuickSlotInventoryIndex < INDEX_NONE)
		{
			QuickSlotInventoryIndex = INDEX_NONE;
		}
	}
}

void ANPlayerState::EnsureQuickSlotItemIdArrayInitialized()
{
	if (QuickSlotItemIds.Num() != 4)
	{
		QuickSlotItemIds.Init(NAME_None, 4);
	}
}

void ANPlayerState::SetQuickSlotInventoryIndexInternal(int32 QuickSlotIndex, int32 InventorySlotIndex)
{
	EnsureQuickSlotArrayInitialized();
	EnsureQuickSlotItemIdArrayInitialized();
	if (!QuickSlotInventoryIndices.IsValidIndex(QuickSlotIndex))
	{
		return;
	}

	QuickSlotInventoryIndices[QuickSlotIndex] = InventorySlotIndex;
	QuickSlotItemIds[QuickSlotIndex] = NAME_None;

	if (InventorySlotIndex != INDEX_NONE && Inventory && Inventory->IsValidSlotIndex(InventorySlotIndex))
	{
		QuickSlotItemIds[QuickSlotIndex] = Inventory->Slots[InventorySlotIndex].GetDefId();
	}

	BroadcastQuickSlotChanged();
}

int32 ANPlayerState::FindInventorySlotIndexByQuickSlot(int32 QuickSlotIndex) const
{
	if (!Inventory || !QuickSlotInventoryIndices.IsValidIndex(QuickSlotIndex))
	{
		return INDEX_NONE;
	}

	if (QuickSlotItemIds.IsValidIndex(QuickSlotIndex) && !QuickSlotItemIds[QuickSlotIndex].IsNone())
	{
		return Inventory->FindFirstSlotByDefId(QuickSlotItemIds[QuickSlotIndex]);
	}

	const int32 InventoryIndex = QuickSlotInventoryIndices[QuickSlotIndex];
	if (!Inventory->IsValidSlotIndex(InventoryIndex))
	{
		return INDEX_NONE;
	}

	return InventoryIndex;
}

FName ANPlayerState::FindItemIdByQuickSlot(int32 QuickSlotIndex) const
{
	if (QuickSlotItemIds.IsValidIndex(QuickSlotIndex))
	{
		return QuickSlotItemIds[QuickSlotIndex];
	}

	if (Inventory && QuickSlotInventoryIndices.IsValidIndex(QuickSlotIndex))
	{
		const int32 InventoryIndex = QuickSlotInventoryIndices[QuickSlotIndex];
		if (Inventory->IsValidSlotIndex(InventoryIndex))
		{
			return Inventory->Slots[InventoryIndex].GetDefId();
		}
	}

	return NAME_None;
}

void ANPlayerState::ConfirmCollectedItem(FName ItemId, int32 Quantity)
{
	if (!HasAuthority() || ItemId.IsNone() || Quantity <= 0)
	{
		return;
	}

	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return;
	}

	if (UQuestManagementSubsystem* QuestSubsystem = GI->GetSubsystem<UQuestManagementSubsystem>())
	{
		UE_LOG(LogTemp, Log,
			TEXT("[PS]ConfirmCollectedItem: Player=%s ItemId=%s Quantity=%d"),
			*GetLocalPlayerId(),
			*ItemId.ToString(),
			Quantity);
		QuestSubsystem->HandleCollect(this, ItemId, Quantity);
	}
}

void ANPlayerState::ConfirmCollectedInventoryDelta(FName ItemId, int32 PreviousQuantity)
{
	if (!Inventory || ItemId.IsNone())
	{
		return;
	}

	const int32 CurrentQuantity = Inventory->GetTotalItemQuantityById(ItemId);
	const int32 AddedQuantity = FMath::Max(0, CurrentQuantity - PreviousQuantity);
	ConfirmCollectedItem(ItemId, AddedQuantity);
}

void ANPlayerState::ConfirmCollectedMove(const FItemMoveRequest& Src, const FItemMoveRequest& Dest, int32 RequestedQuantity, EItemMoveResult Result, const FItemSlot& SrcBefore, const FItemSlot& DestBefore)
{
	if (Result != EItemMoveResult::Success || !ShouldConfirmCollectedMove(Src, Dest))
	{
		return;
	}

	if (SrcBefore.IsEmpty() || !Dest.InvenRef || !Dest.InvenRef->IsValidSlotIndex(Dest.Index))
	{
		return;
	}

	const FItemSlot& DestAfter = Dest.InvenRef->Slots[Dest.Index];
	if (DestAfter.IsEmpty() || DestAfter.GetDefId() != SrcBefore.GetDefId())
	{
		return;
	}

	int32 ConfirmedQuantity = 0;
	if (!DestBefore.IsEmpty() && DestBefore.GetDefId() == SrcBefore.GetDefId())
	{
		ConfirmedQuantity = FMath::Max(0, DestAfter.GetQuantity() - DestBefore.GetQuantity());
	}
	else
	{
		const int32 RequestedMoveQuantity = RequestedQuantity <= 0
			? SrcBefore.GetQuantity()
			: FMath::Min(SrcBefore.GetQuantity(), RequestedQuantity);
		ConfirmedQuantity = FMath::Max(0, RequestedMoveQuantity);
	}

	ConfirmCollectedItem(SrcBefore.GetDefId(), ConfirmedQuantity);
}

bool ANPlayerState::ShouldConfirmCollectedMove(const FItemMoveRequest& Src, const FItemMoveRequest& Dest) const
{
	if (!Dest.InvenRef || Dest.InvenRef != Inventory)
	{
		return false;
	}

	if (!Src.InvenRef)
	{
		return false;
	}

	if (Src.InvenRef == Inventory || Src.InvenRef == Equipment || Src.InvenRef == HideoutStash)
	{
		return false;
	}

	return true;
}

bool ANPlayerState::ValidateMoveRequests(const FItemMoveRequest& Src, const FItemMoveRequest& Dest) const
{
	if (!Src.IsValidRequest() || !Dest.IsValidRequest())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[PS]ValidateMoveRequests: Invalid request. SrcRef=%s SrcIndex=%d DestRef=%s DestIndex=%d"),
			*GetNameSafe(Src.InvenRef),
			Src.Index,
			*GetNameSafe(Dest.InvenRef),
			Dest.Index);
		return false;
	}

	if (!IsOwnedOrOpenedInventory(Src.InvenRef))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[PS]ValidateMoveRequests: Source inventory is not owned/opened. SrcRef=%s Owner=%s"),
			*GetNameSafe(Src.InvenRef),
			*GetNameSafe(Src.InvenRef ? Src.InvenRef->GetOwner() : nullptr));
		return false;
	}

	if (!IsOwnedOrOpenedInventory(Dest.InvenRef))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[PS]ValidateMoveRequests: Dest inventory is not owned/opened. DestRef=%s Owner=%s"),
			*GetNameSafe(Dest.InvenRef),
			*GetNameSafe(Dest.InvenRef ? Dest.InvenRef->GetOwner() : nullptr));
		return false;
	}

	if (!Src.InvenRef->IsValidSlotIndex(Src.Index))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[PS]ValidateMoveRequests: Invalid source slot. Inventory=%s Type=%d Index=%d SlotCount=%d SlotsNum=%d"),
			*GetNameSafe(Src.InvenRef),
			static_cast<int32>(Src.InvenRef->InvenType),
			Src.Index,
			Src.InvenRef->SlotCount,
			Src.InvenRef->Slots.Num());
		return false;
	}

	if (!Dest.InvenRef->IsValidSlotIndex(Dest.Index))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[PS]ValidateMoveRequests: Invalid dest slot. Inventory=%s Type=%d Index=%d SlotCount=%d SlotsNum=%d"),
			*GetNameSafe(Dest.InvenRef),
			static_cast<int32>(Dest.InvenRef->InvenType),
			Dest.Index,
			Dest.InvenRef->SlotCount,
			Dest.InvenRef->Slots.Num());
		return false;
	}

	return true;
}

bool ANPlayerState::IsOwnedOrOpenedInventory(const UNInventoryComponent* InventoryRef) const
{
	if (!InventoryRef)
	{
		return false;
	}

	if (InventoryRef == Inventory || InventoryRef == Equipment || InventoryRef == ItemBox)
	{
		return true;
	}

	if (InventoryRef == HideoutStash)
	{
		return IsHideoutPhase();
	}

	return false;
}

FString ANPlayerState::BuildInventoryActionMessage(EItemMoveResult Result) const
{
	switch (Result)
	{
	case EItemMoveResult::DestFull:
		return TEXT("Inventory is full.");
	case EItemMoveResult::InventoryCapacityExceeded:
		return TEXT("Not enough inventory space.");
	case EItemMoveResult::EquipSlotMismatch:
		return TEXT("This item cannot go in that slot.");
	case EItemMoveResult::EmptySource:
		return TEXT("There is no item to move.");
	case EItemMoveResult::InvalidDestIndex:
	case EItemMoveResult::InvalidSrcIndex:
	case EItemMoveResult::InvalidRequest:
		return TEXT("Invalid inventory action.");
	case EItemMoveResult::UnknownError:
		return TEXT("Inventory action failed.");
	default:
		return FString();
	}
}

void ANPlayerState::NotifyInventoryActionMessage(EItemMoveResult Result)
{
	if (Result == EItemMoveResult::Success || Result == EItemMoveResult::None)
	{
		return;
	}

	const FString Message = BuildInventoryActionMessage(Result);
	if (Message.IsEmpty())
	{
		return;
	}

	Client_ShowInventoryActionMessage(Message);
}

void ANPlayerState::Client_ShowInventoryActionMessage_Implementation(const FString& InMessage)
{
	OnInventoryActionMessage.Broadcast(InMessage);
}

bool ANPlayerState::IsHideoutPhase() const
{
	const UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return false;
	}

	const UNCoopSubsystem* CoopSubsystem = GI->GetSubsystem<UNCoopSubsystem>();
	if (!CoopSubsystem)
	{
		return false;
	}

	return CoopSubsystem->GetGamePhase() == ENGamePhase::Hideout;
}
