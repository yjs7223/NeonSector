// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NeonCoreTypes.h"
#include "TimerManager.h"
#include "NQuestDefinition.h"
#include "NPlayerController.generated.h"


class UInputMappingContext;
class UInputAction;
class UNInventoryComponent;
class UUserWidget;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnUpdateReadyChanged, const TArray<FPlayerProfileData>&)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnOpenQuestUI, const TArray<FName>&)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnBindInvenComp, UNInventoryComponent*)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnBindEquipComp, UNInventoryComponent*)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnBindStashComp, UNInventoryComponent*)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnBindItemBoxComp, UNInventoryComponent*)
DECLARE_MULTICAST_DELEGATE(FOnOpenInven)
DECLARE_MULTICAST_DELEGATE(FOnCloseInven)
DECLARE_MULTICAST_DELEGATE(FOnOpenItemBox)
DECLARE_MULTICAST_DELEGATE(FOnCloseItemBox)
DECLARE_MULTICAST_DELEGATE(FOnOpenMapUI)
DECLARE_MULTICAST_DELEGATE(FOnCloseMapUI)
DECLARE_MULTICAST_DELEGATE(FOnUseSelectedItem)
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnStartGenItemSlotUI, float, int32)
DECLARE_MULTICAST_DELEGATE(FOnOpenCharacterUI)
DECLARE_MULTICAST_DELEGATE(FOnCloseCharacterUI)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnOpenMenuRootTab, int32)
DECLARE_MULTICAST_DELEGATE(FOnCloseMenuRoot)
DECLARE_DELEGATE_RetVal_OneParam(bool, FOnQuickSlotUseRequested, int32)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnShowGlobalMessage, const FString&)

/**
 *
 */


UCLASS()
class PROJECT_N_API ANPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANPlayerController();

	enum class EManagedMenuTab : uint8
	{
		None,
		Inventory,
		Map,
		Character,
		Quest,
		Settings
	};

	enum class ECursorUIReason : uint8
	{
		ManagedMenu = 1 << 0,
		QuestAccept = 1 << 1,
		RaidStartLobby = 1 << 2,
		RaidResult = 1 << 3
	};

	FOnOpenQuestUI OnOpenQuestUI;
	FOnUpdateReadyChanged OnUpdateReadyChanged;
	FOnBindInvenComp OnBindInvenComp;
	FOnBindEquipComp OnBindEquipComp;
	FOnBindStashComp OnBindStashComp;
	FOnBindItemBoxComp OnBindItemBoxComp;
	FOnOpenInven OnOpenInven;
	FOnCloseInven OnCloseInven;
	FOnUseSelectedItem OnUseSelectedItem;
	FOnOpenMapUI OnOpenMapUI;
	FOnCloseMapUI OnCloseMapUI;
	FOnOpenItemBox OnOpenItemBox;
	FOnCloseItemBox OnCloseItemBox;
	FOnStartGenItemSlotUI OnStartGenItemSlotUI;
	FOnOpenCharacterUI OnOpenCharacterUI;
	FOnCloseCharacterUI OnCloseCharacterUI;
	FOnOpenMenuRootTab OnOpenMenuRootTab;
	FOnCloseMenuRoot OnCloseMenuRoot;
	FOnQuickSlotUseRequested OnQuickSlotUseRequested;
	FOnShowGlobalMessage OnShowGlobalMessage;
	//컨트롤러에 PlayerState 객체가 추가될때 호출되는 replicate함수(호스트는 호출 안됨)
	virtual void OnRep_PlayerState() override;



protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void PreClientTravel(const FString& PendingURL, ETravelType TravelType, bool bIsSeamlessTravel) override;

	virtual void PlayerTick(float DeltaTime) override;

	virtual void SetupInputComponent() override;

	// 로컬 플레이어에게 NPC 퀘스트 수락창을 생성/표시하고,
	// InitQuestUI를 호출해 위젯이 PendingQuestIdsForUI를 읽도록 만듦
	void HandleOpenQuestUI(const TArray<FName>& QuestIds);
