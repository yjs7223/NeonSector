 // Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerController/NPlayerController_Raid.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "NCharacter_Player.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Blueprint/UserWidget.h"
#include "System/NCoopSubsystem.h"
#include "NPlayerState.h"
#include "NGameState_Raid.h"
#include "Kismet/GameplayStatics.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LevelScriptActor.h"
#include "PlayerCharacter.h"
#include "System/NGameInstance_Neon.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

ANPlayerController_Raid::ANPlayerController_Raid()
{
    bEnableClickEvents = false;
    bEnableMouseOverEvents = false;
    bShowMouseCursor = false;
    DefaultMouseCursor = EMouseCursor::Default;
}

void ANPlayerController_Raid::BeginPlay()
{
    Super::BeginPlay();

    if (!IsLocalController()) 
        return;

    //스트리밍 레벨이 있으면 로드 및 보이게 설정
    UWorld* World = GetWorld();

    for (ULevelStreaming* Level : World->GetStreamingLevels())
    {

       if (!Level) continue;

       UE_LOG(LogTemp, Warning, TEXT("Streaming Level: %s"),
           *Level->GetWorldAssetPackageName());

        Level->SetShouldBeLoaded(true);
        Level->SetShouldBeVisible(true);

    }


    //타이머로 처리 할 것 init함수 bool리턴받고 모두  true 일시 cleartimer
    
    //ServerUIUpdate();
}

void ANPlayerController_Raid::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    CaptureRaidStartProgress();
}

void ANPlayerController_Raid::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);

    if (!IsLocalController()) 
        return;

    if (!bRaidStartProgressCaptured)
    {
        CaptureRaidStartProgress();
    }

    //매 프레임 “건물 가림 처리” 검사
    UpdateBuildingOcclusion();

    
}

void ANPlayerController_Raid::SetupInputComponent()
{
    Super::SetupInputComponent();

    UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);
    if (!EIC) return;

    //상호작용 다시작업할 예정
    if (IA_Interact)
    {
        EIC->BindAction(IA_Interact, ETriggerEvent::Started, this, &ANPlayerController_Raid::OnInteract);
    }

}

//캐릭터 뒤를 가리는 건물이나 벽 등을 찾아내는 함수
void ANPlayerController_Raid::UpdateBuildingOcclusion()
{
    APawn* MyPawn = GetPawn();
    if (!MyPawn || !PlayerCameraManager)
        return;
    //캐릭터 카메라 위치
    FVector CamLoc = PlayerCameraManager->GetCameraLocation();

    UCapsuleComponent* Capsule = MyPawn->FindComponentByClass<UCapsuleComponent>();

    //해당 Trace 타켓 위치(캡슐 기준)
    FVector TargetLoc = Capsule->GetComponentLocation();

    TArray<FHitResult> Hits;

    FCollisionQueryParams Params;
    Params.AddIgnoredActor(MyPawn);

    FCollisionObjectQueryParams ObjectParams;
    ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);   // 건물, 벽
    ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);  // 문, 상자 등

    GetWorld()->SweepMultiByObjectType(
        Hits,
        CamLoc,
        TargetLoc,
        FQuat::Identity,
        ObjectParams,
        FCollisionShape::MakeCapsule(100.f, 100.f),
        Params
    );

    //이번 프레임 기준으로 다시 계산하기 위해 초기화
    CurrentOccludedActors.Empty();


    float PawnZ = MyPawn->GetActorLocation().Z;

    //이번 프레임에 가림 역할을 한 Actor들을 Set에 저장
    for (auto& Hit : Hits)
    {

        UPrimitiveComponent* HitComp = Hit.GetComponent();
        if (!HitComp)
            continue;

        AActor* HitActor = Hit.GetActor();
        if (!HitActor)
            continue;

        // 캐릭터 제외
        if (HitActor->IsA(APawn::StaticClass()))
            continue;

        // 캐릭터보다 아래에 있는 건 제외 (바닥 방지)
        if (Hit.ImpactPoint.Z < PawnZ)
            continue;

        //해당 태그 존재시 투명화 되지 않음
        if (HitActor->ActorHasTag("NoOcclusion"))
            continue;

        CurrentOccludedActors.Add(HitActor);

    }

    // 이번 프레임에 가려진 것 반투명
    for (auto ActorPtr : CurrentOccludedActors)
    {
        if (AActor* Actor = ActorPtr.Get())
        {
            ApplyFloorOcclusion(Actor);
        }
    }

    //더이상 가리지 않는 프레임 복구
    RestoreFloorsNotInCurrentFrame();

}

