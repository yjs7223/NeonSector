// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NPlayerController.h"
#include "NeonInteractable.h"
#include "NeonCoreTypes.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "NPlayerController_Raid.generated.h"

class ANGameState_Raid;
/**
 * 
 */
UCLASS()
class PROJECT_N_API ANPlayerController_Raid : public ANPlayerController
{
	GENERATED_BODY()

public:
    ANPlayerController_Raid();


protected:
    virtual void BeginPlay() override;
    virtual void OnPossess(APawn* InPawn) override;

    virtual void PlayerTick(float DeltaTime) override;

    virtual void SetupInputComponent() override;
    virtual void ApplyCursorVisibleInputMode() override;

    //캐릭터 뒤를 가리는 건물이나 벽 등을 찾아내는 함수
    void UpdateBuildingOcclusion();
    
    // 캐릭터 가려진 것 반투명
    void ApplyFloorOcclusion(AActor* Actor);

    void RestoreFloorsNotInCurrentFrame();

    TSet<TWeakObjectPtr<AActor>> CurrentOccludedActors;
    TMap<UPrimitiveComponent*, TArray<UMaterialInterface*>> SavedMaterials;

    // 반투명 전용 머티리얼
    UPROPERTY(EditDefaultsOnly, Category = "Occlusion")
    UMaterialInterface* OcclusionMaterial;

    // 조절값
    UPROPERTY(EditAnywhere, Category = "Occlusion")
    float OccludedOpacity = 0.3f;

    UPROPERTY(EditAnywhere, Category = "Occlusion")
    float TraceUpOffset = 60.f;   // 캐릭터 발바닥 말고 약간 위로

    UPROPERTY(EditAnywhere, Category = "Occlusion")
    TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;
private:
    void OnInteract();

    bool TraceInteractTarget(FHitResult& OutHit) const;

public:
    //서브레벨 불러오기
    UFUNCTION(BlueprintCallable)
    void RequestSetBuildingVisible(FName LevelName, bool bVisible);

    UFUNCTION(Client, Reliable)
    void Client_ShowRaidResult(bool bSurvived);

    UFUNCTION(Client, Reliable)
    void Client_SetRaidStartProgress(int32 InLevel, int32 InCurrentExp, int32 InExpToNextLevel);

    //상호작용 multicast만들어야함
    UFUNCTION(Server, Reliable)
    void ServerInteract();

    UFUNCTION(Server, Reliable)
    void ServerSetRaidPhase(ENRaidPhase p_RaidPhase);

    UFUNCTION(Server, Reliable)
    void Server_RequestReturnToHideout(bool bSurvived);

private:
    void CaptureRaidStartProgress();
    void ShowRaidResultAfterDelay(bool bSurvived);
    void ShowRaidResult(bool bSurvived);
    void ConfigureGameOverContinueButton() const;
    void SetupGameOverWidgetResult(int32 SavedStartLevel, int32 SavedStartExp, int32 SavedStartExpToNextLevel, int32 FinalLevel, int32 FinalExp, int32 FinalExpToNextLevel) const;
    void TriggerRaidBGMFadeOut() const;

    UFUNCTION()
    void HandleGameOverContinue();

private:
    //Interact
    UPROPERTY(EditDefaultsOnly, Category = "Neon|Interact")
    float InteractDistance = 350.f;

    UPROPERTY(EditDefaultsOnly, Category = "Neon|Interact")
    TEnumAsByte<ECollisionChannel> InteractTraceChannel = ECC_Visibility;

    UPROPERTY(EditDefaultsOnly, Category = "Neon|UI")
    TSubclassOf<UUserWidget> GameOverWidgetClass;

    UPROPERTY()
    TObjectPtr<UUserWidget> GameOverWidgetInstance;

    bool bRaidStartProgressCaptured = false;
    bool bRaidStartProgressSyncedFromSave = false;
    bool bRaidResultVisible = false;
    bool bReturnToHideoutRequested = false;
    bool bPendingRaidResultSurvived = false;

    FTimerHandle RaidResultDelayTimerHandle;

    int32 RaidStartLevel = 1;
    int32 RaidStartExp = 0;
    int32 RaidStartExpToNextLevel = 100;

};
