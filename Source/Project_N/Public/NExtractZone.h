// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "NExtractZone.generated.h"

class UBoxComponent;
class UNiagaraComponent;

// HoldTime  > 0  →  Start  (카운트 시작)
// HoldTime == 0  →  Show   (UI 표시, 인원 업데이트만)
// HoldTime ==-1  →  Cancel (카운트 초기화, UI 유지)
// HoldTime ==-2  →  Hide   (아무도 없음, UI 숨김)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnExtractStateChanged, float, HoldTime, int32, PlayerCount, int32, RequiredCount);

UCLASS()
class PROJECT_N_API ANExtractZone : public AActor
{
    GENERATED_BODY()

public:
    ANExtractZone();

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

public:
    UFUNCTION(BlueprintCallable)
    void UpdateRequiredEscapeCount();

protected:

    //필수 탈출 인원
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Extract")
    int32 RequiredEscapeCount = 0;

    //탈출 인원의 이름
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Extract")
    int32 EscapeID = 0;

    //탈출 여부
    UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Extract")
    bool bIsEscaping = false;

    //탈출할 플레이어
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extract")
    TArray<TObjectPtr<ACharacter>> EscapingPlayers;

   
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extract")
    FTimerHandle EscapeTimerHandle;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extract")
    FTimerHandle EscapeCountTimerHandle;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extract")
    FTimerHandle DelayHandle;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Extract")
    bool RaidFinish = false;

    //탈출구 나이아가라 초록색 연기
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UNiagaraComponent> NiagaraFX;

    //탈출구 박스 콜리전
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UBoxComponent> Box;

    //탈출까지 남은 시간
    UPROPERTY(EditAnywhere, Category = "N|Extract")
    float ExtractHoldTime = 5.0f;

    UFUNCTION()
    void OnBoxBegin(UPrimitiveComponent* Overlapped, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
        const FHitResult& SweepResult);

    UFUNCTION()
    void OnBoxEnd(UPrimitiveComponent* Overlapped, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
    //탈출구 활성화
    UFUNCTION(BlueprintCallable)
    void ActivateEscapePoint();

    // 이 탈출구를 맵 위젯에 표시해야 하는지 반환
    UFUNCTION(BlueprintCallable, Category = "Map")
    bool IsMapMarkerActive() const { return bExtractActive; }

    // 미니맵/전체 맵 마커 아이콘이 사용할 월드 위치
    UFUNCTION(BlueprintCallable, Category = "Map")
    FVector GetMapMarkerLocation() const { return GetActorLocation() + MapMarkerOffset; }

    // Spawn1 같은 PlayerStart 태그와 이 존을 연결하는 스폰 태그
    UFUNCTION(BlueprintCallable, Category = "Spawn")
    FName GetSpawnTag() const { return SpawnTag; }

    // 이 존을 활성화할 PlayerStart의 Spawn 태그와 같은 값으로 설정합
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Spawn")
    FName SpawnTag = NAME_None;

    // 맵 아이콘을 액터 원점이 아닌 위치에 표시하고 싶을 때 사용하는 오프셋
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Map")
    FVector MapMarkerOffset = FVector::ZeroVector;

    UPROPERTY(ReplicatedUsing = OnRep_ExtractActive)
    bool bExtractActive = false;

    UFUNCTION()
    void OnRep_ExtractActive();

    //탈출구 비활성화
    UFUNCTION(BlueprintCallable)
    void DeActivateEscapePoint();

    //탈출구 안의 인원 확인하는 함수
    UFUNCTION(BlueprintCallable)
    void CheckEscapePlayer();

    //탈출 시작(카운트)
    void StartExtract();
    
    //탈출 취소(카운트 초기화)
    void CancelExtract();

    //탈출 완료
    void CompleteExtract();

    // ── Multicast RPC ─────────────────────────────────────────
    UFUNCTION(NetMulticast, Reliable)
    void Multicast_OnExtractStateChanged(float HoldTime, int32 PlayerCount, int32 InRequiredCount);

    // ── HUDWidget에서 바인딩할 델리게이트 ────────────────────
    UPROPERTY(BlueprintAssignable, Category = "Extract|UI")
    FOnExtractStateChanged OnExtractStateChanged;
};
