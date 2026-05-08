#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NHideoutRaidTypes.h"
#include "NHideoutRaidStartZone.generated.h"

class UBoxComponent;
class UBillboardComponent;
class APlayerCharacter;
class ANPlayerState;
class UTexture2D;

UCLASS()
class PROJECT_N_API ANHideoutRaidStartZone : public AActor
{
	GENERATED_BODY()

public:
	ANHideoutRaidStartZone();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleZoneBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UFUNCTION()
	void HandleZoneEndOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	void AddParticipant(APlayerCharacter* PlayerCharacter);
	void RemoveParticipant(APlayerCharacter* PlayerCharacter);
	void RemoveParticipantByPlayerState(ANPlayerState* PlayerState);
	void RebuildAndBroadcastLobbySnapshot();
	void SendOpenUIToParticipant(ANPlayerState* PlayerState, const FHideoutRaidLobbySnapshot& Snapshot);
	void SendUpdateToParticipants(const FHideoutRaidLobbySnapshot& Snapshot);
	void SendCloseUIToParticipant(ANPlayerState* PlayerState);
	void PruneInvalidParticipants();
	bool IsHideoutRaidLobbyAvailable() const;
	FHideoutRaidLobbySnapshot BuildLobbySnapshot() const;

protected:
	UPROPERTY(VisibleAnywhere, Category = "RaidLobby")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "RaidLobby")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, Category = "RaidLobby")
	TObjectPtr<UBillboardComponent> Billboard;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RaidLobby")
	FName RaidId = TEXT("Raid_Default");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RaidLobby")
	FText RaidDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RaidLobby")
	FText RaidZoneName = FText::FromString(TEXT("EXTRACTION ZONE #3"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RaidLobby")
	TSoftObjectPtr<UTexture2D> RaidPreviewImage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RaidLobby", meta = (ClampMin = "0"))
	int32 RaidMapIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RaidLobby", meta = (ClampMin = "1"))
	int32 MaxPlayers = 2;

	UPROPERTY()
	TArray<TObjectPtr<ANPlayerState>> Participants;
};
