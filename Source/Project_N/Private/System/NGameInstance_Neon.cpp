// Fill out your copyright notice in the Description page of Project Settings.


#include "System/NGameInstance_Neon.h"

#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "System/NCoopSubsystem.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineExternalUIInterface.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSubsystemUtils.h"
#include "Engine/LocalPlayer.h"
#include "MoviePlayer.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/EngineVersion.h"
#include "Misc/NetworkVersion.h"
#include "System/NTravelSaveSubsystem.h"
#include "NGameState.h"
#include "GameFramework/GameStateBase.h"
#include "NPlayerState.h"
#include "PlayerController/NPlayerController.h"
#include "PlayerController/NPlayerController_Hideout.h"
#include "PlayerCharacter.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "Engine/PendingNetGame.h"
#include "Async/Async.h"
#include "steam/steam_api.h"

namespace
{
    const FName NetDriverDef_Game(TEXT("GameNetDriver"));
    const FName NetDriverDef_Steam(TEXT("SteamGameNetDriver"));
    const FName NetDriverDef_Lan(TEXT("LanGameNetDriver"));
    const FName SessionKey_ServerTitle(TEXT("SERVER_TITLE"));
    const FName SessionKey_ProjectId(TEXT("PROJECT_ID"));
    const FName SessionKey_GamePhase(TEXT("GAME_PHASE"));
    const FName SessionKey_CurrentMap(TEXT("CURRENT_MAP"));
    const FName SessionKey_BuildVersion(TEXT("BUILD_VERSION"));
    const FName SessionKey_HostName(TEXT("HOST_NAME"));
    const FName SearchKey_Presence(TEXT("PRESENCE"));
    const FName SearchKey_Lobbies(TEXT("LOBBIES"));
    const FString SessionProjectIdValue(TEXT("Project_N"));
    const TCHAR* SteamUrlPrefix = TEXT("steam.");
    const ANSICHAR* SteamLobbyKeyP2PAddr = "P2PADDR";
    const ANSICHAR* SteamLobbyKeyP2PPort = "P2PPORT";

    FString GamePhaseToSessionValue(ENGamePhase Phase)
    {
        switch (Phase)
        {
        case ENGamePhase::Hideout:
            return TEXT("Hideout");
        case ENGamePhase::Raid:
            return TEXT("Raid");
        case ENGamePhase::RaidResult:
            return TEXT("RaidResult");
        default:
            return TEXT("None");
        }
    }

    ENGamePhase SessionValueToGamePhase(const FString& Value)
    {
        if (Value.Equals(TEXT("Hideout"), ESearchCase::IgnoreCase))
        {
            return ENGamePhase::Hideout;
        }
        if (Value.Equals(TEXT("Raid"), ESearchCase::IgnoreCase))
        {
            return ENGamePhase::Raid;
        }
        if (Value.Equals(TEXT("RaidResult"), ESearchCase::IgnoreCase))
        {
            return ENGamePhase::RaidResult;
        }

        return ENGamePhase::None;
    }
}

bool UNGameInstance_Neon::IsServerWorld(const UWorld* World)
{
    if (!World) return false;
    const ENetMode Mode = World->GetNetMode();
    return (Mode == NM_Standalone) || (Mode == NM_ListenServer) || (Mode == NM_DedicatedServer);
}

FString UNGameInstance_Neon::MakeTravelURL(const FString& MapPath, const FString& Options)
{
    if (Options.IsEmpty())
    {
        return MapPath;
    }
    return MapPath + TEXT("?") + Options;
}

ENLoadingScreenType UNGameInstance_Neon::ResolveLoadingScreenTypeFromURL(const FString& TravelURL) const
{
    if (TravelURL.Contains(RaidMapPath0) || TravelURL.Contains(RaidMapPath1) || TravelURL.Contains(RaidMapPath2))
    {
        return ENLoadingScreenType::HideoutToRaid;
    }

    if (TravelURL.Contains(HideoutMapPath))
    {
        return ENLoadingScreenType::RaidToHideout;
    }

    return ENLoadingScreenType::Default;
}

bool UNGameInstance_Neon::ShouldUseMoviePlayerLoadingScreen() const
{
    return false;
}

void UNGameInstance_Neon::ParsePendingSteamLobbyJoinFromCommandLine()
{
    PendingSteamLobbyId.Reset();
    PendingSteamDirectConnectAddress.Reset();
    bPendingSteamLobbyAutoJoin = false;
    bPendingSteamLobbySearchStarted = false;
    bPendingSteamInviteOverlayResolution = false;
    bPendingSteamOverlaySearchJoin = false;
    bPendingSteamDirectConnect = false;

    TCHAR ParsedConnectAddress[1024];
    if (FParse::Value(FCommandLine::Get(), TEXT("SteamConnectIP="), ParsedConnectAddress, UE_ARRAY_COUNT(ParsedConnectAddress)))
    {
        PendingSteamDirectConnectAddress = ParsedConnectAddress;
        bPendingSteamDirectConnect = !PendingSteamDirectConnectAddress.IsEmpty();

        UE_LOG(LogTemp, Log,
            TEXT("[SteamInvite] Pending direct connect parsed from command line. Address=%s Cmd=%s"),
            *PendingSteamDirectConnectAddress,
            FCommandLine::Get());
        return;
    }

    TArray<FString> CommandTokens;
    FString(FCommandLine::Get()).ParseIntoArrayWS(CommandTokens);

    for (int32 TokenIndex = 0; TokenIndex < CommandTokens.Num(); ++TokenIndex)
    {
        const FString& Token = CommandTokens[TokenIndex];
        if (Token.Equals(TEXT("+connect_lobby"), ESearchCase::IgnoreCase))
        {
            if (CommandTokens.IsValidIndex(TokenIndex + 1))
            {
                PendingSteamLobbyId = CommandTokens[TokenIndex + 1];
            }
            break;
        }

        if (Token.StartsWith(TEXT("+connect_lobby="), ESearchCase::IgnoreCase))
        {
            PendingSteamLobbyId = Token.RightChop(15);
            break;
        }
    }

    if (!PendingSteamLobbyId.IsEmpty())
    {
        bPendingSteamLobbyAutoJoin = true;
        UE_LOG(LogTemp, Log,
            TEXT("[SteamInvite] Pending lobby join parsed from command line. LobbyId=%s CommandLine=%s"),
            *PendingSteamLobbyId,
            FCommandLine::Get());
    }
}

bool UNGameInstance_Neon::TryJoinPendingSteamLobbyFromSearchResults()
{
    if (!bPendingSteamLobbyAutoJoin || PendingSteamLobbyId.IsEmpty() || !CachedSearch.IsValid())
    {
        return false;
    }

    for (int32 ResultIndex = 0; ResultIndex < CachedSearch->SearchResults.Num(); ++ResultIndex)
    {
        const FOnlineSessionSearchResult& SearchResult = CachedSearch->SearchResults[ResultIndex];
        const FString SessionId = SearchResult.GetSessionIdStr();

        if (!SessionId.Equals(PendingSteamLobbyId, ESearchCase::IgnoreCase))
        {
            continue;
        }

        UE_LOG(LogTemp, Log,
            TEXT("[SteamInvite] Pending lobby matched search result. LobbyId=%s ResultIndex=%d"),
            *PendingSteamLobbyId,
            ResultIndex);

        bPendingSteamLobbyAutoJoin = false;
        bPendingSteamLobbySearchStarted = false;
        PendingSteamLobbyId.Reset();
        JoinFoundSession(ResultIndex);
        return true;
    }

    return false;
}

bool UNGameInstance_Neon::TryStartPendingSteamLobbySearch(const TCHAR* Reason)
{
    if (!bPendingSteamLobbyAutoJoin || PendingSteamLobbyId.IsEmpty())
    {
        return false;
    }

    if (bPendingSteamLobbySearchStarted || SessionFlowState == EOnlineSessionFlowState::Finding)
    {
        UE_LOG(LogTemp, Log,
            TEXT("[SteamInvite] Pending lobby search already in progress. LobbyId=%s Reason=%s"),
            *PendingSteamLobbyId,
            Reason ? Reason : TEXT("Unknown"));
        return true;
    }

    UE_LOG(LogTemp, Log,
        TEXT("[SteamInvite] Starting pending lobby search. LobbyId=%s Reason=%s"),
        *PendingSteamLobbyId,
        Reason ? Reason : TEXT("Unknown"));

    bPendingSteamLobbySearchStarted = true;
    FindSessions(200);
    return true;
}

bool UNGameInstance_Neon::TryQueueSteamLobbyDirectConnect(const CSteamID& LobbyId, const TCHAR* Reason)
{
    ISteamMatchmaking* SteamMatchmakingPtr = SteamMatchmaking();
    if (!SteamMatchmakingPtr || !LobbyId.IsValid())
    {
        return false;
    }

    const FString P2PAddress = UTF8_TO_TCHAR(SteamMatchmakingPtr->GetLobbyData(LobbyId, SteamLobbyKeyP2PAddr));
    const FString P2PPortString = UTF8_TO_TCHAR(SteamMatchmakingPtr->GetLobbyData(LobbyId, SteamLobbyKeyP2PPort));
    const int32 P2PPort = FCString::Atoi(*P2PPortString);

    if (P2PAddress.IsEmpty() || P2PPort <= 0)
    {
        UE_LOG(LogTemp, Log,
            TEXT("[SteamInvite] Lobby direct connect data not ready. LobbyId=%llu Reason=%s P2PAddr=%s P2PPort=%s"),
            static_cast<uint64>(LobbyId.ConvertToUint64()),
            Reason ? Reason : TEXT("Unknown"),
            *P2PAddress,
            *P2PPortString);
        return false;
    }

    const FString ConnectAddress = FString::Printf(TEXT("%s%s:%d"), SteamUrlPrefix, *P2PAddress, P2PPort);
    UE_LOG(LogTemp, Log,
        TEXT("[SteamInvite] Lobby direct connect ready. LobbyId=%llu Reason=%s Address=%s"),
        static_cast<uint64>(LobbyId.ConvertToUint64()),
        Reason ? Reason : TEXT("Unknown"),
        *ConnectAddress);

    bPendingSteamLobbyAutoJoin = false;
    bPendingSteamLobbySearchStarted = false;
    bPendingSteamInviteOverlayResolution = false;
    bPendingSteamOverlaySearchJoin = false;
    PendingSteamLobbyId.Reset();

    QueuePendingSteamDirectConnect(ConnectAddress, TEXT("LobbyDirectConnect"));
    return true;
}

