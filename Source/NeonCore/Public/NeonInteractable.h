// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "NeonInteractable.generated.h"

USTRUCT(BlueprintType)
struct FInteractContext
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    TObjectPtr<APawn> InstigatorPawn = nullptr;

    UPROPERTY(BlueprintReadOnly)
    FVector HitLocation = FVector::ZeroVector;

    UPROPERTY(BlueprintReadOnly)
    FVector HitNormal = FVector::UpVector;
};

// This class does not need to be modified.
UINTERFACE(MinimalAPI, BlueprintType)
class UNeonInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class NEONCORE_API INeonInteractable
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
    /** 서버에서만 호출하는 것을 권장(권한 판정 포함) */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "N|Interact")
    bool Interact(const FInteractContext& Context);

    /** 인터랙트 가능 여부(클라 하이라이트/툴팁 등에 사용 가능) */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "N|Interact")
    bool CanInteract(const FInteractContext& Context) const;

    /** UI 표시용 이름/문구 */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "N|Interact")
    FText GetInteractText(const FInteractContext& Context) const;
	
};
