#include "NHideoutRaidStartZone.h"

#include "Components/BillboardComponent.h"
#include "Components/BoxComponent.h"
#include "NPlayerState.h"
#include "PlayerCharacter.h"
#include "PlayerController/NPlayerController_Hideout.h"

ANHideoutRaidStartZone::ANHideoutRaidStartZone()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetBoxExtent(FVector(200.f, 200.f, 150.f));

	Billboard = CreateDefaultSubobject<UBillboardComponent>(TEXT("Billboard"));
	Billboard->SetupAttachment(SceneRoot);
}

void ANHideoutRaidStartZone::BeginPlay()
{
	Super::BeginPlay();

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ANHideoutRaidStartZone::HandleZoneBeginOverlap);
		TriggerBox->OnComponentEndOverlap.AddDynamic(this, &ANHideoutRaidStartZone::HandleZoneEndOverlap);
	}
}

void ANHideoutRaidStartZone::HandleZoneBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!HasAuthority() || !IsHideoutRaidLobbyAvailable())
	{
		return;
	}

	APlayerCharacter* OverlappedPlayerCharacter = Cast<APlayerCharacter>(OtherActor);
	if (!OverlappedPlayerCharacter)
	{
		return;
	}

	if (ANPlayerState* PlayerState = OverlappedPlayerCharacter->GetPlayerState<ANPlayerState>())
	{
		UE_LOG(LogTemp, Log,
			TEXT("[RaidStartZone]BeginOverlap: Zone=%s Player=%s PlayerId=%s DisplayName=%s"),
			*GetName(),
			*GetNameSafe(OverlappedPlayerCharacter),
			*PlayerState->GetLocalPlayerId(),
			*PlayerState->ProfileData.DisplayName);
	}

	AddParticipant(OverlappedPlayerCharacter);
}

void ANHideoutRaidStartZone::HandleZoneEndOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	if (!HasAuthority())
	{
		return;
	}

	APlayerCharacter* OverlappedPlayerCharacter = Cast<APlayerCharacter>(OtherActor);
	if (!OverlappedPlayerCharacter)
	{
		return;
	}

	if (ANPlayerState* PlayerState = OverlappedPlayerCharacter->GetPlayerState<ANPlayerState>())
	{
		UE_LOG(LogTemp, Log,
			TEXT("[RaidStartZone]EndOverlap: Zone=%s Player=%s PlayerId=%s DisplayName=%s"),
			*GetName(),
			*GetNameSafe(OverlappedPlayerCharacter),
			*PlayerState->GetLocalPlayerId(),
			*PlayerState->ProfileData.DisplayName);
	}

	RemoveParticipant(OverlappedPlayerCharacter);
}

void ANHideoutRaidStartZone::AddParticipant(APlayerCharacter* InPlayerCharacter)
{
	if (!InPlayerCharacter)
	{
		return;
	}

	ANPlayerState* PlayerState = InPlayerCharacter->GetPlayerState<ANPlayerState>();
	if (!PlayerState)
	{
		return;
	}

	if (!PlayerState->IsHideoutPhase())
	{
		return;
	}

	PruneInvalidParticipants();
	Participants.AddUnique(PlayerState);

	UE_LOG(LogTemp, Log,
		TEXT("[RaidStartZone]AddParticipant: Zone=%s PlayerId=%s DisplayName=%s ParticipantCount=%d"),
		*GetName(),
		*PlayerState->GetLocalPlayerId(),
		*PlayerState->ProfileData.DisplayName,
		Participants.Num());

	const FHideoutRaidLobbySnapshot Snapshot = BuildLobbySnapshot();
	SendOpenUIToParticipant(PlayerState, Snapshot);
	SendUpdateToParticipants(Snapshot);
}

void ANHideoutRaidStartZone::RemoveParticipant(APlayerCharacter* InPlayerCharacter)
{
	if (!InPlayerCharacter)
	{
		return;
	}

	ANPlayerState* PlayerState = InPlayerCharacter->GetPlayerState<ANPlayerState>();
	if (!PlayerState)
	{
		return;
	}

	SendCloseUIToParticipant(PlayerState);
	RemoveParticipantByPlayerState(PlayerState);
}