void UNGameInstance_Neon::CancelActiveFindSessionsForSteamInvite()
{
    if (!AcquireSessionApi())
    {
        return;
    }

    const bool bSearchInProgress = CachedSearch.IsValid() &&
        CachedSearch->SearchState == EOnlineAsyncTaskState::InProgress;

    if (SessionFlowState != EOnlineSessionFlowState::Finding && !bSearchInProgress)
    {
        return;
    }

    const bool bCancelRequested = SessionApi->CancelFindSessions();
    UE_LOG(LogTemp, Log,
        TEXT("[SteamInvite] Cancel active FindSessions before invite processing. Requested=%d FlowState=%d HasCachedSearch=%d"),
        bCancelRequested ? 1 : 0,
        static_cast<int32>(SessionFlowState),
        CachedSearch.IsValid() ? 1 : 0);

    if (FindHandle.IsValid())
    {
        SessionApi->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
        FindHandle.Reset();
    }

    if (CachedSearch.IsValid())
    {
        CachedSearch->SearchState = EOnlineAsyncTaskState::Failed;
    }

    CachedSearch.Reset();
    bFindRetryWithoutFilters = false;
    SetSessionFlowState(EOnlineSessionFlowState::None);
}

bool UNGameInstance_Neon::ExtractSteamConnectAddress(const FString& InConnectionURL, FString& OutConnectAddress) const
{
    OutConnectAddress.Reset();

    TCHAR ParsedConnectAddress[1024];
    if (!FParse::Value(*InConnectionURL, TEXT("SteamConnectIP="), ParsedConnectAddress, UE_ARRAY_COUNT(ParsedConnectAddress)))
    {
        return false;
    }

    OutConnectAddress = ParsedConnectAddress;
    return !OutConnectAddress.IsEmpty();
}

void UNGameInstance_Neon::QueuePendingSteamDirectConnect(const FString& ConnectAddress, const FString& SourceLabel)
{
    if (ConnectAddress.IsEmpty())
    {
        return;
    }

    PendingSteamDirectConnectAddress = ConnectAddress;
    bPendingSteamDirectConnect = true;

    UE_LOG(LogTemp, Log,
        TEXT("[SteamInvite] Pending direct connect queued. Source=%s Address=%s"),
        *SourceLabel,
        *PendingSteamDirectConnectAddress);

    RequestSteamInviteFlowPump(TEXT("QueuePendingSteamDirectConnect"));
}

bool UNGameInstance_Neon::TryStartPendingSteamDirectConnect()
{
    if (!bPendingSteamDirectConnect || PendingSteamDirectConnectAddress.IsEmpty())
    {
        return false;
    }

    if (!EnsureSteamLocalPlayerProfileReady(TEXT("TryStartPendingSteamDirectConnect")))
    {
        UE_LOG(LogTemp, Log,
            TEXT("[SteamInvite] Direct connect waiting for local player profile. Address=%s"),
            *PendingSteamDirectConnectAddress);
        return false;
    }

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC)
    {
        return false;
    }

    ApplyRuntimeNetDriverMode(ENRuntimeNetDriverMode::SteamOnline);

    bTravelLoadingActive = true;
    PendingLoadingScreenType = ENLoadingScreenType::MenuToHideout;
    if (ShouldUseMoviePlayerLoadingScreen())
    {
        BeginMoviePlayerLoadingScreen();
    }
    else
    {
        EnsureLoadingWidgetVisible();
    }

    const FString ConnectAddress = PendingSteamDirectConnectAddress;
    PendingSteamDirectConnectAddress.Reset();
    bPendingSteamDirectConnect = false;
    bPendingPostDirectConnectInitialization = true;

    UE_LOG(LogTemp, Log, TEXT("[SteamInvite] Direct ClientTravel start: %s"), *ConnectAddress);
    SetSessionFlowState(EOnlineSessionFlowState::Joined);
    PC->ClientTravel(ConnectAddress, ETravelType::TRAVEL_Absolute);
    return true;
}

bool UNGameInstance_Neon::IsValidPlayerProfile(const FPlayerProfileData& Profile) const
{
    return !Profile.PlayerId.IsEmpty() && Profile.PlayerId != TEXT("NonePlayerKey");
}

bool UNGameInstance_Neon::ResolveCurrentSteamLocalPlayerProfile(FPlayerProfileData& OutProfile) const
{
    if (const UNCoopSubsystem* CoopSubsystem = GetSubsystem<UNCoopSubsystem>())
    {
        const FPlayerProfileData ExistingProfile = CoopSubsystem->GetLocalPlayerProfile();
        if (IsValidPlayerProfile(ExistingProfile))
        {
            OutProfile = ExistingProfile;
        }
    }

    FString ResolvedPlayerId = OutProfile.PlayerId;
    FString ResolvedDisplayName = OutProfile.DisplayName;

    if (const TSharedPtr<const FUniqueNetId> NetId = GetNetId(); NetId.IsValid())
    {
        ResolvedPlayerId = NetId->ToString();
    }

    if (IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get())
    {
        if (IOnlineIdentityPtr Identity = OnlineSubsystem->GetIdentityInterface(); Identity.IsValid())
        {
            const FString NickName = Identity->GetPlayerNickname(0);
            if (!NickName.IsEmpty())
            {
                ResolvedDisplayName = NickName;
            }
        }
    }

    if (ResolvedPlayerId.IsEmpty() || ResolvedPlayerId == TEXT("NonePlayerKey"))
    {
        return false;
    }

    OutProfile.PlayerId = ResolvedPlayerId;
    OutProfile.DisplayName = ResolvedDisplayName.IsEmpty() || ResolvedDisplayName == TEXT("NonePlayerKey")
        ? ResolvedPlayerId
        : ResolvedDisplayName;
    return true;
}

bool UNGameInstance_Neon::EnsureSteamLocalPlayerProfileReady(const TCHAR* Reason)
{
    UNCoopSubsystem* CoopSubsystem = GetSubsystem<UNCoopSubsystem>();
    if (!CoopSubsystem)
    {
        return false;
    }

    const FPlayerProfileData ExistingProfile = CoopSubsystem->GetLocalPlayerProfile();
    if (IsValidPlayerProfile(ExistingProfile))
    {
        return true;
    }

    FPlayerProfileData ResolvedProfile;
    if (!ResolveCurrentSteamLocalPlayerProfile(ResolvedProfile))
    {
        UE_LOG(LogTemp, Log,
            TEXT("[SteamInvite] Local player profile not ready yet. Reason=%s"),
            Reason ? Reason : TEXT("Unknown"));
        return false;
    }

    CoopSubsystem->SetLocalPlayerProfile(ResolvedProfile);
    UE_LOG(LogTemp, Log,
        TEXT("[SteamInvite] Local player profile resolved. Reason=%s PlayerId=%s DisplayName=%s"),
        Reason ? Reason : TEXT("Unknown"),
        *ResolvedProfile.PlayerId,
        *ResolvedProfile.DisplayName);
    return true;
}

void UNGameInstance_Neon::RequestSteamInviteFlowPump(const TCHAR* Reason)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    UE_LOG(LogTemp, Verbose,
        TEXT("[SteamInvite] Request flow pump. Reason=%s PendingConnect=%d PendingPostInit=%d"),
        Reason ? Reason : TEXT("Unknown"),
        bPendingSteamDirectConnect ? 1 : 0,
        bPendingPostDirectConnectInitialization ? 1 : 0);

    if (!SteamInviteFlowPumpHandle.IsValid())
    {
        World->GetTimerManager().SetTimer(
            SteamInviteFlowPumpHandle,
            this,
            &UNGameInstance_Neon::PumpSteamInviteFlow,
            0.1f,
            true,
            0.0f);
    }
}

void UNGameInstance_Neon::PumpSteamInviteFlow()
{
    const bool bNeedsDirectConnect = bPendingSteamDirectConnect;
    const bool bNeedsPostInit = bPendingPostDirectConnectInitialization;

    if (bNeedsDirectConnect)
    {
        TryStartPendingSteamDirectConnect();
    }

    if (bNeedsPostInit)
    {
        TryFinalizePendingPostDirectConnectInitialization(TEXT("PumpSteamInviteFlow"));
    }

    if (!bPendingSteamDirectConnect && !bPendingPostDirectConnectInitialization)
    {
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().ClearTimer(SteamInviteFlowPumpHandle);
        }
    }
}

bool UNGameInstance_Neon::TryFinalizePendingPostDirectConnectInitialization(const TCHAR* Reason)
{
    if (!bPendingPostDirectConnectInitialization)
    {
        return true;
    }

    UWorld* World = GetWorld();
    if (!World || IsMainMenuWorld(World))
    {
        return false;
    }

    if (!EnsureSteamLocalPlayerProfileReady(Reason))
    {
        return false;
    }

    APlayerController* BasePC = UGameplayStatics::GetPlayerController(this, 0);
    ANPlayerController* PlayerController = Cast<ANPlayerController>(BasePC);
    if (!PlayerController)
    {
        return false;
    }

    ANPlayerState* PlayerState = PlayerController->GetPlayerState<ANPlayerState>();
    if (!PlayerState)
    {
        return false;
    }

    UE_LOG(LogTemp, Log,
        TEXT("[SteamInvite] Finalize post-direct-connect initialization. Reason=%s World=%s Controller=%s"),
        Reason ? Reason : TEXT("Unknown"),
        *GetNameSafe(World),
        *GetNameSafe(PlayerController));

    PlayerState->Request_InitializePlayerData();

    if (ANPlayerController_Hideout* HideoutPC = Cast<ANPlayerController_Hideout>(PlayerController))
    {
        HideoutPC->Request_RegisterHideoutData();
    }

    bPendingPostDirectConnectInitialization = false;
    return true;
}

void UNGameInstance_Neon::RegisterSteamInviteCallbacks()
{
    if (bSteamInviteCallbacksRegistered || !SteamAPI_IsSteamRunning())
    {
        return;
    }

    SteamRichPresenceJoinRequestedCallback.Register(this, &UNGameInstance_Neon::OnSteamRichPresenceJoinRequested);
    SteamLobbyJoinRequestedCallback.Register(this, &UNGameInstance_Neon::OnSteamLobbyJoinRequested);
    SteamLobbyDataUpdateCallback.Register(this, &UNGameInstance_Neon::OnSteamLobbyDataUpdated);
    bSteamInviteCallbacksRegistered = true;

    UE_LOG(LogTemp, Log, TEXT("[SteamInvite] Direct Steam invite callbacks registered."));
}

void UNGameInstance_Neon::UnregisterSteamInviteCallbacks()
{
    if (!bSteamInviteCallbacksRegistered)
    {
        return;
    }

    SteamRichPresenceJoinRequestedCallback.Unregister();
    SteamLobbyJoinRequestedCallback.Unregister();
    SteamLobbyDataUpdateCallback.Unregister();
    bSteamInviteCallbacksRegistered = false;
}

