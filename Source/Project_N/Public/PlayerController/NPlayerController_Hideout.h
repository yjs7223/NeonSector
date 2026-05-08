// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NHideoutRaidTypes.h"
#include "NPlayerController.h"
#include "NHideOutPreviewBase.h"
#include "NHideOutModuleBase.h"
#include "NPlayerController_Hideout.generated.h"

class ANHideoutRaidStartZone;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnOpenRaidStartLobby, ANHideoutRaidStartZone*)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnUpdateRaidStartLobby, const FHideoutRaidLobbySnapshot&)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnCloseRaidStartLobby, ANHideoutRaidStartZone*)
DECLARE_MULTICAST_DELEGATE_OneParam(FOnHideoutInviteStatusChanged, const FString&)

/**
 * 
 */
UCLASS()
class PROJECT_N_API ANPlayerController_Hideout : public ANPlayerController
{
	GENERATED_BODY()
	
public:
	ANPlayerController_Hideout();

	FOnOpenRaidStartLobby OnOpenRaidStartLobby;
	FOnUpdateRaidStartLobby OnUpdateRaidStartLobby;
	FOnCloseRaidStartLobby OnCloseRaidStartLobby;
	FOnHideoutInviteStatusChanged OnHideoutInviteStatusChanged;


protected:
	virtual void BeginPlay() override;

	virtual void PlayerTick(float DeltaTime) override;
	
	virtual void SetupInputComponent() override;
	virtual bool CanHandleMenuHotkeys() const override;
	virtual void RestoreGameIMC() override;
	virtual void ApplyCursorHiddenInputMode() override;
	virtual void ApplyCursorVisibleInputMode() override;


public:
	UFUNCTION(BlueprintCallable)
	void DebugFunc();

	//플레이어 데이터 등록
	UFUNCTION(BlueprintCallable)
	bool Request_RegisterHideoutData();

	UFUNCTION(Server, Reliable)
	void Server_RegisterHideoutData();

	UFUNCTION(Client, Reliable)
	void Client_RegisterHideoutData(const TArray<FPlayerProfileData>& p_HideoutDatas);

	//레디 상태 갱신
	UFUNCTION(BlueprintCallable)
	void Request_SetReady(bool p_bIsReady);

	UFUNCTION(BlueprintCallable)
	void Request_OpenSteamInviteOverlay();

	UFUNCTION(Server, Reliable)
	void Server_SetReady(bool p_bIsReady);

	UFUNCTION(Client, Reliable)
	void Client_SetReady(const TArray<FPlayerProfileData>& p_HideoutDatas);

	UFUNCTION(Client, Reliable)
	void Client_OpenRaidStartLobby(ANHideoutRaidStartZone* RaidStartZone, const FHideoutRaidLobbySnapshot& Snapshot);

	UFUNCTION(Client, Reliable)
	void Client_UpdateRaidStartLobby(const FHideoutRaidLobbySnapshot& Snapshot);

	UFUNCTION(Client, Reliable)
	void Client_CloseRaidStartLobby(ANHideoutRaidStartZone* RaidStartZone);

	//2026-02-19 하이드아웃 모듈 설치 RPC
	UFUNCTION(Server, Reliable)
	void Server_SpawnHideoutModule(FVector Location, FRotator Rotation);

	//2026-02-19 하이드아웃 모듈 설치 함수
	void HideOutBuildModule();

	//2026-02-19 하이드아웃 모듈 설치 확정
	void ConfirmBuild();

	//2026-02-21 하이드아웃 모듈 설치 시 프리뷰 회전 함수
	void RotatePreview(float Direction);

	//프리뷰 왼쪽 회전
	void RotateLeft();

	//프리뷰 오른쪽 회전
	void RotateRight();

	//설치한 모듈 다른 곳으로 이동시키기
	void ReLocateMode(ANHideoutModuleBase* TargetModule);

	//이미 설치한 모듈 이동시키기
	void SelectModule();

	//모듈 설치 전 재료 확인하는 함수, 없으면 프리뷰 실행 안됨
	bool HasEnoughItem(FName DefId, int32 RequiredQuantity);

	//모듈 설치 시 재료 소모하는 함수
	bool UseItem(FName DefId, int32 QuantityToUse);
	//왼쪽 클릭
	void OnLeftClick();
	UPROPERTY()
	ANHideOutPreviewBase* HideOutPreview;

	//프리뷰 액터 모듈 선택
	UPROPERTY(EditAnywhere, Category = "Hideout")
	TSubclassOf<ANHideOutPreviewBase> HideOutPreviewClass;

	//원본 액터 모듈 선택
	UPROPERTY(EditAnywhere, Category = "Hideout")
	TSubclassOf<ANHideoutModuleBase> HideOutModuleClass;

protected:
	FTimerHandle initHandle;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|UI")
	TSubclassOf<UUserWidget> HideoutWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|UI")
	TSubclassOf<UUserWidget> RaidStartLobbyWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> HideoutWidget;

	UPROPERTY()
	TObjectPtr<UUserWidget> RaidStartLobbyWidget;


	bool bCompleteInit = false;

	//2026-02-23
	//설치 모드이면 true, 아니면 false
	bool bIsBuildMode = false;

private:
	void HandleSteamInviteInput();
	void ApplyHideoutInteractiveInputMode();
	void ApplyHideoutInteractiveInputModeDeferred();

	FTimerHandle HideoutInputModeRefreshHandle;

	UPROPERTY(EditDefaultsOnly, Category = "Neon|Input")
	TObjectPtr<UInputAction> IA_OpenSteamInvite;
};