protected:
	void OnMove(const struct FInputActionValue& Value);
	void OnSprintPressed();
	void OnSprintReleased();
	//void OnInteract();

	//yaw값 업데이트
	void UpdateAimYaw(float DeltaTime);
	void TryInitializeOwnedPlayerState();
	void UseQuickSlot0();
	void UseQuickSlot1();
	void UseQuickSlot2();
	void UseQuickSlot3();
	void HandleQuickSlotInput(int32 QuickSlotIndex);
	bool TryUseInventoryItemAtIndex_Server(int32 InventoryIndex);

public:
    // 캐릭터 프로퍼티
	class ANCharacter_Player* GetPlayerCharacter() const;

	UFUNCTION(Exec)
	void ToggleGodMode();


	UFUNCTION(BlueprintCallable)
	void RequestPlayerUIUpdate();

	UFUNCTION(Server, Reliable)
	void ServerUIUpdate();

	UFUNCTION(NetMulticast, Reliable)
	void MultiCastUIUpdate();

	//안씀
	UFUNCTION(BlueprintCallable)
	void Debug_SaveGameString();

	UFUNCTION(BlueprintCallable)
	void Debug_LoadGameString();

	// 총 장착 상태에 따라 커서 변경
	UFUNCTION(BlueprintCallable)
	void UpdateWeaponCursor(bool bWeaponEquipped);

	UFUNCTION(BlueprintCallable)
	void OpenPlayerInven();

	UFUNCTION(BlueprintCallable)
	void OpenPlayerInvenWithItemBox();

	UFUNCTION(BlueprintCallable)
	void ClosePlayerInven();

	UFUNCTION(BlueprintCallable)
	void OpenMapUI();

	UFUNCTION(BlueprintCallable)
	void CloseMapUI();

	//플레이어가 상자를 파밍 후 닫을때 상자 닫는 애니메이션 실행하는 서버 RPC
	UFUNCTION(Server, Reliable)
	void Server_CloseCurrentCrate();

	UFUNCTION(BlueprintCallable)
	void Request_UseSelectedItem(ENSlotType p_SlotType, int32 p_Index);

	UFUNCTION(BlueprintCallable)
	void Request_UseQuickSlot(int32 QuickSlotIndex);

	UFUNCTION(Server, Reliable)
	void Server_UseSelectedItem(ENSlotType p_SlotType, int32 p_Index);

	UFUNCTION(Server, Reliable)
	void Server_UseQuickSlot(int32 QuickSlotIndex);

	UFUNCTION(Client, Reliable)
	void Client_UseSelectedItem(ENSlotType p_SlotType, int32 p_Index);

	UFUNCTION(BlueprintCallable)
	void StartGen(float rate, int32 index);

		UFUNCTION(BlueprintCallable)
		void OpenCharacterUI();

		UFUNCTION(BlueprintCallable)
		void CloseCharacterUI();

		UFUNCTION(BlueprintCallable)
		void OpenQuestUI();

		UFUNCTION(BlueprintCallable)
		void CloseQuestUI();

	UFUNCTION(BlueprintCallable)
	void ToggleCharacterUI();

	UFUNCTION(BlueprintCallable)
	void ToggleMapUI();

	UFUNCTION(BlueprintCallable)
	void ToggleQuestUI();

	UFUNCTION(BlueprintCallable)
	void ToggleInventoryMenu();

	UFUNCTION(BlueprintCallable)
	void ShowGlobalMessage(const FString& InMessage);

	void HandleMapMenuHotkey();
	void HandleCharacterMenuHotkey();
	void HandleQuestMenuHotkey();
	void HandleInventoryMenuHotkey();
	void HandleEscapeMenuHotkey();
	void RequestMenuTabFromUI(int32 TabIndex);

	// MenuRootWidget에서 열릴 때 호출 - 게임 IMC → UI IMC 전환
	virtual void SwitchToUIIMC();

	// MenuRootWidget에서 닫힐 때 호출 - UI IMC → 게임 IMC 복구
	virtual void RestoreGameIMC();
	void SetCursorUIReason(ECursorUIReason Reason, bool bActive);
	void RefreshCursorVisibilityForUIState();

	void NormalizeMenuUIState();
	void ForceCloseMenuUIState();

	// 죽은 플레이어가 5초 뒤 생존 중인 다른 플레이어를 관전하도록 시작
	void BeginDeathSpectating();

	// 서버에서 받은 NPC 퀘스트 목록을 로컬에 저장한 뒤 퀘스트 수락 UI를 염
	UFUNCTION(Client, Reliable)
	void Client_HandleOpenQuestUI(const TArray<FName>& QuestIds);


	// 퀘스트 수락 요청을 서버에서 처리
    // 현재 구조에서는 서버가 공유 퀘스트를 생성하고,
    // 생성된 퀘스트 진행도를 모든 플레이어 클라이언트에 동기화
	UFUNCTION(Server, Reliable)
	void Server_RequestAcceptQuest(FName QuestId);


	// 서버에서 내려준 공유 퀘스트 진행도 스냅샷을 로컬 퀘스트 서브시스템에 반영
	UFUNCTION(Client, Reliable)
	void Client_SyncAcceptedQuest(const FQuestProgressSyncData& QuestData);

	UPROPERTY()
	TArray<FName> PendingQuestIdsForUI;


	// 퀘스트 수락 UI 초기화 시 사용할 NPC 퀘스트 목록 임시 저장값을 반환
	UFUNCTION(BlueprintCallable)
	TArray<FName> GetPendingQuestIdsForUI() const;

	UFUNCTION(Server, Reliable)
	void Server_RequestTurnInQuest(FName QuestId);

	UFUNCTION(Client, Reliable)
	void Client_UnlockQuest(FName QuestId);