void UNGameInstance_Neon::OnSteamRichPresenceJoinRequested(GameRichPresenceJoinRequested_t* CallbackData)
{
    if (!CallbackData)
    {
        return;
    }

    const FString ConnectionURL = UTF8_TO_TCHAR(CallbackData->m_rgchConnect);
    const FString FriendId = LexToString(static_cast<uint64>(CallbackData->m_steamIDFriend.ConvertToUint64()));
    TWeakObjectPtr<UNGameInstance_Neon> WeakThis(this);
    AsyncTask(ENamedThreads::GameThread, [WeakThis, ConnectionURL, FriendId]()
    {
        if (!WeakThis.IsValid())
        {
            return;
        }

        UNGameInstance_Neon* GameInstance = WeakThis.Get();
        UE_LOG(LogTemp, Log,
            TEXT("[SteamInvite] Direct rich presence join requested. FriendId=%s URL=%s"),
            *FriendId,
            *ConnectionURL);

        FString ConnectAddress;
        if (!GameInstance->ExtractSteamConnectAddress(ConnectionURL, ConnectAddress))
        {
            UE_LOG(LogTemp, Warning, TEXT("[SteamInvite] Failed to parse SteamConnectIP from URL=%s"), *ConnectionURL);
            return;
        }

        GameInstance->QueuePendingSteamDirectConnect(ConnectAddress, TEXT("RichPresenceJoinRequested"));
    });
}

void UNGameInstance_Neon::OnSteamLobbyJoinRequested(GameLobbyJoinRequested_t* CallbackData)
{
    if (!CallbackData)
    {
        return;
    }

    const FString LobbyId = LexToString(static_cast<uint64>(CallbackData->m_steamIDLobby.ConvertToUint64()));
    TWeakObjectPtr<UNGameInstance_Neon> WeakThis(this);
    AsyncTask(ENamedThreads::GameThread, [WeakThis, LobbyId]()
    {
        if (!WeakThis.IsValid())
        {
            return;
        }

        UNGameInstance_Neon* GameInstance = WeakThis.Get();
        GameInstance->ApplyRuntimeNetDriverMode(ENRuntimeNetDriverMode::SteamOnline);
        GameInstance->PendingSteamLobbyId = LobbyId;
        GameInstance->bPendingSteamLobbyAutoJoin = !LobbyId.IsEmpty();
        GameInstance->bPendingSteamLobbySearchStarted = true;
        GameInstance->bPendingSteamInviteOverlayResolution = false;
        GameInstance->bPendingSteamOverlaySearchJoin = false;

        UE_LOG(LogTemp, Log,
            TEXT("[SteamInvite] Lobby join requested. LobbyId=%s ImmediateJoin=1"),
            *GameInstance->PendingSteamLobbyId);

        GameInstance->EnsureLoadingWidgetVisible();
        const CSteamID LobbySteamId(FCString::Strtoui64(*LobbyId, nullptr, 10));
        if (GameInstance->TryQueueSteamLobbyDirectConnect(LobbySteamId, TEXT("LobbyJoinRequested")))
        {
            return;
        }

        ISteamMatchmaking* SteamMatchmakingPtr = SteamMatchmaking();
        const bool bRequested = SteamMatchmakingPtr && SteamMatchmakingPtr->RequestLobbyData(LobbySteamId);
        UE_LOG(LogTemp, Log,
            TEXT("[SteamInvite] RequestLobbyData started=%d LobbyId=%s"),
            bRequested ? 1 : 0,
            *LobbyId);

        if (!bRequested)
        {
            GameInstance->QueueMainMenuMessage(TEXT("세션 참가에 실패했습니다."), true);
            GameInstance->SetSessionFlowState(EOnlineSessionFlowState::Failed);
        }
    });
}

void UNGameInstance_Neon::OnSteamLobbyDataUpdated(LobbyDataUpdate_t* CallbackData)
{
    if (!CallbackData)
    {
        return;
    }

    const uint64 LobbyIdValue = static_cast<uint64>(CallbackData->m_ulSteamIDLobby);
    const bool bSuccess = CallbackData->m_bSuccess != 0;
    TWeakObjectPtr<UNGameInstance_Neon> WeakThis(this);
    AsyncTask(ENamedThreads::GameThread, [WeakThis, LobbyIdValue, bSuccess]()
    {
        if (!WeakThis.IsValid())
        {
            return;
        }

        UNGameInstance_Neon* GameInstance = WeakThis.Get();
        const FString LobbyIdString = LexToString(LobbyIdValue);

        if (!GameInstance->PendingSteamLobbyId.Equals(LobbyIdString, ESearchCase::IgnoreCase))
        {
            return;
        }

        UE_LOG(LogTemp, Log,
            TEXT("[SteamInvite] Lobby data updated. LobbyId=%s Success=%d"),
            *LobbyIdString,
            bSuccess ? 1 : 0);

        if (!bSuccess)
        {
            GameInstance->QueueMainMenuMessage(TEXT("세션 참가에 실패했습니다."), true);
            GameInstance->SetSessionFlowState(EOnlineSessionFlowState::Failed);
            return;
        }

        if (!GameInstance->TryQueueSteamLobbyDirectConnect(CSteamID(LobbyIdValue), TEXT("LobbyDataUpdated")))
        {
            UE_LOG(LogTemp, Warning,
                TEXT("[SteamInvite] Lobby data update completed but direct connect data is still unavailable. LobbyId=%s"),
                *LobbyIdString);
            GameInstance->QueueMainMenuMessage(TEXT("세션 참가에 실패했습니다."), true);
            GameInstance->SetSessionFlowState(EOnlineSessionFlowState::Failed);
        }
    });
}

void UNGameInstance_Neon::ApplyRuntimeNetDriverMode(ENRuntimeNetDriverMode NewMode)
{
    if (!GEngine)
    {
        return;
    }

    const FName SourceDefName = (NewMode == ENRuntimeNetDriverMode::LanIp)
        ? NetDriverDef_Lan
        : NetDriverDef_Steam;

    FNetDriverDefinition* GameDriverDef = nullptr;
    const FNetDriverDefinition* SourceDriverDef = nullptr;
    for (FNetDriverDefinition& NetDriverDef : GEngine->NetDriverDefinitions)
    {
        if (NetDriverDef.DefName == NetDriverDef_Game)
        {
            GameDriverDef = &NetDriverDef;
        }
        else if (NetDriverDef.DefName == SourceDefName)
        {
            SourceDriverDef = &NetDriverDef;
        }
    }

    if (!GameDriverDef || !SourceDriverDef)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[NetMode] ApplyRuntimeNetDriverMode failed: GameDef=%d SourceDef=%d Source=%s"),
            GameDriverDef ? 1 : 0,
            SourceDriverDef ? 1 : 0,
            *SourceDefName.ToString());
        return;
    }

    GameDriverDef->DriverClassName = SourceDriverDef->DriverClassName;
    GameDriverDef->DriverClassNameFallback = SourceDriverDef->DriverClassNameFallback;
    GameDriverDef->MaxChannelsOverride = SourceDriverDef->MaxChannelsOverride;
    RuntimeNetDriverMode = NewMode;

    UE_LOG(LogTemp, Log,
        TEXT("[NetMode] Runtime GameNetDriver -> %s Primary=%s Fallback=%s"),
        *SourceDefName.ToString(),
        *GameDriverDef->DriverClassName.ToString(),
        *GameDriverDef->DriverClassNameFallback.ToString());
}

void UNGameInstance_Neon::SetSessionFlowState(EOnlineSessionFlowState NewState)
{
    if (SessionFlowState == NewState)
    {
        return;
    }

    SessionFlowState = NewState;
    UE_LOG(LogTemp, Log, TEXT("[SteamSession] FlowState -> %d"), static_cast<int32>(SessionFlowState));
    OnSessionStateChanged.Broadcast(static_cast<int32>(SessionFlowState));
}

ENGamePhase UNGameInstance_Neon::ResolveSessionGamePhase() const
{
    if (const UWorld* World = GetWorld())
    {
        if (const ANGameState* GameState = World->GetGameState<ANGameState>())
        {
            const ENGamePhase GameStatePhase = GameState->GetGamePhase();
            if (GameStatePhase != ENGamePhase::None)
            {
                return GameStatePhase;
            }
        }
    }

    if (const UNCoopSubsystem* CoopSubsystem = GetSubsystem<UNCoopSubsystem>())
    {
        const ENGamePhase CoopPhase = CoopSubsystem->GetGamePhase();
        if (CoopPhase != ENGamePhase::None)
        {
            return CoopPhase;
        }
    }

    return ENGamePhase::Hideout;
}

FString UNGameInstance_Neon::ResolveSessionCurrentMap() const
{
    if (const UWorld* World = GetWorld())
    {
        return World->GetMapName();
    }

    return TEXT("Unknown");
}

FString UNGameInstance_Neon::ResolveSessionBuildVersion() const
{
    const FString BuildVersion = FApp::GetBuildVersion();
    if (!BuildVersion.IsEmpty())
    {
        return BuildVersion;
    }

    return FString::Printf(TEXT("%s_%s"), FApp::GetProjectName(), *FEngineVersion::Current().ToString(EVersionComponent::Patch));
}

FString UNGameInstance_Neon::ResolveHostDisplayName() const
{
    if (const TSharedPtr<const FUniqueNetId> NetId = GetNetId(); NetId.IsValid())
    {
        return NetId->ToString();
    }

    return TEXT("Host");
}

bool UNGameInstance_Neon::IsJoinableSessionPhase(ENGamePhase Phase) const
{
    return Phase == ENGamePhase::Hideout;
}