//Actor 전체를 반투명하게 바꾸는 함수
void ANPlayerController_Raid::ApplyFloorOcclusion(AActor* Actor)
{
    if (!Actor || !OcclusionMaterial)
        return;

    TArray<UPrimitiveComponent*> Components;
    Actor->GetComponents<UPrimitiveComponent>(Components);

    for (UPrimitiveComponent* Comp : Components)
    {
        if (!Comp)
            continue;

        if (SavedMaterials.Contains(Comp))
            continue;

        int32 MatCount = Comp->GetNumMaterials();

        TArray<UMaterialInterface*> CompSaved;

        for (int32 i = 0; i < MatCount; i++)
        {
            CompSaved.Add(Comp->GetMaterial(i));
            Comp->SetMaterial(i, OcclusionMaterial);
        }

        SavedMaterials.Add(Comp, CompSaved);
    }
}

//더 이상 가리지 않는 컴포넌트는 원래 머티리얼로 되돌리는 함수
void ANPlayerController_Raid::RestoreFloorsNotInCurrentFrame()
{
    //현재 반투명 처리 중인 모든 컴포넌트 검사
    for (auto It = SavedMaterials.CreateIterator(); It; ++It)
    {
        UPrimitiveComponent* Comp = It.Key();

        if (!Comp)
        {
            It.RemoveCurrent();
            continue;
        }

        AActor* OwnerActor = Comp->GetOwner();

        // 액터가 없거나 이번 프레임에 가려지지 않았다면 복구
        if (!OwnerActor || !CurrentOccludedActors.Contains(OwnerActor))
        {
            const TArray<UMaterialInterface*>& Saved = It.Value();

            for (int32 i = 0; i < Saved.Num(); i++)
            {
                Comp->SetMaterial(i, Saved[i]);
            }
            //목록에서 제거
            It.RemoveCurrent();
        }
    }

}

void ANPlayerController_Raid::OnInteract()
{
    if (!IsLocalController()) return;

    ServerInteract();
}

bool ANPlayerController_Raid::TraceInteractTarget(FHitResult& OutHit) const
{
    APawn* P = GetPawn();
    if (!P) return false;

    const FVector Start = P->GetActorLocation() + FVector(0.f, 0.f, 50.f);
    const FVector End = Start + (P->GetActorForwardVector() * InteractDistance);

    FCollisionQueryParams Params(SCENE_QUERY_STAT(InteractTrace), false);
    Params.AddIgnoredActor(P);

    const bool bHit = GetWorld()->LineTraceSingleByChannel(
        OutHit, Start, End, InteractTraceChannel, Params);

    // 디버그 라인트레이스 표시가 필요하면 주석 해제
    // DrawDebugLine(GetWorld(), Start, End, bHit ? FColor::Green : FColor::Red, false, 1.f, 0, 1.f);

    return bHit && OutHit.GetActor();
}