void ANHideoutRaidStartZone::RemoveParticipantByPlayerState(ANPlayerState* PlayerState)
{
	if (!PlayerState)
	{
		return;
	}

	Participants.Remove(PlayerState);
	UE_LOG(LogTemp, Log,
		TEXT("[RaidStartZone]RemoveParticipant: Zone=%s PlayerId=%s DisplayName=%s RemainingCount=%d"),
		*GetName(),
		*PlayerState->GetLocalPlayerId(),
		*PlayerState->ProfileData.DisplayName,
		Participants.Num());
	RebuildAndBroadcastLobbySnapshot();
}

void ANHideoutRaidStartZone::RebuildAndBroadcastLobbySnapshot()
{
	PruneInvalidParticipants();

	if (Participants.Num() <= 0)
	{
		return;
	}

	const FHideoutRaidLobbySnapshot Snapshot = BuildLobbySnapshot();
	SendUpdateToParticipants(Snapshot);
}

void ANHideoutRaidStartZone::SendOpenUIToParticipant(ANPlayerState* PlayerState, const FHideoutRaidLobbySnapshot& Snapshot)
{
	if (!PlayerState)
	{
		return;
	}

	ANPlayerController_Hideout* HideoutPC = Cast<ANPlayerController_Hideout>(PlayerState->GetPlayerController());
	if (!HideoutPC)
	{
		return;
	}

	HideoutPC->Client_OpenRaidStartLobby(this, Snapshot);
}

void ANHideoutRaidStartZone::SendUpdateToParticipants(const FHideoutRaidLobbySnapshot& Snapshot)
{
	for (ANPlayerState* PlayerState : Participants)
	{
		if (!PlayerState)
		{
			continue;
		}

		ANPlayerController_Hideout* HideoutPC = Cast<ANPlayerController_Hideout>(PlayerState->GetPlayerController());
		if (!HideoutPC)
		{
			continue;
		}

		HideoutPC->Client_UpdateRaidStartLobby(Snapshot);
	}
}

void ANHideoutRaidStartZone::SendCloseUIToParticipant(ANPlayerState* PlayerState)
{
	if (!PlayerState)
	{
		return;
	}

	ANPlayerController_Hideout* HideoutPC = Cast<ANPlayerController_Hideout>(PlayerState->GetPlayerController());
	if (!HideoutPC)
	{
		return;
	}

	HideoutPC->Client_CloseRaidStartLobby(this);
}

void ANHideoutRaidStartZone::PruneInvalidParticipants()
{
	Participants.RemoveAll([](const TObjectPtr<ANPlayerState>& PlayerState)
	{
		return !IsValid(PlayerState) || !IsValid(PlayerState->GetPlayerController());
	});
}

bool ANHideoutRaidStartZone::IsHideoutRaidLobbyAvailable() const
{
	for (ANPlayerState* PlayerState : Participants)
	{
		if (PlayerState && !PlayerState->IsHideoutPhase())
		{
			return false;
		}
	}

	return true;
}

FHideoutRaidLobbySnapshot ANHideoutRaidStartZone::BuildLobbySnapshot() const
{
	FHideoutRaidLobbySnapshot Snapshot;
	Snapshot.Zone = const_cast<ANHideoutRaidStartZone*>(this);
	Snapshot.RaidId = RaidId;
	Snapshot.RaidDisplayName = RaidDisplayName;
	Snapshot.RaidZoneName = RaidZoneName;
	Snapshot.RaidPreviewImage = RaidPreviewImage;
	Snapshot.RaidMapIndex = RaidMapIndex;
	Snapshot.MaxPlayers = MaxPlayers;

	for (ANPlayerState* PlayerState : Participants)
	{
		if (!PlayerState)
		{
			continue;
		}

		FHideoutRaidLobbyPlayerEntry Entry;
		Entry.PlayerId = PlayerState->GetLocalPlayerId();
		Entry.DisplayName = PlayerState->ProfileData.DisplayName.IsEmpty()
			? PlayerState->GetPlayerName()
			: PlayerState->ProfileData.DisplayName;
		Entry.bInsideZone = true;
		Entry.bReady = true;

		if (APlayerController* PC = PlayerState->GetPlayerController())
		{
			Entry.bIsHost = PC->IsLocalController();
		}

		Snapshot.Players.Add(MoveTemp(Entry));
	}

	return Snapshot;
}