void UNGameInstance_Neon::FillHostSessionMetadata(FOnlineSessionSettings& Settings)
{
    const ENGamePhase SessionPhase = ResolveSessionGamePhase();

    Settings.Set(SessionKey_ServerTitle, FString(TEXT("My Listen Host")), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    Settings.Set(SessionKey_ProjectId, SessionProjectIdValue, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    Settings.Set(SessionKey_GamePhase, GamePhaseToSessionValue(SessionPhase), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    Settings.Set(SessionKey_CurrentMap, ResolveSessionCurrentMap(), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    Settings.Set(SessionKey_BuildVersion, ResolveSessionBuildVersion(), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    Settings.Set(SessionKey_HostName, ResolveHostDisplayName(), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    Settings.bAllowInvites = IsJoinableSessionPhase(SessionPhase);
    Settings.bAllowJoinInProgress = IsJoinableSessionPhase(SessionPhase);
    Settings.bAllowJoinViaPresence = IsJoinableSessionPhase(SessionPhase);
}

bool UNGameInstance_Neon::UpdateLiveSessionMetadata(ENGamePhase PhaseOverride, const FString* MapOverride)
{
    if (!AcquireSessionApi())
    {
        return false;
    }

    FNamedOnlineSession* NamedSession = SessionApi->GetNamedSession(GameSessionName);
    if (!NamedSession)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] UpdateLiveSessionMetadata skipped: named session missing."));
        return false;
    }

    NamedSession->SessionSettings.Set(SessionKey_GamePhase, GamePhaseToSessionValue(PhaseOverride), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    NamedSession->SessionSettings.Set(SessionKey_ProjectId, SessionProjectIdValue, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    NamedSession->SessionSettings.Set(SessionKey_CurrentMap, MapOverride ? *MapOverride : ResolveSessionCurrentMap(), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    NamedSession->SessionSettings.Set(SessionKey_BuildVersion, ResolveSessionBuildVersion(), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    NamedSession->SessionSettings.Set(SessionKey_HostName, ResolveHostDisplayName(), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
    NamedSession->SessionSettings.bAllowInvites = IsJoinableSessionPhase(PhaseOverride);
    NamedSession->SessionSettings.bAllowJoinInProgress = IsJoinableSessionPhase(PhaseOverride);
    NamedSession->SessionSettings.bAllowJoinViaPresence = IsJoinableSessionPhase(PhaseOverride);

    const bool bStarted = SessionApi->UpdateSession(GameSessionName, NamedSession->SessionSettings, true);
    UE_LOG(LogTemp, Log,
        TEXT("[SteamSession] UpdateLiveSessionMetadata: Started=%d Phase=%d Joinable=%d Map=%s"),
        bStarted ? 1 : 0,
        static_cast<int32>(PhaseOverride),
        IsJoinableSessionPhase(PhaseOverride) ? 1 : 0,
        MapOverride ? **MapOverride : *ResolveSessionCurrentMap());
    return bStarted;
}

bool UNGameInstance_Neon::TryGetSearchResultGamePhase(const FOnlineSessionSearchResult& SearchResult, ENGamePhase& OutPhase) const
{
    FString StoredPhaseString;
    if (SearchResult.Session.SessionSettings.Get(SessionKey_GamePhase, StoredPhaseString))
    {
        OutPhase = SessionValueToGamePhase(StoredPhaseString);
        return OutPhase != ENGamePhase::None;
    }

    int32 StoredPhase = static_cast<int32>(ENGamePhase::None);
    if (SearchResult.Session.SessionSettings.Get(SessionKey_GamePhase, StoredPhase))
    {
        OutPhase = static_cast<ENGamePhase>(StoredPhase);
        return true;
    }

    FString CurrentMapValue;
    if (SearchResult.Session.SessionSettings.Get(SessionKey_CurrentMap, CurrentMapValue))
    {
        if (CurrentMapValue.Contains(TEXT("Hideout"), ESearchCase::IgnoreCase))
        {
            OutPhase = ENGamePhase::Hideout;
            return true;
        }
        if (CurrentMapValue.Contains(TEXT("Raid"), ESearchCase::IgnoreCase))
        {
            OutPhase = ENGamePhase::Raid;
            return true;
        }
    }

    OutPhase = ENGamePhase::None;
    return false;
}

bool UNGameInstance_Neon::CanJoinSearchResult(const FOnlineSessionSearchResult& SearchResult, FString& OutReason) const
{
    FString SearchProjectId;
    if (!SearchResult.Session.SessionSettings.Get(SessionKey_ProjectId, SearchProjectId))
    {
        OutReason = TEXT("Missing PROJECT_ID metadata");
        return false;
    }

    if (!SearchProjectId.Equals(SessionProjectIdValue, ESearchCase::CaseSensitive))
    {
        OutReason = FString::Printf(TEXT("Project mismatch. Remote=%s Local=%s"), *SearchProjectId, *SessionProjectIdValue);
        return false;
    }

    ENGamePhase SearchPhase = ENGamePhase::None;
    if (!TryGetSearchResultGamePhase(SearchResult, SearchPhase))
    {
        OutReason = TEXT("Missing GAME_PHASE metadata");
        return false;
    }

    if (!IsJoinableSessionPhase(SearchPhase))
    {
        OutReason = FString::Printf(TEXT("Join is only allowed in Hideout. SearchPhase=%d"), static_cast<int32>(SearchPhase));
        return false;
    }

    FString SearchBuildVersion;
    if (SearchResult.Session.SessionSettings.Get(SessionKey_BuildVersion, SearchBuildVersion))
    {
        const FString LocalBuildVersion = ResolveSessionBuildVersion();
        if (!SearchBuildVersion.Equals(LocalBuildVersion, ESearchCase::CaseSensitive))
        {
            OutReason = FString::Printf(TEXT("Build mismatch. Remote=%s Local=%s"), *SearchBuildVersion, *LocalBuildVersion);
            return false;
        }
    }

    OutReason.Reset();
    return true;
}

void UNGameInstance_Neon::EnsureLoadingWidgetVisible()
{
    if (!bTravelLoadingActive)
    {
        return;
    }

    if (!LoadingWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("[TravelLoading] EnsureLoadingWidgetVisible: LoadingWidgetClass is not assigned."));
        return;
    }

    APlayerController* PC = GetFirstLocalPlayerController();
    if (!PC)
    {
        UE_LOG(LogTemp, Warning, TEXT("[TravelLoading] EnsureLoadingWidgetVisible: Local PlayerController is null."));
        return;
    }

    if (!LoadingWidgetInstance)
    {
        LoadingWidgetInstance = CreateWidget<UNLoadingScreenWidgetBase>(PC, LoadingWidgetClass);
        if (!LoadingWidgetInstance)
        {
            UE_LOG(LogTemp, Warning, TEXT("[TravelLoading] EnsureLoadingWidgetVisible: Failed to create loading widget."));
            return;
        }
    }

    if (!LoadingViewportWidget.IsValid())
    {
        LoadingViewportWidget = LoadingWidgetInstance->TakeWidget();
    }

    if (UGameViewportClient* GameViewport = GetGameViewportClient())
    {
        if (!bLoadingWidgetAttachedToViewport && LoadingViewportWidget.IsValid())
        {
            GameViewport->AddViewportWidgetContent(LoadingViewportWidget.ToSharedRef(), 10000);
            bLoadingWidgetAttachedToViewport = true;
        }
    }

    LoadingWidgetInstance->OpenWidget(PendingLoadingScreenType);
    UE_LOG(LogTemp, Log, TEXT("[TravelLoading] EnsureLoadingWidgetVisible: Widget visible. Type=%d"), static_cast<int32>(PendingLoadingScreenType));
}

void UNGameInstance_Neon::BeginMoviePlayerLoadingScreen()
{
    if (!bTravelLoadingActive)
    {
        return;
    }

    if (!LoadingWidgetClass)
    {
        UE_LOG(LogTemp, Warning, TEXT("[TravelLoading] BeginMoviePlayerLoadingScreen: LoadingWidgetClass is not assigned."));
        return;
    }

    APlayerController* PC = GetFirstLocalPlayerController();
    if (!PC)
    {
        UE_LOG(LogTemp, Warning, TEXT("[TravelLoading] BeginMoviePlayerLoadingScreen: Local PlayerController is null."));
        return;
    }

    if (!LoadingWidgetInstance)
    {
        LoadingWidgetInstance = CreateWidget<UNLoadingScreenWidgetBase>(PC, LoadingWidgetClass);
        if (!LoadingWidgetInstance)
        {
            UE_LOG(LogTemp, Warning, TEXT("[TravelLoading] BeginMoviePlayerLoadingScreen: Failed to create loading widget."));
            return;
        }
    }

    LoadingWidgetInstance->OpenWidget(PendingLoadingScreenType);

    if (bMoviePlayerLoadingActive)
    {
        UE_LOG(LogTemp, Log, TEXT("[TravelLoading] BeginMoviePlayerLoadingScreen: already active, skipping restart. Type=%d"), static_cast<int32>(PendingLoadingScreenType));
        return;
    }

    if (GetMoviePlayer())
    {
        FLoadingScreenAttributes LoadingScreen;
        LoadingScreen.bAutoCompleteWhenLoadingCompletes = false;
        LoadingScreen.bWaitForManualStop = true;
        LoadingScreen.bAllowEngineTick = true;
        LoadingScreen.MinimumLoadingScreenDisplayTime = 0.2f;
        LoadingScreen.WidgetLoadingScreen = LoadingWidgetInstance->TakeWidget();

        GetMoviePlayer()->SetupLoadingScreen(LoadingScreen);
        GetMoviePlayer()->PlayMovie();
        bMoviePlayerLoadingActive = true;

        UE_LOG(LogTemp, Log, TEXT("[TravelLoading] BeginMoviePlayerLoadingScreen: MoviePlayer started. Type=%d"), static_cast<int32>(PendingLoadingScreenType));
    }
}

void UNGameInstance_Neon::EndMoviePlayerLoadingScreen()
{
    if (GetMoviePlayer() && GetMoviePlayer()->IsMovieCurrentlyPlaying())
    {
        GetMoviePlayer()->StopMovie();
        UE_LOG(LogTemp, Log, TEXT("[TravelLoading] EndMoviePlayerLoadingScreen: MoviePlayer stopped."));
    }

    bMoviePlayerLoadingActive = false;
}

void UNGameInstance_Neon::Init()
{
    Super::Init();

    OnCreateSession = FOnCreateSessionCompleteDelegate::CreateUObject(this, &UNGameInstance_Neon::OnCb_CreateSession);
    OnDestroySession = FOnDestroySessionCompleteDelegate::CreateUObject(this, &UNGameInstance_Neon::OnCb_DestroySession);
    OnFindSession = FOnFindSessionsCompleteDelegate::CreateUObject(this, &UNGameInstance_Neon::OnCb_FindSessions);
    OnJoinSession = FOnJoinSessionCompleteDelegate::CreateUObject(this, &UNGameInstance_Neon::OnCb_JoinSession);
    OnStartSession = FOnStartSessionCompleteDelegate::CreateUObject(this, &UNGameInstance_Neon::OnCb_StartSession);
    OnInviteReceived = FOnSessionInviteReceivedDelegate::CreateUObject(this, &UNGameInstance_Neon::OnCb_InviteReceived);
    OnInviteAccepted = FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &UNGameInstance_Neon::OnCb_InviteAccepted);
    OnExternalUIChange = FOnExternalUIChangeDelegate::CreateUObject(this, &UNGameInstance_Neon::OnCb_ExternalUIChange);

    SetSessionFlowState(EOnlineSessionFlowState::None);

    if (UNTravelSaveSubsystem* TravelSys = GetSubsystem<UNTravelSaveSubsystem>())
    {
        TravelSys->OnTravelLoadingChanged.AddUObject(this, &UNGameInstance_Neon::OnLoadingChanged);
        TravelSys->OnTravelSaveReady.AddDynamic(this, &UNGameInstance_Neon::OnTravelSaveReady_Handler);
    }

    if (GEngine)
    {
        GEngine->OnNetworkFailure().AddUObject(this, &UNGameInstance_Neon::HandleNetworkFailure);
        GEngine->OnTravelFailure().AddUObject(this, &UNGameInstance_Neon::HandleTravelFailure);
    }

    if (IOnlineSubsystem* OSS = IOnlineSubsystem::Get())
    {
        if (OSS->GetSubsystemName() == FName(TEXT("STEAM")))
        {
            const bool bSessionApiReady = AcquireSessionApi();
            UE_LOG(LogTemp, Log,
                TEXT("[SteamInvite] Init prebind: Steam OSS detected. SessionApiReady=%d"),
                bSessionApiReady ? 1 : 0);

            if (IOnlineExternalUIPtr ExternalUI = OSS->GetExternalUIInterface(); ExternalUI.IsValid() && !ExternalUIChangeHandle.IsValid())
            {
                ExternalUIChangeHandle = ExternalUI->AddOnExternalUIChangeDelegate_Handle(OnExternalUIChange);
            }

            RegisterSteamInviteCallbacks();
        }
    }

    ParsePendingSteamLobbyJoinFromCommandLine();
    EnsureSteamLocalPlayerProfileReady(TEXT("Init"));
    RequestSteamInviteFlowPump(TEXT("Init"));
}

void UNGameInstance_Neon::Shutdown()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(SteamInviteFlowPumpHandle);
    }

    if (IOnlineSubsystem* OSS = IOnlineSubsystem::Get())
    {
        if (IOnlineExternalUIPtr ExternalUI = OSS->GetExternalUIInterface(); ExternalUI.IsValid() && ExternalUIChangeHandle.IsValid())
        {
            ExternalUI->ClearOnExternalUIChangeDelegate_Handle(ExternalUIChangeHandle);
            ExternalUIChangeHandle.Reset();
        }
    }

    if (GEngine)
    {
        GEngine->OnNetworkFailure().RemoveAll(this);
        GEngine->OnTravelFailure().RemoveAll(this);
    }

    UnregisterSteamInviteCallbacks();

    Super::Shutdown();
}

void UNGameInstance_Neon::StartHosting(int32 MaxPublicPlayers)
{
    ApplyRuntimeNetDriverMode(ENRuntimeNetDriverMode::SteamOnline);

    if (!AcquireSessionApi())
    {
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    const TSharedPtr<const FUniqueNetId> NetId = GetNetId();
    if (!NetId.IsValid())
    {
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    // 이미 세션 있으면 일단 지우고 종료(간략)
    if (SessionApi->GetNamedSession(GameSessionName) != nullptr)
    {
        UE_LOG(LogTemp, Log, TEXT("[SteamSession] Existing session -> Destroy first."));
        bRestartHostingAfterDestroy = true;
        PendingHostMaxPublicPlayers = MaxPublicPlayers;
        SetSessionFlowState(EOnlineSessionFlowState::Closing);
        ShutdownSession();
        return;
    }

    bRestartHostingAfterDestroy = false;
    PendingHostMaxPublicPlayers = MaxPublicPlayers;
    bPendingStartSessionAfterHostTravel = false;

    CachedHostSettings = MakeShared<FOnlineSessionSettings>();
    CachedHostSettings->bIsDedicated = false;
    CachedHostSettings->bIsLANMatch = false; // Steam 사용 시 보통 false
    CachedHostSettings->NumPublicConnections = FMath::Max(1, MaxPublicPlayers);
    CachedHostSettings->NumPrivateConnections = 0;

    CachedHostSettings->bShouldAdvertise = true;
    CachedHostSettings->bUsesPresence = true;
    CachedHostSettings->bUseLobbiesIfAvailable = true;
    CachedHostSettings->bAllowInvites = true;

    CachedHostSettings->bAllowJoinInProgress = true;
    CachedHostSettings->bAllowJoinViaPresence = true;
    CachedHostSettings->BuildUniqueId = static_cast<int32>(FNetworkVersion::GetLocalNetworkVersion());

    FillHostSessionMetadata(*CachedHostSettings);

    if (!CreateHandle.IsValid())
    {
        CreateHandle = SessionApi->AddOnCreateSessionCompleteDelegate_Handle(OnCreateSession);
    }

    SetSessionFlowState(EOnlineSessionFlowState::Hosting);

    UE_LOG(LogTemp, Log,
        TEXT("[SteamSession] CreateSession start. Public=%d BuildUniqueId=0x%08x"),
        CachedHostSettings->NumPublicConnections,
        CachedHostSettings->BuildUniqueId);

    const bool bStarted = SessionApi->CreateSession(*NetId, GameSessionName, *CachedHostSettings);
    if (!bStarted)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] CreateSession failed to start."));
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        if (CreateHandle.IsValid())
        {
            SessionApi->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
            CreateHandle.Reset();
        }
    }
}

void UNGameInstance_Neon::FindSessions(int32 MaxToFind)
{
    ApplyRuntimeNetDriverMode(ENRuntimeNetDriverMode::SteamOnline);

    if (!AcquireSessionApi())
    {
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    const TSharedPtr<const FUniqueNetId> NetId = GetNetId();
    if (!NetId.IsValid())
    {
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    CachedSearch = MakeShared<FOnlineSessionSearch>();
    CachedSearch->MaxSearchResults = FMath::Clamp(MaxToFind, 1, 2000);
    CachedSearch->bIsLanQuery = false;
    CachedSearch->QuerySettings.Set(SessionKey_ProjectId, SessionProjectIdValue, EOnlineComparisonOp::Equals);
    CachedSearch->QuerySettings.Set(SearchKey_Presence, true, EOnlineComparisonOp::Equals);
    CachedSearch->QuerySettings.Set(SearchKey_Lobbies, true, EOnlineComparisonOp::Equals);
    bFindRetryWithoutFilters = false;

    UE_LOG(LogTemp, Log, TEXT("[SteamSession] FindSessions query: ProjectId=%s Presence=1 Lobbies=1"), *SessionProjectIdValue);

    if (!FindHandle.IsValid())
    {
        FindHandle = SessionApi->AddOnFindSessionsCompleteDelegate_Handle(OnFindSession);
    }

    SetSessionFlowState(EOnlineSessionFlowState::Finding);

    UE_LOG(LogTemp, Log, TEXT("[SteamSession] FindSessions start. Max=%d"), CachedSearch->MaxSearchResults);
    
    const bool bStarted = SessionApi->FindSessions(*NetId, CachedSearch.ToSharedRef());
    if (!bStarted)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] FindSessions failed to start."));
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        if (FindHandle.IsValid())
        {
            SessionApi->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
            FindHandle.Reset();
        }
    }
}

void UNGameInstance_Neon::JoinFoundSession(int32 ResultIndex)
{
    ApplyRuntimeNetDriverMode(ENRuntimeNetDriverMode::SteamOnline);

    if (!AcquireSessionApi())
    {
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    if (!CachedSearch.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] No search cached. Call FindSessions first."));
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    if (!CachedSearch->SearchResults.IsValidIndex(ResultIndex))
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] Invalid result index: %d"), ResultIndex);
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    FString JoinBlockedReason;
    if (!CanJoinSearchResult(CachedSearch->SearchResults[ResultIndex], JoinBlockedReason))
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] Join blocked. Index=%d Reason=%s"), ResultIndex, *JoinBlockedReason);
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    const TSharedPtr<const FUniqueNetId> NetId = GetNetId();
    if (!NetId.IsValid())
    {
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    if (!JoinHandle.IsValid())
    {
        JoinHandle = SessionApi->AddOnJoinSessionCompleteDelegate_Handle(OnJoinSession);
    }

    SetSessionFlowState(EOnlineSessionFlowState::Joining);

    UE_LOG(LogTemp, Log, TEXT("[SteamSession] JoinSession start. Index=%d"), ResultIndex);

    const bool bStarted = SessionApi->JoinSession(*NetId, GameSessionName, CachedSearch->SearchResults[ResultIndex]);
    if (!bStarted)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] JoinSession failed to start."));
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        if (JoinHandle.IsValid())
        {
            SessionApi->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
            JoinHandle.Reset();
        }
    }
}

void UNGameInstance_Neon::ShutdownSession()
{
    if (!AcquireSessionApi())
    {
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    if (SessionApi->GetNamedSession(GameSessionName) == nullptr)
    {
        UE_LOG(LogTemp, Log, TEXT("[SteamSession] No session to destroy."));
        SetSessionFlowState(EOnlineSessionFlowState::None);
        bRestartHostingAfterDestroy = false;
        return;
    }

    if (!DestroyHandle.IsValid())
    {
        DestroyHandle = SessionApi->AddOnDestroySessionCompleteDelegate_Handle(OnDestroySession);
    }

    SetSessionFlowState(EOnlineSessionFlowState::Closing);

    UE_LOG(LogTemp, Log, TEXT("[SteamSession] DestroySession start."));
    SessionApi->DestroySession(GameSessionName);
}

bool UNGameInstance_Neon::OpenSessionInviteOverlay()
{
    const ENGamePhase CurrentPhase = ResolveSessionGamePhase();
    if (!IsJoinableSessionPhase(CurrentPhase))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[SteamInvite] Open invite overlay blocked: host session is not joinable in phase=%d"),
            static_cast<int32>(CurrentPhase));
        return false;
    }

    if (SessionFlowState != EOnlineSessionFlowState::Hosted)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[SteamInvite] Open invite overlay blocked: session flow is not hosted. State=%d"),
            static_cast<int32>(SessionFlowState));
        return false;
    }

    IOnlineSubsystem* OSS = IOnlineSubsystem::Get();
    if (!OSS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamInvite] Open invite overlay failed: OnlineSubsystem missing."));
        return false;
    }

    IOnlineExternalUIPtr ExternalUI = OSS->GetExternalUIInterface();
    if (!ExternalUI.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamInvite] Open invite overlay failed: ExternalUI invalid."));
        return false;
    }

    if (!AcquireSessionApi())
    {
        return false;
    }

    if (SessionApi->GetNamedSession(GameSessionName) == nullptr)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamInvite] Open invite overlay failed: named session missing."));
        return false;
    }

    const ULocalPlayer* LocalPlayer = GetFirstGamePlayer();
    if (!LocalPlayer)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamInvite] Open invite overlay failed: LocalPlayer missing."));
        return false;
    }

    const int32 LocalUserNum = LocalPlayer->GetControllerId();
    const bool bOpened = ExternalUI->ShowInviteUI(LocalUserNum, GameSessionName);
    UE_LOG(LogTemp, Log, TEXT("[SteamInvite] ShowInviteUI opened=%d UserNum=%d"), bOpened ? 1 : 0, LocalUserNum);
    return bOpened;
}