void ANPlayerController_Raid::RequestSetBuildingVisible(FName LevelName, bool bVisible)
{
    if (GetNetMode() != NM_Client)
        return;

    if(LevelName.IsNone())
        return;

    ULevelStreaming* StreamingLevel =
        UGameplayStatics::GetStreamingLevel(GetWorld(), LevelName);

    if (!StreamingLevel)
        return;

    // 레벨 로드
    if (!StreamingLevel->IsLevelLoaded())
    { 
        StreamingLevel->SetShouldBeLoaded(true);
        StreamingLevel->SetShouldBeVisible(true);   // ⭐ 추가
        return;
    }

    ULevel* LoadedLevel = StreamingLevel->GetLoadedLevel();
    if (!LoadedLevel)
        return;

    for (AActor* Actor : LoadedLevel->Actors)
    {
        if (!Actor) continue;

        TArray<UStaticMeshComponent*> Meshes;
        Actor->GetComponents<UStaticMeshComponent>(Meshes);

        for (UStaticMeshComponent* Mesh : Meshes)
        {
            if (!Mesh) continue;

            Mesh->SetVisibility(bVisible);
        }
    }

}

void ANPlayerController_Raid::ServerInteract_Implementation()
{
    APawn* P = GetPawn();
    if (!P) return;
    ;
    FHitResult Hit;
    const bool bHit = TraceInteractTarget(Hit);

    if (!bHit)
        return;


    AActor* Target = Hit.GetActor();

    // 인터페이스 구현 여부 체크
    const bool bImplements = Target && Target->GetClass()->ImplementsInterface(UNeonInteractable::StaticClass());
    if (!bImplements)
        return;

    FInteractContext Ctx;
    Ctx.InstigatorPawn = P;
    Ctx.HitLocation = Hit.ImpactPoint;
    Ctx.HitNormal = Hit.ImpactNormal;

    // (선택) CanInteract 먼저 체크 (동시 상호작용 방지)
    const bool bCan = INeonInteractable::Execute_CanInteract(Target, Ctx);
    if (!bCan) return;

    const bool bOk = INeonInteractable::Execute_Interact(Target, Ctx);

    UE_LOG(LogTemp, Warning, TEXT("[Interact] %s -> %s Result=%d"),
        *GetNameSafe(P), *GetNameSafe(Target), bOk ? 1 : 0);
}

void ANPlayerController_Raid::ServerSetRaidPhase_Implementation(ENRaidPhase p_RaidPhase)
{

}

void ANPlayerController_Raid::ApplyCursorVisibleInputMode()
{
    if (bRaidResultVisible && GameOverWidgetInstance)
    {
        FInputModeUIOnly InputMode;
        InputMode.SetWidgetToFocus(GameOverWidgetInstance->TakeWidget());
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        SetInputMode(InputMode);

        SetShowMouseCursor(true);
        bEnableClickEvents = true;
        bEnableMouseOverEvents = true;
        return;
    }

    Super::ApplyCursorVisibleInputMode();
}

void ANPlayerController_Raid::Client_ShowRaidResult_Implementation(bool bSurvived)
{
    GetWorldTimerManager().ClearTimer(DeathSpectateTimerHandle);
    GetWorldTimerManager().ClearTimer(RaidResultDelayTimerHandle);

    const bool bPreviousSurvived = bPendingRaidResultSurvived;
    bPendingRaidResultSurvived = bPendingRaidResultSurvived || bSurvived;

    if (bPreviousSurvived && !bSurvived)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[RaidResult]Client_ShowRaidResult ignored downgrade: PreviousSurvived=1 IncomingSurvived=0 Controller=%s"),
            *GetNameSafe(this));
    }

    UE_LOG(LogTemp, Log,
        TEXT("[RaidResult]Client_ShowRaidResult: IncomingSurvived=%d PendingSurvived=%d Controller=%s"),
        bSurvived ? 1 : 0,
        bPendingRaidResultSurvived ? 1 : 0,
        *GetNameSafe(this));

    GetWorldTimerManager().SetTimer(
        RaidResultDelayTimerHandle,
        FTimerDelegate::CreateUObject(this, &ANPlayerController_Raid::ShowRaidResultAfterDelay, bPendingRaidResultSurvived),
        2.0f,
        false
    );
}

