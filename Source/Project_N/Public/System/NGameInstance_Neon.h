// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Interfaces/OnlineExternalUIInterface.h"
#include "OnlineSessionSettings.h"
#include "Engine/EngineBaseTypes.h"
#include "TimerManager.h"
#include "NeonCoreTypes.h"
#include "Blueprint/UserWidget.h"
#include "Widgets/SWidget.h"
#include "System/NLoadingScreenWidgetBase.h"
#include "steam/steam_api.h"
#include "NGameInstance_Neon.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnSessionStateChangedNative, int32)

UENUM(BlueprintType)
enum class EOnlineSessionFlowState : uint8
{
    None        UMETA(DisplayName = "None"),
    Hosting     UMETA(DisplayName = "Hosting"),
    Hosted      UMETA(DisplayName = "Hosted"),
    Finding     UMETA(DisplayName = "Finding"),
    Joining     UMETA(DisplayName = "Joining"),
    Joined      UMETA(DisplayName = "Joined"),
    Travelling  UMETA(DisplayName = "Travelling"),
    Closing     UMETA(DisplayName = "Closing"),
    Failed      UMETA(DisplayName = "Failed"),
};

UENUM()
enum class ENRuntimeNetDriverMode : uint8
{
    SteamOnline,
    LanIp
};

/**
 * 
 */
UCLASS()
class PROJECT_N_API UNGameInstance_Neon : public UGameInstance
{
	GENERATED_BODY()

public:
    virtual void Init() override;
    virtual void OnWorldChanged(UWorld* OldWorld, UWorld* NewWorld) override;
    void StartClientTravelLoading(const FString& TravelURL);
    bool ConsumeSuppressedClientTravelLoading();
    virtual void Shutdown() override;

    //Steam Session base
    // === UI/버튼 등에서 호출 ===
    UFUNCTION(BlueprintCallable)
    void StartHosting(int32 MaxPublicPlayers = 4);

    UFUNCTION(BlueprintCallable)
    void FindSessions(int32 MaxToFind = 100);

    UFUNCTION(BlueprintCallable)
    void JoinFoundSession(int32 ResultIndex);

    UFUNCTION(BlueprintCallable)
    void ShutdownSession();

    UFUNCTION(BlueprintCallable, Category = "Project_N|Online")
    bool OpenSessionInviteOverlay();

    UFUNCTION(BlueprintCallable, Category = "Project_N|Online")
    void RefreshOnlineSessionMetadataFromWorld();


    // === Online Session API ===
    IOnlineSessionPtr SessionApi;
    TSharedPtr<FOnlineSessionSettings> CachedHostSettings;
    TSharedPtr<FOnlineSessionSearch> CachedSearch;

    FName GameSessionName = TEXT("NeonSession");

    FOnSessionStateChangedNative OnSessionStateChanged;

    EOnlineSessionFlowState GetSessionFlowState() const { return SessionFlowState; }
    FString ConsumePendingMainMenuMessage();
    void ReturnToMainMenuWithMessage(const FString& InMessage, bool bForceMessage = false);
private:
    // === Delegates ===
    FOnCreateSessionCompleteDelegate OnCreateSession;
    FDelegateHandle CreateHandle;

    FOnDestroySessionCompleteDelegate OnDestroySession;
    FDelegateHandle DestroyHandle;

    FOnFindSessionsCompleteDelegate OnFindSession;
    FDelegateHandle FindHandle;

    FOnJoinSessionCompleteDelegate OnJoinSession;
    FDelegateHandle JoinHandle;

    FOnStartSessionCompleteDelegate OnStartSession;
    FDelegateHandle StartHandle;

    FOnSessionInviteReceivedDelegate OnInviteReceived;
    FDelegateHandle InviteReceivedHandle;

    FOnSessionUserInviteAcceptedDelegate OnInviteAccepted;
    FDelegateHandle InviteAcceptedHandle;