void UNGameInstance_Neon::RefreshOnlineSessionMetadataFromWorld()
{
    if (!AcquireSessionApi())
    {
        return;
    }

    if (SessionApi->GetNamedSession(GameSessionName) == nullptr)
    {
        return;
    }

    UpdateLiveSessionMetadata(ResolveSessionGamePhase());
}


void UNGameInstance_Neon::OnCb_CreateSession(FName InSessionName, bool bOk)
{
    if (AcquireSessionApi() && CreateHandle.IsValid())
    {
        SessionApi->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
        CreateHandle.Reset();
    }

    UE_LOG(LogTemp, Log, TEXT("[SteamSession] Create complete: %s Ok=%d"), *InSessionName.ToString(), bOk ? 1 : 0);
    if (!bOk)
    {
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    SetSessionFlowState(EOnlineSessionFlowState::Hosted);
    bPendingStartSessionAfterHostTravel = true;

    if (UWorld* World = GetWorld())
    {
        const FString ListenURL = MakeTravelURL(HideoutMapPath, TEXT("listen"));
        UE_LOG(LogTemp, Log, TEXT("[SteamSession] Host_OpenLevel: %s"), *ListenURL);

        ApplyRuntimeNetDriverMode(ENRuntimeNetDriverMode::SteamOnline);
        bSuppressNextClientTravelLoading = false;

        PendingLoadingScreenType = ENLoadingScreenType::MenuToHideout;
        bTravelLoadingActive = true;
        if (ShouldUseMoviePlayerLoadingScreen())
        {
            BeginMoviePlayerLoadingScreen();
        }
        else
        {
            EnsureLoadingWidgetVisible();
        }

        UGameplayStatics::OpenLevel(World, FName(*HideoutMapPath), true, TEXT("listen"));
    }
}

void UNGameInstance_Neon::OnCb_DestroySession(FName InSessionName, bool bOk)
{
    if (AcquireSessionApi() && DestroyHandle.IsValid())
    {
        SessionApi->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
        DestroyHandle.Reset();
    }

    UE_LOG(LogTemp, Log, 
        TEXT("[SteamSession] Destroy complete: %s Ok=%d"),
        *InSessionName.ToString(), bOk ? 1 : 0);

    const bool bShouldRestartHosting = bOk && bRestartHostingAfterDestroy;
    const bool bShouldReturnToMainMenu = bReturnToMainMenuAfterDestroy;
    const int32 RestartHostMaxPublicPlayers = PendingHostMaxPublicPlayers;
    bRestartHostingAfterDestroy = false;
    bReturnToMainMenuAfterDestroy = false;
    bPendingStartSessionAfterHostTravel = false;

    SetSessionFlowState(bOk ? EOnlineSessionFlowState::None : EOnlineSessionFlowState::Failed);

    if (bShouldRestartHosting)
    {
        UE_LOG(LogTemp, Log, TEXT("[SteamSession] Restart hosting after destroy. Public=%d"), RestartHostMaxPublicPlayers);
        StartHosting(RestartHostMaxPublicPlayers);
        return;
    }

    if (bShouldReturnToMainMenu)
    {
        UE_LOG(LogTemp, Log, TEXT("[SessionRecovery] Open main menu after session destroy. Ok=%d Message=%s"),
            bOk ? 1 : 0,
            *PendingMainMenuMessage);
        UGameplayStatics::OpenLevel(this, FName(*MainMenuMapPath));
    }
}

void UNGameInstance_Neon::OnCb_FindSessions(bool bOk)
{
    if (AcquireSessionApi() && FindHandle.IsValid())
    {
        SessionApi->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
        FindHandle.Reset();
    }

    const int32 Num = (CachedSearch.IsValid()) ? CachedSearch->SearchResults.Num() : 0;
    UE_LOG(LogTemp, Log, TEXT("[SteamSession] Find complete Ok=%d Results=%d"), bOk ? 1 : 0, Num);

    if (CachedSearch.IsValid())
    {
        for (int32 ResultIndex = 0; ResultIndex < CachedSearch->SearchResults.Num(); ++ResultIndex)
        {
            const FOnlineSessionSearchResult& SearchResult = CachedSearch->SearchResults[ResultIndex];

            FString SearchProjectId;
            FString SearchHostName;
            FString SearchCurrentMap;
            FString SearchBuildVersion;
            FString SearchServerTitle;
            FString SearchGamePhase;

            SearchResult.Session.SessionSettings.Get(SessionKey_ProjectId, SearchProjectId);
            SearchResult.Session.SessionSettings.Get(SessionKey_HostName, SearchHostName);
            SearchResult.Session.SessionSettings.Get(SessionKey_CurrentMap, SearchCurrentMap);
            SearchResult.Session.SessionSettings.Get(SessionKey_BuildVersion, SearchBuildVersion);
            SearchResult.Session.SessionSettings.Get(SessionKey_ServerTitle, SearchServerTitle);
            SearchResult.Session.SessionSettings.Get(SessionKey_GamePhase, SearchGamePhase);

            const FString SessionIdString = SearchResult.GetSessionIdStr();
            const int32 OpenPublicConnections = SearchResult.Session.NumOpenPublicConnections;
            const int32 PublicConnections = SearchResult.Session.SessionSettings.NumPublicConnections;

            UE_LOG(LogTemp, Log,
                TEXT("[SteamSession] SearchResult[%d] SessionId=%s Owner=%s Title=%s ProjectId=%s Phase=%s Map=%s BuildVersion=%s OpenPublic=%d/%d"),
                ResultIndex,
                *SessionIdString,
                *SearchHostName,
                *SearchServerTitle,
                *SearchProjectId,
                *SearchGamePhase,
                *SearchCurrentMap,
                *SearchBuildVersion,
                OpenPublicConnections,
                PublicConnections);
        }
    }

    if (bOk && TryJoinPendingSteamLobbyFromSearchResults())
    {
        return;
    }

    if (bOk && bPendingSteamOverlaySearchJoin && Num == 1)
    {
        bPendingSteamOverlaySearchJoin = false;
        UE_LOG(LogTemp, Log,
            TEXT("[SteamInvite] Auto-joining single search result after overlay close. SessionId=%s"),
            *CachedSearch->SearchResults[0].GetSessionIdStr());
        JoinFoundSession(0);
        return;
    }

    if (bOk && Num == 0 && CachedSearch.IsValid() && !bFindRetryWithoutFilters)
    {
        bFindRetryWithoutFilters = true;
        const int32 RetryMaxResults = CachedSearch->MaxSearchResults;
        CachedSearch = MakeShared<FOnlineSessionSearch>();
        CachedSearch->MaxSearchResults = RetryMaxResults;
        CachedSearch->bIsLanQuery = false;
        CachedSearch->QuerySettings.Set(SessionKey_ProjectId, SessionProjectIdValue, EOnlineComparisonOp::Equals);

        if (!FindHandle.IsValid())
        {
            FindHandle = SessionApi->AddOnFindSessionsCompleteDelegate_Handle(OnFindSession);
        }

        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] Find complete with 0 results. Retrying with ProjectId-only filter."));
        const TSharedPtr<const FUniqueNetId> NetId = GetNetId();
        if (NetId.IsValid() && SessionApi->FindSessions(*NetId, CachedSearch.ToSharedRef()))
        {
            return;
        }

        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] Retry FindSessions without filters failed to start."));
    }

    bFindRetryWithoutFilters = false;

    if (bPendingSteamLobbyAutoJoin && !PendingSteamLobbyId.IsEmpty())
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[SteamInvite] Pending lobby join could not find a matching session. LobbyId=%s Results=%d"),
            *PendingSteamLobbyId,
            Num);
    }

    if (bPendingSteamOverlaySearchJoin)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[SteamInvite] Overlay-close auto join aborted. Results=%d"),
            Num);
        bPendingSteamOverlaySearchJoin = false;
    }

    SetSessionFlowState(bOk ? EOnlineSessionFlowState::None : EOnlineSessionFlowState::Failed);

}

