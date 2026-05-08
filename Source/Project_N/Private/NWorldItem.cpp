// Fill out your copyright notice in the Description page of Project Settings.


#include "NWorldItem.h"
#include "NInventoryComponent.h"
#include "Components/BoxComponent.h"
#include "NPlayerState.h"
#include "PlayerCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

// Sets default values
ANWorldItem::ANWorldItem()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	//아이템 Drop시 아이템이 투명화되는 문제 수정
	Tags.AddUnique(FName("NoOcclusion"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);

	// 메시 자체론 길을 막을 수 있으니 충돌을 끔, 상호작용 콜리전은 Box Collision이 담당함.
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

}

// Called when the game starts or when spawned
void ANWorldItem::BeginPlay()
{
	Super::BeginPlay();
	SnapToGround();
}

//아이템 스폰할 때 호출, 월드에 보이는 메시 설정
void ANWorldItem::InitItem(UNItemDefinition* NewItemDef)
{
	ItemDef = NewItemDef;
	StoredItemInstance.Clear();

	//아이템 Drop시 아이템이 투명화되는 문제 수정
	Tags.AddUnique(FName("NoOcclusion"));


	OnRep_ItemDef();

	if (ItemDef)
	{
		if (UStaticMesh* MeshAsset = ItemDef->WorldMesh.LoadSynchronous())
		{
			Mesh->SetStaticMesh(MeshAsset);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	// 아이템 타입에 따른 수량 설정
	switch (ItemDef->ItemType)
	{
		case ENItemType::Material: //재료는 1~3개까지 나오게 설정
			ItemCount = FMath::RandRange(1, 3);
			break;

		case ENItemType::Ammo:
		{
			// 탄약 중 수류탄이면 1개로 고정
			if (ItemDef && ItemDef->bIsGrenade)
			{
				ItemCount = 1;
			}
			else
			{
				switch (ItemDef->AmmoType)
				{
				case ENAmmoType::Small:
					ItemCount = FMath::RandRange(10, 50);
					break;

				case ENAmmoType::Medium:
					ItemCount = FMath::RandRange(20, 80);
					break;

				case ENAmmoType::Large:
					ItemCount = FMath::RandRange(5, 15);
					break;

				case ENAmmoType::Buckshot:
					ItemCount = FMath::RandRange(5, 20);
					break;

				default:
					ItemCount = FMath::RandRange(10, 30);
					break;
				}
			}
			break;
		}

	}
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SnapToGround();
}

void ANWorldItem::InitItemInstance(const FItemInstance& NewItemInstance, UNItemDefinition* NewItemDef)
{
	StoredItemInstance = NewItemInstance;
	ItemDef = NewItemDef;

	if (StoredItemInstance.IsValid())
	{
		ItemCount = FMath::Max(1, StoredItemInstance.Quantity);
	}

	Tags.AddUnique(FName("NoOcclusion"));
	OnRep_ItemDef();
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SnapToGround();
}
// Called every frame
void ANWorldItem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ANWorldItem::OnRep_ItemDef()
{
	if (ItemDef)
	{
		if (UStaticMesh* MeshAsset = ItemDef->WorldMesh.LoadSynchronous())
		{
			Mesh->SetStaticMesh(MeshAsset);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	SnapToGround();
}

void ANWorldItem::GetLifetimeReplicatedProps(
	TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANWorldItem, ItemDef);
	DOREPLIFETIME(ANWorldItem, StoredItemInstance);
}

void ANWorldItem::Interact(ACharacter* Player)
{

	if (!Player || !ItemDef)
		return;

	//PlayerState 가져오기
	ANPlayerState* PS = Player->GetPlayerState<ANPlayerState>();

	if (!PS)
		return;

	const FItemInstance PickupInstance = StoredItemInstance.IsValid()
		? StoredItemInstance
		: [&]()
		{
			FItemInstance FallbackInstance;
			FallbackInstance.DefId = ItemDef->StableId;
			FallbackInstance.Quantity = ItemCount;
			FallbackInstance.EnsureGuid();
			return FallbackInstance;
		}();

	bool bSuccess = PS->CheckCanAddItemToInven(PickupInstance.DefId, PickupInstance.Quantity);
	if (bSuccess)
	{
		if (PickUpSound)
		{
			if (APlayerCharacter* PC = Cast<APlayerCharacter>(Player))
			{
				PC->Client_PlayUISound(PickUpSound);
			}
		}

		if (PS->TryAddItemInstanceToInventory(PickupInstance))
		{
			Destroy();
		}
		else
		{
			PS->Client_ShowInventoryActionMessage(TEXT("Inventory is full."));
		}
	}
	else
	{
		PS->Client_ShowInventoryActionMessage(TEXT("Inventory is full."));
		return;
	}
}

//플레이어와 가까이 닿으면 ui 아이템 이름 출력
FString ANWorldItem::GetInteractObjectName() const
{
	if (ItemDef)
	{
		return ItemDef->DisplayName.ToString();
	}

	return TEXT("Item");
}


FString ANWorldItem::GetInteractActionName() const 
{
	return TEXT(""); 
}

void ANWorldItem::SetItemCount(int32 NewItemCount)
{
	ItemCount = FMath::Max(1, NewItemCount);
	if (StoredItemInstance.IsValid())
	{
		StoredItemInstance.Quantity = ItemCount;
	}
}

void ANWorldItem::SnapToGround()
{
	if (!bSnapToGroundEnabled || !GetWorld())
	{
		return;
	}

	const FVector ActorLocation = GetActorLocation();
	FVector BoundsOrigin = ActorLocation;
	FVector BoundsExtent(0.f, 0.f, 0.f);

	// 스냅 높이는 상호작용 박스가 아니라 실제 아이템 메시 기준으로 계산한다.
	if (Mesh && Mesh->GetStaticMesh())
	{
		BoundsOrigin = Mesh->Bounds.Origin;
		BoundsExtent = Mesh->Bounds.BoxExtent;
	}
	else
	{
		GetActorBounds(false, BoundsOrigin, BoundsExtent);
	}

	// 실내에서 지붕을 먼저 맞지 않도록 현재 위치 근처에서만 아래로 스냅한다.
	const float UpwardProbe = FMath::Max(5.f, BoundsExtent.Z * 0.25f);
	const float DownwardProbe = FMath::Max(300.f, BoundsExtent.Z + 200.f);
	const FVector TraceStart = BoundsOrigin + FVector(0.f, 0.f, UpwardProbe);
	const FVector TraceEnd = BoundsOrigin - FVector(0.f, 0.f, DownwardProbe);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WorldItemSnapToGround), false, this);
	QueryParams.AddIgnoredActor(this);
	if (AActor* OwnerActor = GetOwner())
	{
		QueryParams.AddIgnoredActor(OwnerActor);
	}

	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		return;
	}

	const float CurrentBottomZ = BoundsOrigin.Z - BoundsExtent.Z;
	const float TargetBottomZ = Hit.ImpactPoint.Z + 1.0f;
	const float DeltaZ = TargetBottomZ - CurrentBottomZ;

	// 위로 이동은 아주 작은 보정만 허용하고, 그 외에는 아래로만 스냅한다.
	constexpr float MaxUpwardSnapDistance = 8.0f;
	if (DeltaZ > MaxUpwardSnapDistance)
	{
		UE_LOG(LogTemp, Verbose,
			TEXT("[WorldItem]SnapToGround skipped upward snap. Actor=%s CurrentBottomZ=%.2f TargetBottomZ=%.2f DeltaZ=%.2f"),
			*GetName(),
			CurrentBottomZ,
			TargetBottomZ,
			DeltaZ);
		return;
	}

	if (!FMath::IsNearlyZero(DeltaZ))
	{
		SetActorLocation(ActorLocation + FVector(0.f, 0.f, DeltaZ));
	}
}