    FOnExternalUIChangeDelegate OnExternalUIChange;
    FDelegateHandle ExternalUIChangeHandle;

private:
    // === Callbacks ===
    void OnCb_CreateSession(FName InSessionName, bool bOk);
    void OnCb_DestroySession(FName InSessionName, bool bOk);
    void OnCb_FindSessions(bool bOk);
    void OnCb_JoinSession(FName InSessionName, EOnJoinSessionCompleteResult::Type JoinResult);
    void OnCb_StartSession(FName InSessionName, bool bOk);
    void OnCb_InviteReceived(const FUniqueNetId& UserId, const FUniqueNetId& FromId, const FString& AppId, const FOnlineSessionSearchResult& InviteResult);
    void OnCb_InviteAccepted(const bool bWasSuccessful, const int32 LocalUserNum,
        TSharedPtr<const FUniqueNetId> UserId, const FOnlineSessionSearchResult& InviteResult);
    void OnCb_ExternalUIChange(bool bIsOpening);


private:
    // === Helpers ===
    bool AcquireSessionApi();
    TSharedPtr<const FUniqueNetId> GetNetId() const;
    void SetSessionFlowState(EOnlineSessionFlowState NewState);
    ENGamePhase ResolveSessionGamePhase() const;
    FString ResolveSessionCurrentMap() const;
    FString ResolveSessionBuildVersion() const;
    FString ResolveHostDisplayName() const;
    bool IsJoinableSessionPhase(ENGamePhase Phase) const;
    void FillHostSessionMetadata(FOnlineSessionSettings& Settings);
    bool UpdateLiveSessionMetadata(ENGamePhase PhaseOverride, const FString* MapOverride = nullptr);
    bool TryGetSearchResultGamePhase(const FOnlineSessionSearchResult& SearchResult, ENGamePhase& OutPhase) const;
    bool CanJoinSearchResult(const FOnlineSessionSearchResult& SearchResult, FString& OutReason) const;
    void ParsePendingSteamLobbyJoinFromCommandLine();
    bool TryJoinPendingSteamLobbyFromSearchResults();
    bool TryStartPendingSteamLobbySearch(const TCHAR* Reason);
    void CancelActiveFindSessionsForSteamInvite();
    bool TryQueueSteamLobbyDirectConnect(const CSteamID& LobbyId, const TCHAR* Reason);
    bool ExtractSteamConnectAddress(const FString& InConnectionURL, FString& OutConnectAddress) const;
    void QueuePendingSteamDirectConnect(const FString& ConnectAddress, const FString& SourceLabel);
    bool TryStartPendingSteamDirectConnect();
    bool IsValidPlayerProfile(const FPlayerProfileData& Profile) const;
    bool ResolveCurrentSteamLocalPlayerProfile(FPlayerProfileData& OutProfile) const;
    bool EnsureSteamLocalPlayerProfileReady(const TCHAR* Reason);
    void RequestSteamInviteFlowPump(const TCHAR* Reason);
    void PumpSteamInviteFlow();
    bool TryFinalizePendingPostDirectConnectInitialization(const TCHAR* Reason);
    void RegisterSteamInviteCallbacks();
    void UnregisterSteamInviteCallbacks();
    void ApplyRuntimeNetDriverMode(ENRuntimeNetDriverMode NewMode);
    void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString);
    void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString);
    void QueueMainMenuMessage(const FString& InMessage, bool bForce = false);
    bool IsMainMenuWorld(const UWorld* World) const;
    STEAM_CALLBACK_MANUAL(UNGameInstance_Neon, OnSteamRichPresenceJoinRequested, GameRichPresenceJoinRequested_t, SteamRichPresenceJoinRequestedCallback);
    STEAM_CALLBACK_MANUAL(UNGameInstance_Neon, OnSteamLobbyJoinRequested, GameLobbyJoinRequested_t, SteamLobbyJoinRequestedCallback);
    STEAM_CALLBACK_MANUAL(UNGameInstance_Neon, OnSteamLobbyDataUpdated, LobbyDataUpdate_t, SteamLobbyDataUpdateCallback);

