#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NeonCoreTypes.generated.h"

#define NONE_PLAYERKEY "NonePlayerKey"

//게임 진행 관련
UENUM(BlueprintType)
enum class ENGamePhase : uint8
{
    None            UMETA(DisplayName = "None"),
    Hideout         UMETA(DisplayName = "Hideout"),
    Raid            UMETA(DisplayName = "Raid"),
    RaidResult      UMETA(DisplayName = "RaidResult"),
};

//레이드 상태 관련
UENUM(BlueprintType)
enum class ENRaidPhase : uint8
{
    None            UMETA(DisplayName = "None"),
    Waiting         UMETA(DisplayName = "Waiting"),
    InRaid          UMETA(DisplayName = "InRaid"),
    Extracting      UMETA(DisplayName = "Extracting"),
    TimeOut         UMETA(DisplayName = "TimeOut"),
    Result          UMETA(DisplayName = "Result"),
};


USTRUCT()
struct FRaidServerSnapshot
{
    GENERATED_BODY()

    UPROPERTY()
    ENRaidPhase Phase = ENRaidPhase::Waiting;

    UPROPERTY()
    bool extractEnter = false;

    // 필요하면 여기에 중요한 값 추가 (예: AliveCount, ExtractOpen 등)
};


USTRUCT(BlueprintType)
struct FPlayerProfileData
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    FString PlayerId = NONE_PLAYERKEY;

    UPROPERTY(BlueprintReadOnly)
    FString DisplayName = NONE_PLAYERKEY;

    UPROPERTY(BlueprintReadOnly)
    bool bIsReady = false;
};

UENUM(BlueprintType)
enum class EEquipmentEffectOp : uint8
{
    Add         UMETA(DisplayName = "Add"),
    Multiply    UMETA(DisplayName = "Multiply"),
    Override    UMETA(DisplayName = "Override"),
    Enable      UMETA(DisplayName = "Enable"),
};

USTRUCT(BlueprintType)
struct FEquipmentEffectEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EquipmentEffect")
    FGameplayTag EffectTag;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EquipmentEffect")
    EEquipmentEffectOp Operation = EEquipmentEffectOp::Add;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "EquipmentEffect")
    float Magnitude = 0.f;

    bool IsValid() const
    {
        return EffectTag.IsValid();
    }
};

USTRUCT(BlueprintType)
struct FEquipmentSummary
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Equipment")
    TArray<FEquipmentEffectEntry> Effects;

    UPROPERTY()
    TMap<FGameplayTag, float> AdditiveValues;

    UPROPERTY()
    TMap<FGameplayTag, float> Multipliers;

    UPROPERTY()
    TMap<FGameplayTag, float> OverrideValues;

    UPROPERTY()
    TSet<FGameplayTag> EnabledFlags;

    UPROPERTY(BlueprintReadOnly, Category = "Equipment")
    TArray<FName> WeaponIdsBySlot;

    void Reset()
    {
        Effects.Reset();
        AdditiveValues.Reset();
        Multipliers.Reset();
        OverrideValues.Reset();
        EnabledFlags.Reset();
        WeaponIdsBySlot.Reset();
    }
};
