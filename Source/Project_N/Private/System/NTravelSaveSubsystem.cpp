#include "System/NTravelSaveSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "NeonCoreTypes.h"
#include "NPlayerState.h"

namespace
{
	bool IsValidTravelPlayerId(const FString& PlayerId)
	{
		return !PlayerId.IsEmpty() && PlayerId != NONE_PLAYERKEY;
	}
}

void UNTravelSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UNTravelSaveSubsystem::Deinitialize()
{
	ResetContext();
	Super::Deinitialize();
}

void UNTravelSaveSubsystem::RequestTravelWithSave(const FString& TravelURL)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TravelSave]RequestTravelWithSave blocked: World is null"));
		return;
	}

	if (TravelURL.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[TravelSave]RequestTravelWithSave blocked: TravelURL is empty"));
		return;
	}

	if (Context.Phase == ETravelSavePhase::Completed || Context.Phase == ETravelSavePhase::Failed)
	{
		UE_LOG(LogTemp, Log, TEXT("[TravelSave]RequestTravelWithSave: Reset stale terminal phase=%d"), static_cast<int32>(Context.Phase));
		ResetContext();
	}

	if (Context.Phase == ETravelSavePhase::Loading && Context.PendingLoadPlayers.Num() == 0)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[TravelSave]RequestTravelWithSave: Reset stale loading phase. CompletedLoads=%d"),
			Context.CompletedLoadPlayers.Num());
		ResetContext();
	}

	if (IsBusy())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[TravelSave]RequestTravelWithSave blocked: Phase=%d PendingSave=%d PendingLoad=%d URL=%s"),
			static_cast<int32>(Context.Phase),
			Context.PendingSavePlayers.Num(),
			Context.PendingLoadPlayers.Num(),
			*TravelURL);
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[TravelSave]RequestTravelWithSave: URL=%s"), *TravelURL);
	BeginSavePhase(World, TravelURL);
}

void UNTravelSaveSubsystem::ConfirmTravel()
{
	if (Context.Phase != ETravelSavePhase::Travelling)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TravelSave]ConfirmTravel ignored: Phase=%d"), static_cast<int32>(Context.Phase));
		return;
	}

	if (UWorld* World = GetWorld())
	{
		UE_LOG(LogTemp, Log, TEXT("[TravelSave]ConfirmTravel: BeginTravel URL=%s"), *Context.TravelURL);
		BeginTravel(World);
	}
}

void UNTravelSaveSubsystem::BeginLoadPhase(UWorld* World)
{
	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TravelSave]BeginLoadPhase blocked: World is null"));
		return;
	}

	if (Context.Phase != ETravelSavePhase::Loading)
	{
		Context.PendingLoadPlayers.Empty();
		Context.CompletedLoadPlayers.Empty();
		Context.bHasFailure = false;
		MarkPhase(ETravelSavePhase::Loading);
	}

	UE_LOG(LogTemp, Log,
		TEXT("[TravelSave]BeginLoadPhase: Phase=%d ExistingPending=%d ExistingCompleted=%d"),
		static_cast<int32>(Context.Phase),
		Context.PendingLoadPlayers.Num(),
		Context.CompletedLoadPlayers.Num());

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		ANPlayerState* PS = PC ? PC->GetPlayerState<ANPlayerState>() : nullptr;
		if (!PS)
		{
			continue;
		}

		const FString PlayerId = PS->GetLocalPlayerId();
		if (!IsValidTravelPlayerId(PlayerId))
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[TravelSave]BeginLoadPhase: Skip player with invalid PlayerId=%s Controller=%s"),
				*PlayerId,
				PC ? *PC->GetName() : TEXT("None"));
			continue;
		}

		if (!Context.CompletedLoadPlayers.Contains(PlayerId))
		{
			const bool bAlreadyPending = Context.PendingLoadPlayers.Contains(PlayerId);
			if (!bAlreadyPending)
			{
				Context.PendingLoadPlayers.Add(PlayerId);
				UE_LOG(LogTemp, Log, TEXT("[TravelSave]BeginLoadPhase: PendingLoad += %s"), *PlayerId);
				PS->Request_LoadPlayerDataForTravel();
			}
		}
	}
}

void UNTravelSaveSubsystem::NotifyPlayerSaveFinished(const FString& PlayerId, bool bSuccess)
{
	if (Context.Phase != ETravelSavePhase::Saving)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[TravelSave]NotifyPlayerSaveFinished ignored: Phase=%d PlayerId=%s Success=%d"),
			static_cast<int32>(Context.Phase),
			*PlayerId,
			bSuccess ? 1 : 0);
		return;
	}

	UE_LOG(LogTemp, Log,
		TEXT("[TravelSave]NotifyPlayerSaveFinished: PlayerId=%s Success=%d PendingBefore=%d"),
		*PlayerId,
		bSuccess ? 1 : 0,
		Context.PendingSavePlayers.Num());
	Context.PendingSavePlayers.Remove(PlayerId);

	if (!bSuccess)
	{
		Context.bHasFailure = true;
		MarkPhase(ETravelSavePhase::Failed);
		return;
	}

	Context.CompletedSavePlayers.Add(PlayerId);

	if (Context.PendingSavePlayers.Num() == 0 && !Context.bHasFailure)
	{
		UE_LOG(LogTemp, Log, TEXT("[TravelSave]NotifyPlayerSaveFinished: All saves completed. Waiting for confirm. URL=%s"), *Context.TravelURL);
		MarkPhase(ETravelSavePhase::Travelling);
		OnTravelSaveReady.Broadcast();
	}
}

