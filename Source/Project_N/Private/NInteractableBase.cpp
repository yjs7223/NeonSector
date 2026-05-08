// Fill out your copyright notice in the Description page of Project Settings.


#include "NInteractableBase.h"
#include "NWorldItem.h"
#include "Components/BoxComponent.h"
#include "PlayerCharacter.h"
#include "System/QuestManagementSubsystem.h"

// Sets default values
ANInteractableBase::ANInteractableBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false; // Tick 필요 없음

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractBox"));
	InteractBox->SetupAttachment(SceneRoot);

	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	// 이벤트 바인딩
	InteractBox->OnComponentBeginOverlap.AddDynamic(this, &ANInteractableBase::OnBoxBegin);
	InteractBox->OnComponentEndOverlap.AddDynamic(this, &ANInteractableBase::OnBoxEnd);

}

// Called when the game starts or when spawned
void ANInteractableBase::BeginPlay()
{
	Super::BeginPlay();

	CachedMeshes.Empty();
	GetComponents<UMeshComponent>(CachedMeshes);

	//아이템 외곽선
	for (auto* Mesh : CachedMeshes)
	{
		if (!Mesh)
			continue;

		//메시에 넣은 오버레이 머티리얼를 가져옴 
		UMaterialInterface* OverlayMat = Mesh->GetOverlayMaterial();

		if (!OverlayMat)
			continue;

		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(OverlayMat, this);

		if (MID)
		{
			Mesh->SetOverlayMaterial(MID);

			OutlineMIDs.Add(MID);

			//기본 굵기 1, 흰색으로 변경
			MID->SetScalarParameterValue(TEXT("LineThickness"), 1.f);
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor::White);
		}
	}
}

bool ANInteractableBase::CanInteract(ACharacter* Player) const
{
	if (!Player)
		return false;

	if (!bCanInteract)
		return false;

	if (!bPlayerInRange)
		return false;

	return true;
}

void ANInteractableBase::OnBoxBegin(UPrimitiveComponent* Overlapped, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{

	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (!Player)
	{
		return;
	}

	  //플레이어가 상호작용 거리에 들어감
	   bPlayerInRange = true;

	  //1.먼저 외곽선 출력함, 상호작용이 가능한 물체는 외곽선이 초록색, 굵게 바뀜
	   if (Player->IsLocallyControlled())
	   {
		   UpdateOutlineVisual(); // 로컬만 실행!
	   }
	
	if (Player->IsLocallyControlled())
	{
		Player->CurrentInteractActor = this;

		//2. 그 후 플레이어 옆에 UI 출력
		int32 BoundCount = Player->OnInteractFocus.IsBound() ? 1 : 0;

		Player->OnInteractFocus.Broadcast(GetInteractActionName(), GetInteractObjectName(), IsLocked());
	}
}

void ANInteractableBase::OnBoxEnd(UPrimitiveComponent* Overlapped, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{

	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (!Player) return;

	//플레이어가 상호작용 거리에서 벗어남
	bPlayerInRange = false;

	//다시 기존 색상 및 외곽선 얇게 수정
	if (Player->IsLocallyControlled())
	{
		UpdateOutlineVisual(); // 로컬만 실행!
	}

	if (Player->CurrentInteractActor == this)
	{
		Player->CurrentInteractActor = nullptr;

		if (Player->IsLocallyControlled())
		{

			Player->OnInteractBlur.Broadcast();
		}
	}
}

// Called every frame
void ANInteractableBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ANInteractableBase::Interact(ACharacter* Player)
{
	if (!CanInteract(Player))
		return;

	// PlayerState 가져오기
	APlayerState* PS = Player->GetPlayerState();
	if (!PS)
		return;

	// Subsystem 가져오기
	if (UQuestManagementSubsystem* QS =
		GetGameInstance()->GetSubsystem<UQuestManagementSubsystem>())
	{
		UE_LOG(LogTemp, Warning, TEXT("Loaded: %d"), QS->IsLoaded());
		UE_LOG(LogTemp, Warning, TEXT("GiveQuestId: %s"), *GiveQuestId.ToString());

		const UNQuestDefinition* Test = QS->GetQuest(GiveQuestId);

		if (!GiveQuestId.IsNone())
		{
			QS->AddQuest(PS, GiveQuestId);
		}

		if (!InteractId.IsNone())
		{
			QS->HandleInteract(PS, InteractId);
		}
	}
}

// 외곽선 굵기 설정
void ANInteractableBase::SetOutlineThickness(float Thickness)
{
	for (auto* MID : OutlineMIDs)
	{
		if (MID)
		{
			MID->SetScalarParameterValue("LineThickness", Thickness);
		}
	}
}

//아이템 외곽선 색 설정
void ANInteractableBase::SetOutlineColor(FLinearColor Color)
{
	for (auto MID : OutlineMIDs)
	{
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
}
//외곽선 색 결정 함수
FLinearColor ANInteractableBase::GetOutlineColor() const
{
	//만일 문이나 상자 같은 물체가 잠겨 있다면 빨강
	if (IsLocked())
	{
		return FLinearColor::Red;
	}

	//그 외엔 초록색
	return FLinearColor::Green;
}

//외곽선 굵기 적용 함수
void ANInteractableBase::UpdateOutlineVisual()
{


	//플레이어가 해당 물체와 상호작용이 가능하면 굵게
	if (bPlayerInRange)
	{
		//해당 색 변경
		SetOutlineColor(GetOutlineColor());
		SetOutlineThickness(2.0f);
	}
	//아니면 원래 굵기로 돌아감
	else
	{
		//원래 색으로 변경
		SetOutlineColor(FLinearColor::White);
		SetOutlineThickness(1.f);
	}
}