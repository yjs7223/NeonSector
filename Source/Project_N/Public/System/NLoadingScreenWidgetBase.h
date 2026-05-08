#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NLoadingScreenWidgetBase.generated.h"

UENUM(BlueprintType)
enum class ENLoadingScreenType : uint8
{
    Default UMETA(DisplayName = "Default"),
    MenuToHideout UMETA(DisplayName = "Menu To Hideout"),
    HideoutToRaid UMETA(DisplayName = "Hideout To Raid"),
    RaidToHideout UMETA(DisplayName = "Raid To Hideout")
};

UCLASS(Abstract)
class PROJECT_N_API UNLoadingScreenWidgetBase : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Loading")
    virtual void OpenWidget(ENLoadingScreenType InLoadingType);

    UFUNCTION(BlueprintCallable, Category = "Loading")
    virtual void CloseWidget();

    UFUNCTION(BlueprintCallable, Category = "Loading")
    ENLoadingScreenType GetLoadingScreenType() const { return CurrentLoadingType; }

protected:
    UPROPERTY(BlueprintReadOnly, Category = "Loading")
    ENLoadingScreenType CurrentLoadingType = ENLoadingScreenType::Default;
};