void UNGameInstance_Neon::OnCb_JoinSession(FName InSessionName, EOnJoinSessionCompleteResult::Type JoinResult)
{
    if (AcquireSessionApi() && JoinHandle.IsValid())
    {
        SessionApi->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
        JoinHandle.Reset();
    }

    UE_LOG(LogTemp, Log, TEXT("[SteamSession] Join complete: %s Result=%d"),
        *InSessionName.ToString(), (int32)JoinResult);

    if (JoinResult != EOnJoinSessionCompleteResult::Success)
    {
        QueueMainMenuMessage(TEXT("세션 참가에 실패했습니다."), true);
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    FString ConnectURL;
    if (!SessionApi->GetResolvedConnectString(InSessionName, ConnectURL))
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] GetResolvedConnectString failed."));
        QueueMainMenuMessage(TEXT("세션 참가에 실패했습니다."), true);
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    if (!PC)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] PlayerController null."));
        QueueMainMenuMessage(TEXT("세션 참가에 실패했습니다."), true);
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    bTravelLoadingActive = true;
    PendingLoadingScreenType = ENLoadingScreenType::MenuToHideout;
    if (ShouldUseMoviePlayerLoadingScreen())
    {
        BeginMoviePlayerLoadingScreen();
    }
    else
    {
        EnsureLoadingWidgetVisible();
    }

    UE_LOG(LogTemp, Log, TEXT("[SteamSession] ClientTravel: %s"), *ConnectURL);
    SetSessionFlowState(EOnlineSessionFlowState::Joined);
    PC->ClientTravel(ConnectURL, ETravelType::TRAVEL_Absolute);
}

void UNGameInstance_Neon::OnCb_StartSession(FName InSessionName, bool bOk)
{
    if (AcquireSessionApi() && StartHandle.IsValid())
    {
        SessionApi->ClearOnStartSessionCompleteDelegate_Handle(StartHandle);
        StartHandle.Reset();
    }

    bPendingStartSessionAfterHostTravel = false;

    UE_LOG(LogTemp, Log, TEXT("[SteamSession] StartSession complete: %s Ok=%d"),
        *InSessionName.ToString(), bOk ? 1 : 0);

    if (!bOk)
    {
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
    }
}