void ANPlayerController_Raid::Server_RequestReturnToHideout_Implementation(bool bSurvived)
{
    if (bReturnToHideoutRequested)
    {
        return;
    }

    bReturnToHideoutRequested = true;

    UE_LOG(LogTemp, Log,
        TEXT("[RaidResult]Server_RequestReturnToHideout: Survived=%d Controller=%s"),
        bSurvived ? 1 : 0,
        *GetNameSafe(this));

    if (UNGameInstance_Neon* GI = GetGameInstance<UNGameInstance_Neon>())
    {
        GI->ServerTravelToHideout(!bSurvived, GetPlayerState<ANPlayerState>());
    }
}

void ANPlayerController_Raid::CaptureRaidStartProgress()
{
    // 저장 데이터 적용 전에 기본값(1레벨, 0EXP)을 시작값으로 확정하지 않도록,
    // 서버가 저장 스탯 기준 시작값을 보내온 뒤에는 로컬 캡처를 건너뛴다.
    if (bRaidStartProgressCaptured || bRaidStartProgressSyncedFromSave)
    {
        return;
    }

    APlayerCharacter* PlayerPawn = Cast<APlayerCharacter>(GetPawn());
    if (!PlayerPawn)
    {
        return;
    }

    RaidStartLevel = PlayerPawn->GetPlayerLevel();
    RaidStartExp = PlayerPawn->GetCurrentExp();
    RaidStartExpToNextLevel = PlayerPawn->GetExpToNextLevel();
    bRaidStartProgressCaptured = true;
}

void ANPlayerController_Raid::Client_SetRaidStartProgress_Implementation(int32 InLevel, int32 InCurrentExp, int32 InExpToNextLevel)
{
    // 레이드 입장 시 저장 스탯이 적용된 직후의 레벨/경험치를 결과 UI의 시작값으로 보관한다.
    RaidStartLevel = FMath::Max(1, InLevel);
    RaidStartExpToNextLevel = FMath::Max(1, InExpToNextLevel);
    RaidStartExp = FMath::Clamp(InCurrentExp, 0, RaidStartExpToNextLevel);
    bRaidStartProgressCaptured = true;
    bRaidStartProgressSyncedFromSave = true;

    UE_LOG(LogTemp, Log,
        TEXT("[RaidResult]Client_SetRaidStartProgress: Start=%d %d/%d Controller=%s"),
        RaidStartLevel,
        RaidStartExp,
        RaidStartExpToNextLevel,
        *GetNameSafe(this));
}