public:
    //Lan server base
    // ----- Hosting / Join ----- 호스팅 조인 함수
    UFUNCTION(BlueprintCallable, Category = "Project_N|Online")
    void HostListen(const FString& MapPath);

    UFUNCTION(BlueprintCallable, Category = "Project_N|Online")
    void JoinByIP(const FString& Address);

    // ----- Travel ----- 레벨이동함수
    UFUNCTION(BlueprintCallable, Category = "Project_N|Travel")
    void ServerTravelToRaid(int p_MapPathNum);

    UFUNCTION(BlueprintCallable, Category = "Project_N|Travel")
    void ServerTravelToHideout(bool bClearRaidCarriedItems = false, class ANPlayerState* ClearedPlayerState = nullptr);

    UPROPERTY(EditDefaultsOnly, Category = "Project_N|Travel")
    TSubclassOf<UNLoadingScreenWidgetBase> LoadingWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "Project_N|Travel")
    TSubclassOf<UUserWidget> TravelConfirmWidgetClass;


private:
    //유틸
    static bool IsServerWorld(const UWorld* World);
    static FString MakeTravelURL(const FString& MapPath, const FString& Options);
    ENLoadingScreenType ResolveLoadingScreenTypeFromURL(const FString& TravelURL) const;
    bool ShouldUseMoviePlayerLoadingScreen() const;
    void EnsureLoadingWidgetVisible();
    void BeginMoviePlayerLoadingScreen();
    void EndMoviePlayerLoadingScreen();

    void OnLoadingChanged(bool bIsLoading);
    void CloseLoadingWidget();
    void AutoConfirmTravel();

    UFUNCTION()
    void OnTravelSaveReady_Handler();

    void CloseConfirmWidget();

    UPROPERTY()
    TObjectPtr<UNLoadingScreenWidgetBase> LoadingWidgetInstance;

    UPROPERTY()
    TObjectPtr<UUserWidget> TravelConfirmWidgetInstance;

    TSharedPtr<SWidget> LoadingViewportWidget;
    bool bLoadingWidgetAttachedToViewport = false;
    bool bTravelLoadingActive = false;
    bool bMoviePlayerLoadingActive = false;
    bool bSuppressNextClientTravelLoading = false;
    ENLoadingScreenType PendingLoadingScreenType = ENLoadingScreenType::Default;
    FTimerHandle LoadingCloseTimerHandle;
    FTimerHandle TravelConfirmDelayTimerHandle;

public:
    // 맵 경로(권장: /Game/Maps/L_Hideout, /Game/Maps/L_Raid)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project_N|Travel")
    FString HideoutMapPath = TEXT("/Game/Level/L_HideOut1");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project_N|Travel")
    FString MainMenuMapPath = TEXT("/Game/Level/L_MainMenuLevel");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project_N|Travel")
    FString RaidMapPath0 = TEXT("/Game/Level/L_Raid_Test");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project_N|Travel")
    FString RaidMapPath1 = TEXT("/Game/Level/L_Raid_Test");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Project_N|Travel")
    FString RaidMapPath2 = TEXT("/Game/Level/L_Raid_Test");

public:
    // HUD InfoWidget(O키 토글) 표시 상태 — 레벨 이동 후에도 유지
    bool bHelpUIVisible = true;

private:
    EOnlineSessionFlowState SessionFlowState = EOnlineSessionFlowState::None;
    bool bRestartHostingAfterDestroy = false;
    int32 PendingHostMaxPublicPlayers = 4;
    bool bFindRetryWithoutFilters = false;
    bool bPendingStartSessionAfterHostTravel = false;
    bool bPendingSteamLobbyAutoJoin = false;
    bool bPendingSteamLobbySearchStarted = false;
    bool bPendingSteamInviteOverlayResolution = false;
    bool bPendingSteamOverlaySearchJoin = false;
    bool bSteamInviteCallbacksRegistered = false;
    bool bPendingSteamDirectConnect = false;
    bool bPendingPostDirectConnectInitialization = false;
    FString PendingSteamLobbyId;
    FString PendingSteamDirectConnectAddress;
    FTimerHandle SteamInviteFlowPumpHandle;
    bool bPendingReturnToMainMenu = false;
    bool bReturnToMainMenuAfterDestroy = false;
    FString PendingMainMenuMessage;
    ENRuntimeNetDriverMode RuntimeNetDriverMode = ENRuntimeNetDriverMode::SteamOnline;
};
