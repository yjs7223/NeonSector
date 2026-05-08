#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "NItemDefinition.h"
#include "NLootTypes.generated.h"


USTRUCT(BlueprintType)
struct FLootTableRow : public FTableRowBase
{
    GENERATED_BODY()

public:

   // 생성될 아이템 최소 개수
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 MinLootEntryCount = 1;

    // 생성될 아이템 최대 개수
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 MaxLootEntryCount = 3;

    //생성 종류 최소 갯수
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 MinQuantity = 1;

    //생성 종류 최대 개수
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 MaxQuantity = 1;

    //상자에서 등장하는 아이템
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<ENItemType> PossibleItems;

    //타입 가중치
    UPROPERTY(EditAnywhere)
    TArray<float> TypeWeights;
};