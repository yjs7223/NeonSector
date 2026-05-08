// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "NBossZone.generated.h"

class UBoxComponent;
class UNiagaraComponent;

UENUM(BlueprintType)
enum class EBossZoneType : uint8
{
    Enter UMETA(DisplayName = "Enter"),
    Exit UMETA(DisplayName = "Exit")
};

// HoldTime  > 0  →  Start  (카운트 시작)
// HoldTime == 0  →  Show   (UI 표시, 인원 업데이트만)
// HoldTime ==-1  →  Cancel (카운트 초기화, UI 유지)
// HoldTime ==-2  →  Hide   (아무도 없음, UI 숨김)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnBossZoneStateChanged, float, HoldTime, int32, PlayerCount, EBossZoneType, ZoneType);

UCLASS()
class PROJECT_N_API ANBossZone : public AActor
{
    GENERATED_BODY()

public:
    // Sets default values for this actor's properties
    ANBossZone();

public:
    virtual void Tick(float DeltaTime) override;

protected:
    // Called when the game starts or when spawned
    virtual void BeginPlay() override;


    // 콜리전
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UBoxComponent> Box;

    //보스방 나이아가라 빨간색 연기
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UNiagaraComponent> NiagaraFX;

    // 들어온 플레이어
    UPROPERTY()
    TArray<ACharacter*> EnteredPlayers;

    // 상태
    UPROPERTY(ReplicatedUsing = OnRep_Transition)
    bool bIsTransition = false;

    UFUNCTION()
    void OnRep_Transition();

    // 보스 방 대기 시간 (5초)
    UPROPERTY(EditAnywhere)
    float BossEnterTime = 5.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BossZone")
    EBossZoneType ZoneType = EBossZoneType::Enter;

    FTimerHandle BossEnterTimerHandle;

    // 보스맵 서브레벨 이름
    UPROPERTY(EditAnywhere)
    FName BossLevelName;

    //보스맵으로 이동시킬 좌표값
    UPROPERTY(EditAnywhere)
    FVector BossSpawnLocation;

    UFUNCTION()
    void OnBoxBegin(UPrimitiveComponent* Overlapped, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
        const FHitResult& SweepResult);

    UFUNCTION()
    void OnBoxEnd(UPrimitiveComponent* Overlapped, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

    //보스방 진입
    void StartBossEnter();

    //보스방 진입 취소
    void CancelBossEnter();

    //보스방 진입 완료
    void CompleteBossEnter();

    //살아남은 인원 세기
    int32 GetAlivePlayerCount() const;

    //인원 수 최신화
    void RefreshEnteredPlayers();

    void CheckBossEnterCondition();

    FTimerHandle BossZoneCheckTimerHandle;

    // ── Multicast RPC ─────────────────────────────────────────
    UFUNCTION(NetMulticast, Reliable)
    void Multicast_OnBossZoneStateChanged(float HoldTime, int32 PlayerCount, EBossZoneType InZoneType);


public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    // SpawnTag가 현재 PlayerStart 태그와 일치할 때 이 보스존을 활성화
    UFUNCTION(BlueprintCallable, Category = "BossZone")
    void ActivateBossZone();

    // 이 보스존의 충돌, 나이아가라, 진행 중인 전환 상태를 비활성화
    UFUNCTION(BlueprintCallable, Category = "BossZone")
    void DeActivateBossZone();

    // 이 보스존을 맵 위젯에 표시해야 하는지 반환
    UFUNCTION(BlueprintCallable, Category = "Map")
    bool IsMapMarkerActive() const { return bBossZoneActive; }

    // 미니맵/전체 맵 마커 아이콘이 사용할 월드 위치
    UFUNCTION(BlueprintCallable, Category = "Map")
    FVector GetMapMarkerLocation() const { return GetActorLocation() + MapMarkerOffset; }

    // Spawn1 같은 PlayerStart 태그와 이 존을 연결하는 스폰 태그
    UFUNCTION(BlueprintCallable, Category = "Spawn")
    FName GetSpawnTag() const { return SpawnTag; }

    // 이 존을 활성화할 PlayerStart의 Spawn 태그와 같은 값으로 설정
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Spawn")
    FName SpawnTag = NAME_None;

    // 맵 아이콘을 액터 원점이 아닌 위치에 표시하고 싶을 때 사용하는 오프셋
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Map")
    FVector MapMarkerOffset = FVector::ZeroVector;

    // 충돌, 나이아가라, 맵 마커 표시 여부에 사용하는 복제된 활성 상태
    UPROPERTY(ReplicatedUsing = OnRep_BossZoneActive)
    bool bBossZoneActive = false;

    // 복제된 활성 상태를 로컬 충돌과 나이아가라 표시 상태에 적용
    UFUNCTION()
    void OnRep_BossZoneActive();

    // ── HUDWidget에서 바인딩할 델리게이트 ────────────────────
    UPROPERTY(BlueprintAssignable, Category = "Extract|UI")
    FOnBossZoneStateChanged OnBossZoneStateChanged;

};