void UNTravelSaveSubsystem::NotifyPlayerLoadFinished(const FString& PlayerId, bool bSuccess)
{
	if (Context.Phase != ETravelSavePhase::Loading)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[TravelSave]NotifyPlayerLoadFinished ignored: Phase=%d PlayerId=%s Success=%d"),
			static_cast<int32>(Context.Phase),
			*PlayerId,
			bSuccess ? 1 : 0);
		return;
	}

	UE_LOG(LogTemp, Log,
		TEXT("[TravelSave]NotifyPlayerLoadFinished: PlayerId=%s Success=%d PendingBefore=%d"),
		*PlayerId,
		bSuccess ? 1 : 0,
		Context.PendingLoadPlayers.Num());
	Context.PendingLoadPlayers.Remove(PlayerId);

	if (!bSuccess)
	{
		Context.bHasFailure = true;
		MarkPhase(ETravelSavePhase::Failed);
		OnTravelLoadingChanged.Broadcast(false);
		return;
	}

	Context.CompletedLoadPlayers.Add(PlayerId);

	if (Context.PendingLoadPlayers.Num() == 0 && !Context.bHasFailure)
	{
		UE_LOG(LogTemp, Log, TEXT("[TravelSave]NotifyPlayerLoadFinished: All loads completed. Reset context."));
		MarkPhase(ETravelSavePhase::Completed);
		OnTravelLoadingChanged.Broadcast(false);
		ResetContext();
	}
}

bool UNTravelSaveSubsystem::IsBusy() const
{
	return Context.Phase == ETravelSavePhase::Saving
		|| Context.Phase == ETravelSavePhase::Travelling
		|| Context.Phase == ETravelSavePhase::Loading;
}

bool UNTravelSaveSubsystem::IsLoadingAfterTravel() const
{
	return Context.Phase == ETravelSavePhase::Loading;
}

void UNTravelSaveSubsystem::BeginSavePhase(UWorld* World, const FString& TravelURL)
{
	ResetContext();

	Context.TravelURL = TravelURL;
	MarkPhase(ETravelSavePhase::Saving);
	UE_LOG(LogTemp, Log, TEXT("[TravelSave]BeginSavePhase: URL=%s"), *TravelURL);

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		ANPlayerState* PS = PC ? PC->GetPlayerState<ANPlayerState>() : nullptr;
		if (!PS)
		{
			continue;
		}

		const FString PlayerId = PS->GetLocalPlayerId();
		if (!IsValidTravelPlayerId(PlayerId))
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[TravelSave]BeginSavePhase: Skip player with invalid PlayerId=%s Controller=%s"),
				*PlayerId,
				PC ? *PC->GetName() : TEXT("None"));
			continue;
		}

		Context.PendingSavePlayers.Add(PlayerId);
		UE_LOG(LogTemp, Log, TEXT("[TravelSave]BeginSavePhase: PendingSave += %s"), *PlayerId);
		PS->Request_SavePlayerDataForTravel();
	}

	if (Context.PendingSavePlayers.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[TravelSave]BeginSavePhase failed: no pending save players for URL=%s"), *TravelURL);
		Context.bHasFailure = true;
		MarkPhase(ETravelSavePhase::Failed);
	}
}

void UNTravelSaveSubsystem::BeginTravel(UWorld* World)
{
	MarkPhase(ETravelSavePhase::Travelling);
	OnTravelLoadingChanged.Broadcast(true);
	UE_LOG(LogTemp, Warning,
		TEXT("[TravelSave]BeginTravel: URL=%s NetMode=%d"),
		*Context.TravelURL,
		World ? static_cast<int32>(World->GetNetMode()) : -1);
	World->ServerTravel(Context.TravelURL, false);
}

void UNTravelSaveSubsystem::MarkPhase(ETravelSavePhase NewPhase)
{
	Context.Phase = NewPhase;
	UE_LOG(LogTemp, Log,
		TEXT("[TravelSave]MarkPhase: Phase=%d URL=%s PendingSave=%d PendingLoad=%d CompletedSave=%d CompletedLoad=%d Failure=%d"),
		static_cast<int32>(NewPhase),
		*Context.TravelURL,
		Context.PendingSavePlayers.Num(),
		Context.PendingLoadPlayers.Num(),
		Context.CompletedSavePlayers.Num(),
		Context.CompletedLoadPlayers.Num(),
		Context.bHasFailure ? 1 : 0);
	OnTravelPhaseChanged.Broadcast(NewPhase, Context.TravelURL);
}

void UNTravelSaveSubsystem::ResetContext()
{
	Context = FTravelSaveContext();
}
