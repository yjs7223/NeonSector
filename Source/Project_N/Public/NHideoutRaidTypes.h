#pragma once

#include "CoreMinimal.h"
#include "NHideoutRaidTypes.generated.h"

class ANHideoutRaidStartZone;
class UTexture2D;

USTRUCT(BlueprintType)
struct PROJECT_N_API FHideoutRaidLobbyPlayerEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	FString PlayerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	bool bInsideZone = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	bool bReady = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	bool bIsHost = false;
};

USTRUCT(BlueprintType)
struct PROJECT_N_API FHideoutRaidLobbySnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	TObjectPtr<ANHideoutRaidStartZone> Zone = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	FName RaidId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	FText RaidDisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	FText RaidZoneName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	TSoftObjectPtr<UTexture2D> RaidPreviewImage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	int32 RaidMapIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	int32 MaxPlayers = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RaidLobby")
	TArray<FHideoutRaidLobbyPlayerEntry> Players;
};