void UNGameInstance_Neon::OnCb_InviteReceived(const FUniqueNetId& UserId, const FUniqueNetId& FromId, const FString& AppId, const FOnlineSessionSearchResult& InviteResult)
{
    const FString InviteSessionId = InviteResult.GetSessionIdStr();
    UE_LOG(LogTemp, Log,
        TEXT("[SteamInvite] InviteReceived: UserId=%s FromId=%s AppId=%s SessionId=%s"),
        *UserId.ToString(),
        *FromId.ToString(),
        *AppId,
        *InviteSessionId);

    if (!InviteSessionId.IsEmpty())
    {
        PendingSteamLobbyId = InviteSessionId;
        bPendingSteamLobbyAutoJoin = true;
        bPendingSteamInviteOverlayResolution = true;
        bPendingSteamLobbySearchStarted = false;
    }
}

void UNGameInstance_Neon::OnCb_ExternalUIChange(bool bIsOpening)
{
    UE_LOG(LogTemp, Log, TEXT("[SteamInvite] ExternalUIChange: Opening=%d"), bIsOpening ? 1 : 0);

    if (bIsOpening)
    {
        CancelActiveFindSessionsForSteamInvite();
        return;
    }

    if (bPendingSteamLobbySearchStarted)
    {
        UE_LOG(LogTemp, Log, TEXT("[SteamInvite] Overlay closed after immediate lobby join request. Search already started."));
        bPendingSteamInviteOverlayResolution = false;
        return;
    }

    if (TryStartPendingSteamLobbySearch(TEXT("OverlayClosed")))
    {
        bPendingSteamInviteOverlayResolution = false;
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[SteamInvite] Overlay closed. Waiting for direct Steam invite callback or command line connect."));
    bPendingSteamInviteOverlayResolution = false;
}

FString UNGameInstance_Neon::ConsumePendingMainMenuMessage()
{
    FString Message = PendingMainMenuMessage;
    PendingMainMenuMessage.Reset();
    return Message;
}

void UNGameInstance_Neon::QueueMainMenuMessage(const FString& InMessage, bool bForce)
{
    if (InMessage.IsEmpty())
    {
        return;
    }

    if (PendingMainMenuMessage.IsEmpty() || bForce)
    {
        PendingMainMenuMessage = InMessage;
    }
}

bool UNGameInstance_Neon::IsMainMenuWorld(const UWorld* World) const
{
    if (!World)
    {
        return false;
    }

    const FString MapName = World->GetMapName();
    return MapName.Contains(TEXT("L_MainMenuLevel"));
}

void UNGameInstance_Neon::ReturnToMainMenuWithMessage(const FString& InMessage, bool bForceMessage)
{
    QueueMainMenuMessage(InMessage, bForceMessage);

    UWorld* World = GetWorld();
    if (IsMainMenuWorld(World))
    {
        UE_LOG(LogTemp, Log, TEXT("[SessionRecovery] Already in main menu. Message=%s"), *PendingMainMenuMessage);
        bPendingReturnToMainMenu = false;
        return;
    }

    if (bPendingReturnToMainMenu)
    {
        UE_LOG(LogTemp, Log, TEXT("[SessionRecovery] ReturnToMainMenu already pending. Message=%s"), *PendingMainMenuMessage);
        return;
    }

    bPendingReturnToMainMenu = true;

    if (SessionApi.IsValid() && SessionApi->GetNamedSession(GameSessionName) != nullptr)
    {
        UE_LOG(LogTemp, Log, TEXT("[SessionRecovery] Destroying session before returning to main menu."));
        bReturnToMainMenuAfterDestroy = true;
        ShutdownSession();
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[SessionRecovery] Open main menu. Message=%s"), *PendingMainMenuMessage);
    UGameplayStatics::OpenLevel(this, FName(*MainMenuMapPath));
}

void UNGameInstance_Neon::HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString)
{
    bSuppressNextClientTravelLoading = false;

    UE_LOG(LogTemp, Warning,
        TEXT("[SessionRecovery] NetworkFailure: Type=%d Error=%s World=%s NetDriver=%s"),
        static_cast<int32>(FailureType),
        *ErrorString,
        *GetNameSafe(World),
        *GetNameSafe(NetDriver));

    switch (FailureType)
    {
    case ENetworkFailure::ConnectionLost:
    case ENetworkFailure::ConnectionTimeout:
    case ENetworkFailure::FailureReceived:
        if (ErrorString.Contains(TEXT("close"), ESearchCase::IgnoreCase) ||
            ErrorString.Contains(TEXT("closed"), ESearchCase::IgnoreCase) ||
            ErrorString.Contains(TEXT("disconnect"), ESearchCase::IgnoreCase))
        {
            ReturnToMainMenuWithMessage(TEXT("호스트가 세션을 종료했습니다."), true);
        }
        else
        {
            ReturnToMainMenuWithMessage(TEXT("호스트와의 연결이 끊어졌습니다."), false);
        }
        break;

    case ENetworkFailure::PendingConnectionFailure:
    case ENetworkFailure::NetGuidMismatch:
    case ENetworkFailure::NetChecksumMismatch:
        ReturnToMainMenuWithMessage(TEXT("세션 참가에 실패했습니다."), true);
        break;

    default:
        ReturnToMainMenuWithMessage(TEXT("네트워크 오류가 발생했습니다."), false);
        break;
    }
}

void UNGameInstance_Neon::HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString)
{
    bSuppressNextClientTravelLoading = false;

    UE_LOG(LogTemp, Warning,
        TEXT("[SessionRecovery] TravelFailure: Type=%d Error=%s World=%s"),
        static_cast<int32>(FailureType),
        *ErrorString,
        *GetNameSafe(World));

    ReturnToMainMenuWithMessage(TEXT("세션 참가에 실패했습니다."), true);
}

void UNGameInstance_Neon::OnCb_InviteAccepted(const bool bWasSuccessful, const int32 LocalUserNum, TSharedPtr<const FUniqueNetId> UserId, const FOnlineSessionSearchResult& InviteResult)
{
    ApplyRuntimeNetDriverMode(ENRuntimeNetDriverMode::SteamOnline);

    UE_LOG(LogTemp, Log, TEXT("[SteamInvite] Accepted=%d UserNum=%d"), bWasSuccessful ? 1 : 0, LocalUserNum);

    TSharedPtr<const FUniqueNetId> JoiningUserId = GetNetId();
    if (!JoiningUserId.IsValid())
    {
        JoiningUserId = UserId;
    }

    if (!bWasSuccessful || !SessionApi.IsValid() || !JoiningUserId.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamInvite] Invalid invite acceptance state."));
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }

    // 🔥 핵심 수정: Invite는 필터 검사 없이 바로 Join
    // 기존 코드 (삭제됨)
    /*
    FString JoinBlockedReason;
    if (!CanJoinSearchResult(InviteResult, JoinBlockedReason))
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamInvite] Join blocked: %s"), *JoinBlockedReason);
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
        return;
    }
    */

    // JoinSession 델리게이트 등록
    if (!JoinHandle.IsValid())
    {
        JoinHandle = SessionApi->AddOnJoinSessionCompleteDelegate_Handle(OnJoinSession);
    }

    UE_LOG(LogTemp, Log,
        TEXT("[SteamInvite] Accept session: SessionId=%s UserId=%s"),
        *InviteResult.GetSessionIdStr(),
        *JoiningUserId->ToString());

    SetSessionFlowState(EOnlineSessionFlowState::Joining);

    const bool bJoinStarted = SessionApi->JoinSession(*JoiningUserId, GameSessionName, InviteResult);

    UE_LOG(LogTemp, Log, TEXT("[SteamInvite] JoinStarted=%d"), bJoinStarted ? 1 : 0);

    if (!bJoinStarted)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamInvite] JoinSession failed to start."));
        SetSessionFlowState(EOnlineSessionFlowState::Failed);
    }
}

bool UNGameInstance_Neon::AcquireSessionApi()
{
    if (SessionApi.IsValid())
        return true;

    IOnlineSubsystem* OSS = IOnlineSubsystem::Get();
    if (!OSS)
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] No OnlineSubsystem. (DefaultEngine.ini / 플러그인 확인)"));
        return false;
    }

    SessionApi = OSS->GetSessionInterface();
    if (!SessionApi.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] SessionInterface invalid."));
        return false;
    }

    if (!InviteAcceptedHandle.IsValid())
    {
        InviteAcceptedHandle = SessionApi->AddOnSessionUserInviteAcceptedDelegate_Handle(OnInviteAccepted);
    }

    if (!InviteReceivedHandle.IsValid())
    {
        InviteReceivedHandle = SessionApi->AddOnSessionInviteReceivedDelegate_Handle(OnInviteReceived);
    }

    UE_LOG(LogTemp, Log, TEXT("[SteamSession] Subsystem: %s"), *OSS->GetSubsystemName().ToString());
    return true;
}

TSharedPtr<const FUniqueNetId> UNGameInstance_Neon::GetNetId() const
{
    if (LocalPlayers.Num() == 0 || !LocalPlayers[0])
    {
        UE_LOG(LogTemp, Warning, TEXT("[SteamSession] No LocalPlayer."));
        return nullptr;
    }

    const TSharedPtr<const FUniqueNetId> NetId = LocalPlayers[0]->GetPreferredUniqueNetId().GetUniqueNetId();
    if (!NetId.IsValid())
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[SteamSession] PreferredUniqueNetId invalid. LocalPlayer=%s ControllerId=%d"),
            *GetNameSafe(LocalPlayers[0]),
            LocalPlayers[0]->GetControllerId());
    }

    return NetId;
}




void UNGameInstance_Neon::HostListen(const FString& MapPath)
{
    UE_LOG(LogTemp, Warning, TEXT("[LanHost] HostListen is disabled. Use StartHosting for Steam online sessions."));
    QueueMainMenuMessage(TEXT("LAN host is disabled. Use Steam online host."), true);
}

void UNGameInstance_Neon::JoinByIP(const FString& Address)
{
    UE_LOG(LogTemp, Warning,
        TEXT("[LanJoin] JoinByIP is disabled for Steam-only mode. Address=%s"),
        *Address);
    QueueMainMenuMessage(TEXT("LAN join is disabled. Join through Steam invite."), true);
}

bool UNGameInstance_Neon::ConsumeSuppressedClientTravelLoading()
{
    if (!bSuppressNextClientTravelLoading)
    {
        return false;
    }

    bSuppressNextClientTravelLoading = false;
    return true;
}

