// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_GameOverWidget.generated.h"

class UButton;
class UAudioComponent;
class UProgressBar;
class USoundBase;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGameOverContinueClicked);

UCLASS()
class NEONUI_API UNUI_GameOverWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "GameOver")
	void SetupGameOverResult(
		bool bInSurvived,

		int32 InStartLevel,
		int32 InStartExp,
		int32 InStartExpToNextLevel,
		int32 InFinalLevel,
		int32 InFinalExp,
		int32 InFinalExpToNextLevel);

	UPROPERTY(BlueprintAssignable, Category = "GameOver")
	FOnGameOverContinueClicked OnContinueClicked;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Continue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Result;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Level;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_Exp;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ProgressBar_Exp;

	UFUNCTION()
	void HandleContinueClicked();

private:
	void RefreshDisplayedState();
	void UpdateResultText() const;
	float CalculateExpAnimationDuration(int32 ExpGain) const;
	int32 CalculateTotalExpGain() const;
	int32 CalculateNextLevelRequiredExp(int32 CurrentRequiredExp) const;
	void BuildDisplayedStateFromGain(int32 GainedExp, int32& OutLevel, int32& OutExp, int32& OutExpToNextLevel) const;
	void StartLoadingLoopSound();
	void UpdateLoadingLoopSound(float EasedAlpha);
	void StopLoadingLoopSound(float FadeOutDuration);
	void StartResultBgm();
	void StopResultBgm(float FadeOutDuration);
	void PlayProgressTickSounds(float EasedAlpha);
	void PlayCompletionSound();
	void PlayGameOverSound(USoundBase* Sound) const;
	void ResetExpSoundState();

	bool bSurvived = false;
	bool bAnimationActive = false;

	float AnimationElapsed = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Animation")
	float ExpRevealDelay = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Animation")
	float ExpAnimationDuration = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Animation")
	bool bUseDynamicExpAnimationDuration = true;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Animation", meta = (ClampMin = "0.1"))
	float ExpAnimationMinDuration = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Animation", meta = (ClampMin = "0.1"))
	float ExpAnimationMaxDuration = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Animation", meta = (ClampMin = "1.0"))
	float ExpAnimationReferenceGain = 10000.0f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Animation", meta = (ClampMin = "0.0"))
	float ExpAnimationDurationPerGainDoubling = 0.75f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Animation", meta = (ClampMin = "0.01", ClampMax = "0.49"))
	float ExpAnimationEaseSectionRatio = 0.2f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound")
	TObjectPtr<USoundBase> LoadingLoopSound;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound", meta = (ClampMin = "0.0"))
	float LoadingLoopSoundStartVolume = 0.2f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound", meta = (ClampMin = "0.0"))
	float LoadingLoopSoundEndVolume = 0.35f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound", meta = (ClampMin = "0.1"))
	float LoadingLoopSoundStartPitch = 0.9f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound", meta = (ClampMin = "0.1"))
	float LoadingLoopSoundEndPitch = 1.15f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound", meta = (ClampMin = "0.0"))
	float LoadingLoopSoundFadeOutDuration = 0.15f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound")
	TObjectPtr<USoundBase> ProgressTick25Sound;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound")
	TObjectPtr<USoundBase> ProgressTick50Sound;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound")
	TObjectPtr<USoundBase> ProgressTick75Sound;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound")
	TObjectPtr<USoundBase> LoadingCompleteSound;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound")
	TObjectPtr<USoundBase> LevelUpSound;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound")
	TObjectPtr<USoundBase> SuccessBgmSound;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound")
	TObjectPtr<USoundBase> FailureBgmSound;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound", meta = (ClampMin = "0.0"))
	float ResultBgmVolume = 0.65f;

	UPROPERTY(EditDefaultsOnly, Category = "GameOver|Sound", meta = (ClampMin = "0.1"))
	float ResultBgmPitch = 1.0f;

	int32 StartLevel = 1;
	int32 StartExp = 0;
	int32 StartExpToNextLevel = 100;

	int32 FinalLevel = 1;
	int32 FinalExp = 0;
	int32 FinalExpToNextLevel = 100;

	int32 DisplayLevel = 1;
	int32 DisplayExp = 0;
	int32 DisplayExpToNextLevel = 100;

	int32 TotalExpGain = 0;
	float ActiveExpAnimationDuration = 3.0f;

	bool bLoadingLoopSoundStarted = false;
	bool bPlayedProgressTick25Sound = false;
	bool bPlayedProgressTick50Sound = false;
	bool bPlayedProgressTick75Sound = false;
	bool bPlayedLoadingCompleteSound = false;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> LoadingLoopAudioComponent;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ResultBgmAudioComponent;
};