void ANPlayerController_Raid::ShowRaidResult(bool bSurvived)
{
    if (!IsLocalController() || bRaidResultVisible)
    {
        return;
    }

    GetWorldTimerManager().ClearTimer(DeathSpectateTimerHandle);
    CaptureRaidStartProgress();
    bPendingRaidResultSurvived = bPendingRaidResultSurvived || bSurvived;

    UE_LOG(LogTemp, Log,
        TEXT("[RaidResult]ShowRaidResult: IncomingSurvived=%d PendingSurvived=%d Controller=%s"),
        bSurvived ? 1 : 0,
        bPendingRaidResultSurvived ? 1 : 0,
        *GetNameSafe(this));

    if (!GameOverWidgetClass)
    {
        return;
    }

    if (!GameOverWidgetInstance)
    {
        GameOverWidgetInstance = CreateWidget<UUserWidget>(this, GameOverWidgetClass);
        if (!GameOverWidgetInstance)
        {
            return;
        }

        if (UWidget* ContinueWidget = GameOverWidgetInstance->WidgetTree
            ? GameOverWidgetInstance->WidgetTree->FindWidget(TEXT("Button_Continue"))
            : nullptr)
        {
            if (UButton* ContinueButton = Cast<UButton>(ContinueWidget))
            {
                ContinueButton->OnClicked.AddDynamic(this, &ANPlayerController_Raid::HandleGameOverContinue);
            }
        }
    }

    ConfigureGameOverContinueButton();

    int32 SavedStartLevel = RaidStartLevel;
    int32 SavedStartExp = RaidStartExp;
    int32 SavedStartExpToNextLevel = RaidStartExpToNextLevel;

    APlayerCharacter* PlayerPawn = Cast<APlayerCharacter>(GetPawn());
    // Final은 결과 UI가 뜨는 순간의 실제 캐릭터 레벨/경험치.
    const int32 FinalLevel = FMath::Max(1, PlayerPawn ? PlayerPawn->GetPlayerLevel() : SavedStartLevel);
    const int32 FinalExpToNextLevel = FMath::Max(1, PlayerPawn ? PlayerPawn->GetExpToNextLevel() : SavedStartExpToNextLevel);
    const int32 FinalExp = FMath::Clamp(PlayerPawn ? PlayerPawn->GetCurrentExp() : SavedStartExp, 0, FinalExpToNextLevel);

    // Start는 레이드 시작 시점 값이다. 이 값에서 Final까지 결과 UI가 경험치 상승을 보여준다.
    SavedStartLevel = FMath::Max(1, SavedStartLevel);
    SavedStartExpToNextLevel = FMath::Max(1, SavedStartExpToNextLevel);
    SavedStartExp = FMath::Clamp(SavedStartExp, 0, SavedStartExpToNextLevel);

    if (SavedStartLevel > FinalLevel || (SavedStartLevel == FinalLevel && SavedStartExp > FinalExp))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[RaidResult]Start progress was ahead of final progress. Start=%d %d/%d Final=%d %d/%d Controller=%s"),
            SavedStartLevel,
            SavedStartExp,
            SavedStartExpToNextLevel,
            FinalLevel,
            FinalExp,
            FinalExpToNextLevel,
            *GetNameSafe(this));

        SavedStartLevel = FinalLevel;
        SavedStartExp = FinalExp;
        SavedStartExpToNextLevel = FinalExpToNextLevel;
    }

    SetupGameOverWidgetResult(SavedStartLevel, SavedStartExp, SavedStartExpToNextLevel, FinalLevel, FinalExp, FinalExpToNextLevel);

    if (!GameOverWidgetInstance->IsInViewport())
    {
        GameOverWidgetInstance->AddToViewport(5000);
    }

    TriggerRaidBGMFadeOut();

    bRaidResultVisible = true;
    SetCursorUIReason(ECursorUIReason::RaidResult, true);
}

void ANPlayerController_Raid::ShowRaidResultAfterDelay(bool bSurvived)
{
    ShowRaidResult(bSurvived);
}

void ANPlayerController_Raid::ConfigureGameOverContinueButton() const
{
    if (!GameOverWidgetInstance || !GameOverWidgetInstance->WidgetTree)
    {
        return;
    }

    const bool bIsHostController = HasAuthority();

    if (UWidget* ContinueWidget = GameOverWidgetInstance->WidgetTree->FindWidget(TEXT("Button_Continue")))
    {
        if (UButton* ContinueButton = Cast<UButton>(ContinueWidget))
        {
            ContinueButton->SetIsEnabled(bIsHostController);
        }
    }

    if (UWidget* ButtonTextWidget = GameOverWidgetInstance->WidgetTree->FindWidget(TEXT("Button_Text")))
    {
        if (UTextBlock* ButtonText = Cast<UTextBlock>(ButtonTextWidget))
        {
            ButtonText->SetText(bIsHostController
                ? FText::FromString(TEXT("Continue"))
                : FText::FromString(TEXT("Host Waiting")));
        }
    }
}