protected:
	virtual void ApplyCursorVisibleInputMode();
	virtual void ApplyCursorHiddenInputMode();
	bool HasCursorUIReason(ECursorUIReason Reason) const;
	bool HasAnyCursorUIReason() const;
	void LogCursorState(const TCHAR* Context) const;
	void DetectUnexpectedCursorStateChange();

	virtual bool CanHandleMenuHotkeys() const;
	bool IsQuestAcceptUIOpen() const;
	void HandleManagedMenuHotkey(EManagedMenuTab RequestedTab);
	void OpenManagedMenu(EManagedMenuTab Tab);
	void CloseManagedMenu();
	void SwitchManagedMenuTab(EManagedMenuTab NextTab);
	void BroadcastManagedMenuOpened(EManagedMenuTab Tab);
	void BroadcastManagedMenuClosed(EManagedMenuTab Tab);
	void SyncLegacyMenuFlags();
	bool IsManagedMenuOpen() const;

	// 현재 멀티플레이 상태에서 관전 전환을 해야 하는지 검사
	bool ShouldStartDeathSpectating() const;

	// 5초 대기 후 실제 관전 대상을 찾아 카메라를 넘김
	void TryStartSpectatingAlivePlayer();

	// 로컬 플레이어를 제외한 살아있는 플레이어 캐릭터를 찾음
	class APlayerCharacter* FindAliveSpectateTarget() const;

protected:
	//Input
	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputMappingContext> IMC_Player;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputMappingContext> IMC_UI;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputMappingContext> IMC_Character;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_Move;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_Sprint;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_Interact;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_OpenInven;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_CloseInven;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_UseItem;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_QuickSlot1;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_QuickSlot2;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_QuickSlot3;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_QuickSlot4;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_OpenMap;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_CloseMap;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_OpenCharacter;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_CloseCharacter;

	//UI
	UPROPERTY(EditDefaultsOnly, Category = "Neon|UI")
	TSubclassOf<UUserWidget> RaidDebugHUDClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<UUserWidget> RaidDebugHUD;

	// 사망 직후 바로 화면이 바뀌지 않도록 관전 전환 타이머를 보관
	FTimerHandle DeathSpectateTimerHandle;

	// 요청사항대로 사망 후 5초 뒤 관전을 시작
	UPROPERTY(EditDefaultsOnly, Category = "Neon|Spectator")
	float DeathSpectateDelay = 5.f;

	// 퀘스트 UI 인스턴스
	UPROPERTY()
	TObjectPtr<UUserWidget> QuestAcceptWidget;

	// 퀘스트 UI 클래스 (에디터에서 설정)
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> QuestAcceptWidgetClass;

	bool bCharacterUIOpen = false;
	bool bMapUIOpen = false;
	EManagedMenuTab CurrentManagedMenuTab = EManagedMenuTab::None;
	uint8 ActiveCursorUIReasonMask = 0;
	mutable bool bLastLoggedShowMouseCursor = false;
	mutable bool bHasLoggedInitialCursorState = false;


};
