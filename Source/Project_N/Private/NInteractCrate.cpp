// Fill out your copyright notice in the Description page of Project Settings.


#include "NInteractCrate.h"
#include "Components/BoxComponent.h"
#include "PlayerCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Data/NLootTypes.h"
#include "System/ItemManagementSubsystem.h"
#include "System/ItemDefinitionSubsystem.h"
#include "NPlayerState.h"
#include "PlayerController/NPlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "GameFramework/GameStateBase.h"
// Sets default values
ANInteractCrate::ANInteractCrate()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	CrateMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrateMesh"));
	CrateMesh->SetupAttachment(SceneRoot);

	SkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>("SkeletalMesh");
	SkeletalMesh->SetupAttachment(SceneRoot);

	CrateInventory = CreateDefaultSubobject<UNInventoryComponent>(TEXT("CrateInventory"));

}

//캐릭터 상호작용 시 실행되는 함수
FString ANInteractCrate::GetInteractObjectName() const
{
	if (!CrateDisplayName.IsEmpty())
	{
		return CrateDisplayName.ToString();
	}

	return TEXT("Crate");
}

void ANInteractCrate::OpenCrate(APlayerCharacter* Player)
{

	//인벤토리는 서버에서만 실행되어야 함.
	if (!HasAuthority())
		return;

	//만일 상자가 열려있는 상태라면 return
	if (bCrateOpen)
		return;

	ANPlayerState* PS = Player ? Player->GetPlayerState<ANPlayerState>() : nullptr;
	if (!PS)
	{
		return;
	}

	bCrateOpen = true;

	//상자 열리는 소리 멀티캐스트
	Multicast_PlayOpenSound();

	CurrentUser = Player;

	//상자 인벤토리 ui 열기
	PS->Request_OpenItemBox(CrateInventory);
	SyncCrateInventoryToCurrentUser();
	StartRevealSequence();

	//서버에서도 실행해야 함
	OnRep_CrateOpen();
}

void ANInteractCrate::CloseCrate()
{

	if (!HasAuthority())
		return;

	if (!bCrateOpen)
		return;

	bCrateOpen = false;
	CurrentUser = nullptr;
	PendingRevealSlotIndices.Empty();
	GetWorldTimerManager().ClearTimer(RevealNextSlotTimerHandle);

	//상자 닫히는 소리 멀티캐스트
	Multicast_PlayCloseSound();

	//서버에서도 실행해야 함
	OnRep_CrateOpen();
}

void ANInteractCrate::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANInteractCrate, bCrateOpen);
}

//클라이언트 상자 인벤토리 연동
void ANInteractCrate::Client_OpenCrateInventory_Implementation(APlayerCharacter* Player, const TArray<FItemSlot>& Slots, int32 p_SlotCount)
{

	if (!Player)
		return;

	UE_LOG(LogTemp, Log, TEXT("[Crate] Client_OpenCrateInventory Player: %s"),
		*Player->GetName());


	if (!CrateInventory)
		return;

	CrateInventory->InitializeSlot(p_SlotCount, ENSlotType::ItemBox);

}

//캐릭터 상호작용
void ANInteractCrate::Interact(ACharacter* Player)
{
	Super::Interact(Player);

	if (!bCrateEnabled)
	{
		return;
	}

	APlayerCharacter* MyPlayer = Cast<APlayerCharacter>(Player);
	if (!MyPlayer) return;
	if (!CanInteract(MyPlayer)) return;

	ANPlayerState* PS = Player->GetPlayerState<ANPlayerState>();
	if (!PS || !PS->Inventory) return;

	// 잠금 확인 — 홀드 완료 후 호출되므로 키 있으면 바로 해제
	if (bLocked)
	{
		//인벤토리에 해당 열쇠가 없으면 return
		if (!PS->Inventory->HasItemAtLeast(RequiredKeyID, 1))
		{
			//상자 잠김 소리
			Multicast_PlayLockSound();
			UE_LOG(LogTemp, Warning, TEXT("Crate Locked. Need Key : %s"), *RequiredKeyID.ToString());
			return;
		}
		//상자 잠금 해제 소리
		Multicast_PlayUnLockSound();

		bLocked = false;

		UE_LOG(LogTemp, Warning, TEXT("Crate Unlocked with key"));
	}

	// 상자 열기/닫기
	if (bCrateOpen)
		CloseCrate();
	else
	{
		OpenCrate(MyPlayer);
	}
}

