#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NMenuActionSubsystem.generated.h"

class APlayerController;

UENUM(BlueprintType)
enum class EMenuFocusTarget : uint8
{
	None UMETA(DisplayName = "None"),
	TitleMainMenu UMETA(DisplayName = "Title Main Menu"),
	TitleSettings UMETA(DisplayName = "Title Settings"),
	InGamePauseMenu UMETA(DisplayName = "In-Game Pause Menu"),
	InGameSettings UMETA(DisplayName = "In-Game Settings")
};

DECLARE_MULTICAST_DELEGATE(FOnShowTitleMainPageRequested)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMenuFocusTargetRequested, EMenuFocusTarget)

UCLASS()
class PROJECT_N_API UNMenuActionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Project_N|UI")
	void RequestShowTitleMainPage();

	UFUNCTION(BlueprintCallable, Category = "Project_N|UI")
	void RequestOpenMainMenuLevel(UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category = "Project_N|UI")
	void RequestFocusTarget(EMenuFocusTarget FocusTarget);

	UFUNCTION(BlueprintCallable, Category = "Project_N|UI")
	void RequestQuit(UObject* WorldContextObject, APlayerController* OwningPlayer);

	FOnShowTitleMainPageRequested OnShowTitleMainPageRequested;
	FOnMenuFocusTargetRequested OnMenuFocusTargetRequested;
};
