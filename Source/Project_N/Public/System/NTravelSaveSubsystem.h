#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NTravelSaveSubsystem.generated.h"

UENUM(BlueprintType)
enum class ETravelSavePhase : uint8
{
	Idle,
	Saving,
	Travelling,
	Loading,
	Completed,
	Failed
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnTravelLoadingChanged, bool);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnTravelPhaseChanged, ETravelSavePhase, const FString&);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTravelSaveReady);

USTRUCT()
struct FTravelSaveContext
{
	GENERATED_BODY()

	UPROPERTY()
	FString TravelURL;

	UPROPERTY()
	ETravelSavePhase Phase = ETravelSavePhase::Idle;

	UPROPERTY()
	TSet<FString> PendingSavePlayers;

	UPROPERTY()
	TSet<FString> CompletedSavePlayers;

	UPROPERTY()
	TSet<FString> PendingLoadPlayers;

	UPROPERTY()
	TSet<FString> CompletedLoadPlayers;

	UPROPERTY()
	bool bHasFailure = false;
};

UCLASS(BlueprintType)
class PROJECT_N_API UNTravelSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void RequestTravelWithSave(const FString& TravelURL);
	void BeginLoadPhase(UWorld* World);

	void NotifyPlayerSaveFinished(const FString& PlayerId, bool bSuccess);
	void NotifyPlayerLoadFinished(const FString& PlayerId, bool bSuccess);

	bool IsBusy() const;
	bool IsLoadingAfterTravel() const;
	const FTravelSaveContext& GetContext() const { return Context; }

	UFUNCTION(BlueprintCallable, Category = "Travel")
	void ConfirmTravel();

	FOnTravelLoadingChanged OnTravelLoadingChanged;
	FOnTravelPhaseChanged OnTravelPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Travel")
	FOnTravelSaveReady OnTravelSaveReady;

private:
	void BeginSavePhase(UWorld* World, const FString& TravelURL);
	void BeginTravel(UWorld* World);
	void MarkPhase(ETravelSavePhase NewPhase);
	void ResetContext();

private:
	FTravelSaveContext Context;
};
