// Fill out your copyright notice in the Description page of Project Settings.


#include "QuestNPCCharacter.h"
#include "Components/BoxComponent.h"
#include "PlayerCharacter.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "System/QuestManagementSubsystem.h"
#include "PlayerController/NPlayerController.h"
#include "NPlayerState.h"

// Sets default values
AQuestNPCCharacter::AQuestNPCCharacter()
{
    // Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractBox"));
    InteractBox->SetupAttachment(RootComponent);

    InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
    InteractBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

    InteractBox->SetBoxExtent(FVector(100.f));

}

//상호작용 가능
void AQuestNPCCharacter::OnOverlapBegin(UPrimitiveComponent* Overlapped, AActor* OtherActor, UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    UE_LOG(LogTemp, Warning, TEXT("[QNPC]OnOverlapBegin : NPC Overlap Begin"));

    APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
    if (!Player) return;

    if (Player->IsLocallyControlled())
    {
        Player->CurrentInteractActor = this;
    }
}

void AQuestNPCCharacter::OnOverlapEnd(UPrimitiveComponent* Overlapped, AActor* OtherActor, UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex)
{
    UE_LOG(LogTemp, Warning, TEXT("[QNPC]OnOverlapEnd : NPC Overlap End"));

    APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
    if (!Player) return;

    if (Player->CurrentInteractActor == this)
    {
        Player->CurrentInteractActor = nullptr;
    }
}

// Called when the game starts or when spawned
void AQuestNPCCharacter::BeginPlay()
{
    Super::BeginPlay();

    if (InteractBox)
    {
        InteractBox->OnComponentBeginOverlap.AddDynamic(this, &AQuestNPCCharacter::OnOverlapBegin);
        InteractBox->OnComponentEndOverlap.AddDynamic(this, &AQuestNPCCharacter::OnOverlapEnd);
    }
}

// Called every frame
void AQuestNPCCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

}

void AQuestNPCCharacter::Interact(ACharacter* Player)
{
    UE_LOG(LogTemp, Warning, TEXT("[QNPC]Interact : NPC Interact1"));

    APlayerCharacter* MyPlayer = Cast<APlayerCharacter>(Player);
    if (!MyPlayer)
        return;

    ANPlayerController* PC = Cast<ANPlayerController>(MyPlayer->GetController());
    if (!PC)
        return;
    
    ANPlayerState* PS = MyPlayer->GetPlayerState<ANPlayerState>();
    if (!PS)
        return;


    UQuestManagementSubsystem* QS = GetGameInstance()
        ? GetGameInstance()->GetSubsystem<UQuestManagementSubsystem>()
        : nullptr;
    if (!QS || !QS->IsLoaded())
        return;

    UE_LOG(LogTemp, Warning, TEXT("[QNPC]Interact : NPC Interact2"));
    // Collect 갱신
    QS->RefreshCollectObjectives(PS);

    // 현재 공유 퀘스트 상태를 먼저 이 클라이언트에게 재전송
    TArray<UNQuestProgress*> Quests;
    QS->GetPlayerQuests(PS, Quests);

    for (UNQuestProgress* Progress : Quests)
    {
        if (!Progress)
            continue;

        FQuestProgressSyncData SyncData;
        if (QS->BuildQuestSyncData(PS, Progress->QuestId, SyncData))
        {
            PC->Client_SyncAcceptedQuest(SyncData);
        }
    }

    // 그 다음 UI 열기
    PC->Client_HandleOpenQuestUI(NPCQuestIds);
}


// Called to bind functionality to input
void AQuestNPCCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

}
