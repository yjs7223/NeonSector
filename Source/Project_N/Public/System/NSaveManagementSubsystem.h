// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ItemStructures.h"
#include "NSaveManagementSubsystem.generated.h"

class UNSaveGame_Profile;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnUpdateSlotByCache, const FString)
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnPlayerSaveFinished, const FString&, bool)
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnPlayerLoadFinished, const FString&, bool)
/**
 * 
 */
UCLASS()
class PROJECT_N_API UNSaveManagementSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	//로드된 데이터캐시(캐시는 인벤토리와 장비창 따로)
	//세이브, 로드 함수
	UFUNCTION(BlueprintCallable)
	void SavePlayerProfileData(FString p_PlayerId, UNSaveGame_Profile* p_SaveProfile);

	UFUNCTION(BlueprintCallable)
	void LoadPlayerProfileData(FString p_PlayerId);

	UFUNCTION(BlueprintCallable)
	bool Debug_DeletePlayerProfileData(FString p_PlayerId);

	UFUNCTION(BlueprintCallable)
	void Debug_ClearProfileCache();

	//비동기 불러오기가 완료되었을때 호출할 델리게이트 (PS의 불러오기 완료 함수 바인딩)
	FOnUpdateSlotByCache OnUpdateSlotByCache;
	FOnPlayerSaveFinished OnPlayerSaveFinished;
	FOnPlayerLoadFinished OnPlayerLoadFinished;

	//캐시에서 세이브데이터 가져오는 함수
	UNSaveGame_Profile* GetProfileCacheDataById(FString p_PlayerId);

private:
	//비동기 함수 델리게이트에 추가될 함수
	//저장 이후 호출
	void OnSaveSuccess(const FString& p_PlayerId, const int32 p_Index, bool p_bIsSuccess);

	//불러오기 이후 호출
	void OnLoadSuccess(const FString& p_PlayerId, const int32 p_Index, class USaveGame* p_Save);

	//불러오기하면 저장될 세이브데이터 캐시
	TMap<FString, TObjectPtr<UNSaveGame_Profile>> ProfileCaches;

	//bool bIsSaveSuccess = false;
};
