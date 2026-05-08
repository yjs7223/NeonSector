// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "GameFramework/Character.h"
#include "NInteractable.generated.h"

UINTERFACE(MinimalAPI)
class UNInteractable : public UInterface
{
    GENERATED_BODY()
};

class PROJECT_N_API INInteractable
{
    GENERATED_BODY()

public:
    //상호작용
    virtual void Interact(class ACharacter* Player) = 0;

};