void ANPlayerController_Raid::SetupGameOverWidgetResult(
    int32 SavedStartLevel,
    int32 SavedStartExp,
    int32 SavedStartExpToNextLevel,
    int32 FinalLevel,
    int32 FinalExp,
    int32 FinalExpToNextLevel) const
{
    if (!GameOverWidgetInstance)
    {
        return;
    }

    UFunction* SetupFunction = GameOverWidgetInstance->FindFunction(TEXT("SetupGameOverResult"));
    if (!SetupFunction)
    {
        return;
    }

    UE_LOG(LogTemp, Log,
        TEXT("[RaidResult]SetupGameOverResult: Survived=%d Start=%d %d/%d Final=%d %d/%d Widget=%s"),
        bPendingRaidResultSurvived ? 1 : 0,
        SavedStartLevel,
        SavedStartExp,
        SavedStartExpToNextLevel,
        FinalLevel,
        FinalExp,
        FinalExpToNextLevel,
        *GetNameSafe(GameOverWidgetInstance));

    auto SetBoolParam = [SetupFunction](void* Params, const FName ParamName, const bool Value)
    {
        if (FBoolProperty* BoolProperty = FindFProperty<FBoolProperty>(SetupFunction, ParamName))
        {
            BoolProperty->SetPropertyValue_InContainer(Params, Value);
        }
    };

    auto SetIntParam = [SetupFunction](void* Params, const FName ParamName, const int32 Value)
    {
        if (FIntProperty* IntProperty = FindFProperty<FIntProperty>(SetupFunction, ParamName))
        {
            IntProperty->SetPropertyValue_InContainer(Params, Value);
            return;
        }

        if (FFloatProperty* FloatProperty = FindFProperty<FFloatProperty>(SetupFunction, ParamName))
        {
            FloatProperty->SetPropertyValue_InContainer(Params, static_cast<float>(Value));
            return;
        }

        if (FDoubleProperty* DoubleProperty = FindFProperty<FDoubleProperty>(SetupFunction, ParamName))
        {
            DoubleProperty->SetPropertyValue_InContainer(Params, static_cast<double>(Value));
        }
    };

    FStructOnScope Params(SetupFunction);
    void* ParamsMemory = Params.GetStructMemory();

    SetBoolParam(ParamsMemory, TEXT("bInSurvived"), bPendingRaidResultSurvived);
    SetIntParam(ParamsMemory, TEXT("InStartLevel"), SavedStartLevel);
    SetIntParam(ParamsMemory, TEXT("InStartExp"), SavedStartExp);
    SetIntParam(ParamsMemory, TEXT("InStartExpToNextLevel"), SavedStartExpToNextLevel);
    SetIntParam(ParamsMemory, TEXT("InFinalLevel"), FinalLevel);
    SetIntParam(ParamsMemory, TEXT("InFinalExp"), FinalExp);
    SetIntParam(ParamsMemory, TEXT("InFinalExpToNextLevel"), FinalExpToNextLevel);

    GameOverWidgetInstance->ProcessEvent(SetupFunction, ParamsMemory);
}

void ANPlayerController_Raid::TriggerRaidBGMFadeOut() const
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    ALevelScriptActor* LevelScriptActor = World->GetLevelScriptActor();
    if (!LevelScriptActor)
    {
        return;
    }

    static const FName FadeOutFunctionName(TEXT("FadeOutRaidBGM"));
    if (UFunction* FadeOutFunction = LevelScriptActor->FindFunction(FadeOutFunctionName))
    {
        LevelScriptActor->ProcessEvent(FadeOutFunction, nullptr);
    }
}

void ANPlayerController_Raid::HandleGameOverContinue()
{
    if (GameOverWidgetInstance)
    {
        GameOverWidgetInstance->RemoveFromParent();
    }

    bRaidResultVisible = false;
    SetCursorUIReason(ECursorUIReason::RaidResult, false);

    UE_LOG(LogTemp, Log,
        TEXT("[RaidResult]HandleGameOverContinue: PendingSurvived=%d Controller=%s"),
        bPendingRaidResultSurvived ? 1 : 0,
        *GetNameSafe(this));

    Server_RequestReturnToHideout(bPendingRaidResultSurvived);
}