//상자 열리는 소리 멀티캐스트
void ANInteractCrate::Multicast_PlayOpenSound_Implementation()
{
	if (OpenSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			OpenSound,
			GetActorLocation(),
			1.0f,
			1.0f,
			0.0f,
			AttenuationSettings
		);
	}
}

//상자 닫히는 소리 멀티캐스트
void ANInteractCrate::Multicast_PlayCloseSound_Implementation()
{
	if (CloseSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			CloseSound,
			GetActorLocation(),
			1.0f,
			1.0f,
			0.0f,
			AttenuationSettings
		);
	}
}

//상자 잠김 소리 멀티캐스트
void ANInteractCrate::Multicast_PlayLockSound_Implementation()
{
	if (LockSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			LockSound,
			GetActorLocation(),
			1.0f,
			1.0f,
			0.0f,
			AttenuationSettings
		);
	}
}

//상자 잠금 해제 소리 멀티캐스트
void ANInteractCrate::Multicast_PlayUnLockSound_Implementation()
{
	if (UnLockSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			UnLockSound,
			GetActorLocation(),
			1.0f,
			1.0f,
			0.0f,
			AttenuationSettings
		);
	}
}

// Called when the game starts or when spawned
void ANInteractCrate::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		CrateInventory->InitializeSlot(10, ENSlotType::ItemBox);
		GenerateLoot();
		bLootGenerated = true;

		if (bStarterCrate)
		{
			const AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
			const int32 PlayerCount = GS ? GS->PlayerArray.Num() : 1;

			SetCrateEnabled(PlayerCount >= MinPlayerCountToEnable);
		}
	}
}

void ANInteractCrate::OnRep_CrateOpen()
{

	if (bCrateOpen)
	{
		BP_OpenCrate();
	}
	else
	{
		BP_CloseCrate();
	}
}

void ANInteractCrate::StartRevealSequence()
{
	if (!HasAuthority() || !CrateInventory)
	{
		return;
	}

	PendingRevealSlotIndices.Empty();
	GetWorldTimerManager().ClearTimer(RevealNextSlotTimerHandle);

	for (int32 SlotIndex = 0; SlotIndex < CrateInventory->SlotCount; ++SlotIndex)
	{
		if (!CrateInventory->IsValidSlotIndex(SlotIndex))
		{
			continue;
		}

		const FItemSlot& Slot = CrateInventory->Slots[SlotIndex];
		if (Slot.IsEmpty() || Slot.bIdentified)
		{
			continue;
		}

		PendingRevealSlotIndices.Add(SlotIndex);
	}

	if (PendingRevealSlotIndices.Num() > 0)
	{
		ScheduleNextReveal();
	}
}

void ANInteractCrate::ScheduleNextReveal()
{
	if (!HasAuthority() || !bCrateOpen || PendingRevealSlotIndices.Num() <= 0)
	{
		return;
	}

	const int32 NextSlotIndex = PendingRevealSlotIndices[0];
	const float RevealDelay = FMath::Max(0.05f, GetRevealDelayForSlot(NextSlotIndex));

	if (CurrentUser)
	{
		if (ANPlayerState* PS = CurrentUser->GetPlayerState<ANPlayerState>())
		{
			PS->Client_StartItemBoxSlotGenerate(RevealDelay, NextSlotIndex);
		}
	}

	GetWorldTimerManager().SetTimer(
		RevealNextSlotTimerHandle,
		this,
		&ANInteractCrate::RevealNextSlot,
		RevealDelay,
		false);
}

void ANInteractCrate::RevealNextSlot()
{
	if (!HasAuthority() || !bCrateOpen || !CrateInventory)
	{
		return;
	}

	if (PendingRevealSlotIndices.Num() <= 0)
	{
		return;
	}

	const int32 RevealedSlotIndex = PendingRevealSlotIndices[0];
	PendingRevealSlotIndices.RemoveAt(0);

	if (CrateInventory->IsValidSlotIndex(RevealedSlotIndex))
	{
		FItemSlot& Slot = CrateInventory->Slots[RevealedSlotIndex];
		if (!Slot.IsEmpty())
		{
			Slot.bIdentified = true;
		}
	}

	SyncCrateInventoryToCurrentUser();

	if (PendingRevealSlotIndices.Num() > 0)
	{
		ScheduleNextReveal();
	}
}