void UNGameInstance_Neon::ServerTravelToRaid(int p_MapPathNum)
{
    UWorld* World = GetWorld();
    if (!IsServerWorld(World))
    {
        return;
    }

    FString URL;
    switch (p_MapPathNum)
    {
    case  0:
        URL = MakeTravelURL(RaidMapPath0, TEXT(""));
        break;
    case  1:
        URL = MakeTravelURL(RaidMapPath1, TEXT(""));
        break;
    case  2:
        URL = MakeTravelURL(RaidMapPath2, TEXT(""));
        break;
    default:
        break;
    }

    if (URL.IsEmpty())
    {
        return;
    }

    if (UNTravelSaveSubsystem* TravelSys = GetSubsystem<UNTravelSaveSubsystem>())
    {
        UpdateLiveSessionMetadata(ENGamePhase::Raid, &URL);
        SetSessionFlowState(EOnlineSessionFlowState::Travelling);
        PendingLoadingScreenType = ResolveLoadingScreenTypeFromURL(URL);
        TravelSys->RequestTravelWithSave(URL);
    }
    
    //World->SeamlessTravel(URL, false);
}

void UNGameInstance_Neon::OnLoadingChanged(bool bIsLoading)
{
    if (bIsLoading)
    {
        bTravelLoadingActive = true;
        CloseConfirmWidget();
        if (ShouldUseMoviePlayerLoadingScreen())
        {
            BeginMoviePlayerLoadingScreen();
        }
        else
        {
            EnsureLoadingWidgetVisible();
        }
    }
    else
    {
        // 데이터 로드는 끝났지만, 목적지 맵 렌더링까지 짧게 대기
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().ClearTimer(LoadingCloseTimerHandle);
            World->GetTimerManager().SetTimer(
                LoadingCloseTimerHandle,
                this,
                &UNGameInstance_Neon::CloseLoadingWidget,
                1.0f,
                false
            );
        }
    }
}

void UNGameInstance_Neon::OnTravelSaveReady_Handler()
{
    if (TravelConfirmWidgetClass && !TravelConfirmWidgetInstance)
    {
        APlayerController* PC = GetFirstLocalPlayerController();
        if (PC)
        {
            TravelConfirmWidgetInstance = CreateWidget<UUserWidget>(PC, TravelConfirmWidgetClass);
            if (TravelConfirmWidgetInstance)
            {
                TravelConfirmWidgetInstance->AddToViewport(10);
                return;
            }
        }

        UE_LOG(LogTemp, Warning, TEXT("[TravelSave]TravelConfirmWidget creation failed. Fallback to auto confirm."));
    }

    OnLoadingChanged(true);

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(TravelConfirmDelayTimerHandle);
        World->GetTimerManager().SetTimer(
            TravelConfirmDelayTimerHandle,
            this,
            &UNGameInstance_Neon::AutoConfirmTravel,
            0.05f,
            false
        );
    }
}

void UNGameInstance_Neon::StartClientTravelLoading(const FString& TravelURL)
{
    bTravelLoadingActive = true;
    PendingLoadingScreenType = ResolveLoadingScreenTypeFromURL(TravelURL);

    if (ShouldUseMoviePlayerLoadingScreen())
    {
        BeginMoviePlayerLoadingScreen();
    }
    else
    {
        EnsureLoadingWidgetVisible();
    }
}

void UNGameInstance_Neon::AutoConfirmTravel()
{
    if (UNTravelSaveSubsystem* TravelSys = GetSubsystem<UNTravelSaveSubsystem>())
    {
        UE_LOG(LogTemp, Log, TEXT("[TravelSave]OnTravelSaveReady: Auto confirm travel."));
        TravelSys->ConfirmTravel();
    }
}

void UNGameInstance_Neon::CloseConfirmWidget()
{
    if (TravelConfirmWidgetInstance)
    {
        TravelConfirmWidgetInstance->RemoveFromParent();
        TravelConfirmWidgetInstance = nullptr;
    }
}

void UNGameInstance_Neon::CloseLoadingWidget()
{
    bTravelLoadingActive = false;
    if (ShouldUseMoviePlayerLoadingScreen())
    {
        EndMoviePlayerLoadingScreen();
    }

    if (LoadingWidgetInstance)
    {
        LoadingWidgetInstance->CloseWidget();

        if (bLoadingWidgetAttachedToViewport)
        {
            if (UGameViewportClient* GameViewport = GetGameViewportClient())
            {
                if (LoadingViewportWidget.IsValid())
                {
                    GameViewport->RemoveViewportWidgetContent(LoadingViewportWidget.ToSharedRef());
                }
            }
            bLoadingWidgetAttachedToViewport = false;
        }

        LoadingViewportWidget.Reset();
        LoadingWidgetInstance = nullptr;
    }

    PendingLoadingScreenType = ENLoadingScreenType::Default;
}

void UNGameInstance_Neon::OnWorldChanged(UWorld* OldWorld, UWorld* NewWorld)
{
    Super::OnWorldChanged(OldWorld, NewWorld);

    bSuppressNextClientTravelLoading = false;
    RequestSteamInviteFlowPump(TEXT("OnWorldChanged"));

    if (IsMainMenuWorld(NewWorld))
    {
        bPendingReturnToMainMenu = false;
        SetSessionFlowState(EOnlineSessionFlowState::None);

        TryStartPendingSteamLobbySearch(TEXT("MainMenuWorldChanged"));
    }

    if (bPendingPostDirectConnectInitialization && NewWorld && !IsMainMenuWorld(NewWorld))
    {
        TryFinalizePendingPostDirectConnectInitialization(TEXT("OnWorldChanged"));
    }

    if (RuntimeNetDriverMode == ENRuntimeNetDriverMode::SteamOnline &&
        NewWorld && IsServerWorld(NewWorld) && AcquireSessionApi() && SessionApi->GetNamedSession(GameSessionName) != nullptr)
    {
        RefreshOnlineSessionMetadataFromWorld();

        if (bPendingStartSessionAfterHostTravel)
        {
            FNamedOnlineSession* NamedSession = SessionApi->GetNamedSession(GameSessionName);
            const EOnlineSessionState::Type SessionState = NamedSession ? NamedSession->SessionState : EOnlineSessionState::NoSession;

            if (SessionState == EOnlineSessionState::Pending || SessionState == EOnlineSessionState::Ended)
            {
                if (!StartHandle.IsValid())
                {
                    StartHandle = SessionApi->AddOnStartSessionCompleteDelegate_Handle(OnStartSession);
                }

                const bool bStarted = SessionApi->StartSession(GameSessionName);
                UE_LOG(LogTemp, Log,
                    TEXT("[SteamSession] StartSession requested after host travel. Started=%d State=%d World=%s"),
                    bStarted ? 1 : 0,
                    static_cast<int32>(SessionState),
                    *GetNameSafe(NewWorld));

                if (!bStarted)
                {
                    if (StartHandle.IsValid())
                    {
                        SessionApi->ClearOnStartSessionCompleteDelegate_Handle(StartHandle);
                        StartHandle.Reset();
                    }
                    bPendingStartSessionAfterHostTravel = false;
                }
            }
            else if (SessionState == EOnlineSessionState::InProgress)
            {
                UE_LOG(LogTemp, Log, TEXT("[SteamSession] Session already in progress after host travel."));
                bPendingStartSessionAfterHostTravel = false;
            }
            else
            {
                UE_LOG(LogTemp, Log,
                    TEXT("[SteamSession] Deferring StartSession after host travel. State=%d World=%s"),
                    static_cast<int32>(SessionState),
                    *GetNameSafe(NewWorld));
            }
        }

        if (SessionFlowState == EOnlineSessionFlowState::Travelling)
        {
            SetSessionFlowState(EOnlineSessionFlowState::Hosted);
        }
    }

    // 목적지 맵 진입 시 위젯이 남아있으면 정리
    if (!bTravelLoadingActive || !NewWorld)
    {
        return;
    }

    if (!ShouldUseMoviePlayerLoadingScreen())
    {
        EnsureLoadingWidgetVisible();
    }

    const FString NewWorldName = NewWorld->GetName();
    const bool bIsTransitionMap = NewWorldName.Contains(TEXT("TransitionMap"));

    if (!bIsTransitionMap)
    {
        // 목적지 맵에 도착 → 1초 후 닫기
        NewWorld->GetTimerManager().ClearTimer(LoadingCloseTimerHandle);
        NewWorld->GetTimerManager().SetTimer(
            LoadingCloseTimerHandle,
            this,
            &UNGameInstance_Neon::CloseLoadingWidget,
            1.0f,
            false
        );
    }
}

void UNGameInstance_Neon::ServerTravelToHideout(bool bClearRaidCarriedItems, ANPlayerState* ClearedPlayerState)
{
    UWorld* World = GetWorld();
    if (!IsServerWorld(World))
    {
        return;
    }

    UE_LOG(LogTemp, Log,
        TEXT("[RaidResult]ServerTravelToHideout: ClearRaidCarriedItems=%d World=%s"),
        bClearRaidCarriedItems ? 1 : 0,
        *GetNameSafe(World));

    if (AGameStateBase* GameState = World->GetGameState())
    {
        for (APlayerState* PlayerStateBase : GameState->PlayerArray)
        {
            ANPlayerState* NeonPlayerState = Cast<ANPlayerState>(PlayerStateBase);
            if (!NeonPlayerState)
            {
                continue;
            }

            AController* OwningController = NeonPlayerState->GetOwningController();
            APlayerCharacter* PlayerCharacterPawn = OwningController ? Cast<APlayerCharacter>(OwningController->GetPawn()) : nullptr;
            const bool bShouldClearThisPlayer = PlayerCharacterPawn && PlayerCharacterPawn->bIsDead;

            if (bShouldClearThisPlayer)
            {
                UE_LOG(LogTemp, Log,
                    TEXT("[RaidResult]ServerTravelToHideout: Clearing dead player inventory. PlayerId=%s"),
                    *NeonPlayerState->GetLocalPlayerId());
                NeonPlayerState->ClearRaidCarriedInventoryAndEquipment();
            }
        }
    }

    const FString URL = MakeTravelURL(HideoutMapPath, TEXT(""));
    if (UNTravelSaveSubsystem* TravelSys = GetSubsystem<UNTravelSaveSubsystem>())
    {
        UpdateLiveSessionMetadata(ENGamePhase::Hideout, &URL);
        SetSessionFlowState(EOnlineSessionFlowState::Travelling);
        PendingLoadingScreenType = ResolveLoadingScreenTypeFromURL(URL);
        TravelSys->RequestTravelWithSave(URL);
    }

    //World->SeamlessTravel(URL, false);
}