void ANInteractCrate::SyncCrateInventoryToCurrentUser()
{
	if (!HasAuthority() || !CurrentUser || !CrateInventory)
	{
		return;
	}

	ANPlayerState* PS = CurrentUser->GetPlayerState<ANPlayerState>();
	if (!PS)
	{
		return;
	}

	PS->Client_UpdateItemBox(CrateInventory->Slots);
}

void ANInteractCrate::SetCrateEnabled(bool bEnabled)
{
	bCrateEnabled = bEnabled;

	SetActorHiddenInGame(!bEnabled);
	SetActorEnableCollision(bEnabled);
}

void ANInteractCrate::ConfigureStarterCrate(FName CurrentSpawnTag, int32 PlayerCount)
{
	if (!bStarterCrate)
	{
		return;
	}

	const bool bMatchSpawn = SpawnTag == CurrentSpawnTag;
	const bool bMatchPlayerCount = PlayerCount >= MinPlayerCountToEnable;

	SetCrateEnabled(bMatchSpawn && bMatchPlayerCount);
}

//상자 안의 아이템을 생성하는 함수
void ANInteractCrate::GenerateLoot()
{
	//서버에서만 실행
	if (!HasAuthority())
		return;

	//확정 아이템 상자일땐
	if (bUseFixedLoot)
	{
		for (const FFixedLootEntry& Entry : FixedItems)
		{
			if (!Entry.Item)
				continue;

			//갯수 
			int32 Quantity = FMath::Max(1, Entry.Quantity);

			//상자 인벤토리에 넣음
			CrateInventory->AddItemById(
				Entry.Item->StableId,
				Quantity
			);

			UE_LOG(LogTemp, Warning, TEXT("[FixedLoot] %s x%d"),
				*Entry.Item->StableId.ToString(),
				Quantity);
		}

		if (!bAddRandomLootAfterFixed)
		{
			return;
		}
	}

	//LootTable 체크, 무기상자인지, 구급상자인지,공구상자인지..
	if (!LootTable)
		return;

	//DataTable Row 가져오기
	FLootTableRow* Row = LootTable->FindRow<FLootTableRow>(LootRowName, TEXT(""));

	//에디터 크래시 방지
	if (!Row || Row->PossibleItems.Num() == 0)
		return;

	//생성할 아이템 종류 갯수 지정, MinLootEntryCount 최소,MaxLootEntryCount 최대
	int32 ItemCount = FMath::RandRange(
		Row->MinLootEntryCount,
		Row->MaxLootEntryCount
	);

	//게임 인스턴스 가져오기
	UGameInstance* GI = GetGameInstance();

	if (!GI)
		return;

	//아이템매니저서브시스템 가져오기
	UItemManagementSubsystem* IMS = GI->GetSubsystem<UItemManagementSubsystem>();

	if (!IMS)
		return;

	//아이템 총 검색시간, 여기에 희귀도에 따라 검색시간이 합쳐짐.
	float TotalDelay = 2.f;

	for (int32 i = 0; i < ItemCount; i++)
	{
		// 안전 초기화
		ENItemType Type = Row->PossibleItems[0];

		// 아이템 타입 선택 (가중치 적용)
		if (Row->TypeWeights.Num() == Row->PossibleItems.Num())
		{
			float TotalTypeWeight = 0.f;

			for (float W : Row->TypeWeights)
			{
				TotalTypeWeight += W;
			}

			// 안전 처리
			if (TotalTypeWeight > 0.f)
			{
				float Rand = FMath::FRandRange(0.f, TotalTypeWeight);
				float Acc = 0.f;

				for (int32 j = 0; j < Row->TypeWeights.Num(); j++)
				{
					Acc += Row->TypeWeights[j];

					if (Rand <= Acc)
					{
						Type = Row->PossibleItems[j];
						break;
					}

					// 마지막 안전장치
					if (j == Row->TypeWeights.Num() - 1)
					{
						Type = Row->PossibleItems[j];
					}
				}
			}
		}
		else
		{
			// fallback (기존 방식)
			int32 TypeIndex = FMath::RandRange(0, Row->PossibleItems.Num() - 1);
			Type = Row->PossibleItems[TypeIndex];
		}

		UItemDefinitionSubsystem* IDS = GI->GetSubsystem<UItemDefinitionSubsystem>();

		if (!IDS)
			return;

		//아이템 타입별 후보 가져오기
		TArray<UNItemDefinition*> Candidates =
			IDS->GetItemDifinitionCache(Type);

		//블루프린트에서 해당 레어리티를 넣으면 최소 그 레어리티부터 스폰(예- UnCommon이면 UnCommon 이상 아이템 스폰)
		Candidates = Candidates.FilterByPredicate([this](UNItemDefinition* Item)
			{
				return Item->ItemRarity >= MinRarity;
			});

		if (Candidates.Num() == 0)
			continue;

		//희귀도에 따라 랜덤 아이템 지정
		//전체 가중치 계산
		float TotalWeight = 0.f;

		for (UNItemDefinition* Item : Candidates)
		{
			TotalWeight += GetRarityWeight(Item->ItemRarity);
		}

		// 안전 처리 (0 방지)
		if (TotalWeight <= 0.f)
			continue;

		//랜덤 숫자 생성
		float Rand = FMath::FRandRange(0.f, TotalWeight);

		//누적 가중치 계산
		float AccWeight = 0.f;

		//최종 아이템 선택
		UNItemDefinition* Selected = nullptr;

		for (UNItemDefinition* Item : Candidates)
		{
			AccWeight += GetRarityWeight(Item->ItemRarity);

			if (Rand <= AccWeight)
			{
				Selected = Item;
				break;
			}
		}

		if (!Selected)
			continue;

		const UNItemDefinition* Def = Selected;

		//희귀도에 따른 검색시간
		SearchTime = GetSearchTimeByRarity(Def->ItemRarity);

		//총 검색시간
		TotalDelay += SearchTime;

		//아이템 수량 결정
		int32 ItemQuantity = 1;

		//아이템 분류에 따라 수량이 달라짐
		switch (Selected->ItemType)
		{
		case ENItemType::Usable:
			ItemQuantity = 1;
			break;

		case ENItemType::Material:
			ItemQuantity = FMath::RandRange(1, 3);
			break;

		case ENItemType::Ammo:
		{
			// 탄약 중 수류탄이면 1개로 고정
			if (Selected->bIsGrenade)
			{
				ItemQuantity = 1;
			}
			else
			{
				switch (Selected->AmmoType)
				{
				case ENAmmoType::Small: //Small 탄약 갯수
					ItemQuantity = FMath::RandRange(10, 50);
					break;

				case ENAmmoType::Medium: // Medium 탄약 갯수
					ItemQuantity = FMath::RandRange(20, 80);
					break;

				case ENAmmoType::Large: // Large 탄약 갯수
					ItemQuantity = FMath::RandRange(5, 15);
					break;

				case ENAmmoType::Buckshot: // BuckShot 탄약 갯수
					ItemQuantity = FMath::RandRange(5, 25);
					break;

				default:
					ItemQuantity = FMath::RandRange(10, 30);
					break;
				}
			}
			break;
		}

		default:
			ItemQuantity = 1;
			break;
		}

		UE_LOG(LogTemp, Warning, TEXT("[Loot] Try Add %s x%d"),
			*Def->StableId.ToString(),
			ItemQuantity);

		CrateInventory->AddItemById(Def->StableId, ItemQuantity);
	}
}
//아이템 희귀도에 따라 확률 설정, 희귀도가 높을수록 확률이 낮음
float ANInteractCrate::GetRarityWeight(ENItemRarity Rarity)
{
	switch (Rarity)
	{
		case ENItemRarity::Common: return 72.f;
		case ENItemRarity::Rare: return 20.5f;
		case ENItemRarity::Unique: return 6.f;
		case ENItemRarity::Epic: return 1.5f;
		default: return 1.f;
	}
}

//아이템 희귀도에 따라 검색 시간 설정, 희귀도가 높을수록 검색시간이 길어짐
float ANInteractCrate::GetSearchTimeByRarity(ENItemRarity Rarity)
{
	switch (Rarity)
	{
		case ENItemRarity::Common: return 1.f;
		case ENItemRarity::Rare: return 1.5f;
		case ENItemRarity::Unique: return 2.f;
		case ENItemRarity::Epic: return 3.f;
		default: return 1.f;
	}
}

float ANInteractCrate::GetRevealDelayForSlot(int32 SlotIndex)
{
	if (!CrateInventory || !CrateInventory->IsValidSlotIndex(SlotIndex))
	{
		return 0.1f;
	}

	const FItemSlot& Slot = CrateInventory->Slots[SlotIndex];
	if (Slot.IsEmpty())
	{
		return 0.1f;
	}

	const UNItemDefinition* Def = CrateInventory->ResolveDef(Slot.GetDefId());
	return Def ? GetSearchTimeByRarity(Def->ItemRarity) : 0.1f;
}


// Called every frame
void ANInteractCrate::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}
