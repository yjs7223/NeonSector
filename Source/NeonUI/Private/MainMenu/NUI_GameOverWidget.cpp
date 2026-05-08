// Fill out your copyright notice in the Description page of Project Settings.


#include "MainMenu/NUI_GameOverWidget.h"

#include "Components/AudioComponent.h"
#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	float ApplySegmentedExpEase(float Alpha, float EaseSectionRatio)
	{
		const float ClampedAlpha = FMath::Clamp(Alpha, 0.0f, 1.0f);
		const float ClampedSectionRatio = FMath::Clamp(EaseSectionRatio, 0.01f, 0.49f);

		const float EaseInEnd = ClampedSectionRatio;
		const float EaseOutStart = 1.0f - ClampedSectionRatio;

		if (ClampedAlpha < EaseInEnd)
		{
			const float LocalAlpha = ClampedAlpha / EaseInEnd;
			const float SmoothAlpha = (2.0f * LocalAlpha * LocalAlpha) - (LocalAlpha * LocalAlpha * LocalAlpha);
			return EaseInEnd * SmoothAlpha;
		}

		if (ClampedAlpha > EaseOutStart)
		{
			const float LocalAlpha = (ClampedAlpha - EaseOutStart) / ClampedSectionRatio;
			const float SmoothAlpha = LocalAlpha + (LocalAlpha * LocalAlpha) - (LocalAlpha * LocalAlpha * LocalAlpha);
			return EaseOutStart + ClampedSectionRatio * SmoothAlpha;
		}

		return ClampedAlpha;
	}
}

void UNUI_GameOverWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Button_Continue)
	{
		Button_Continue->OnClicked.AddDynamic(this, &UNUI_GameOverWidget::HandleContinueClicked);
	}

	RefreshDisplayedState();
}

void UNUI_GameOverWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bAnimationActive)
	{
		return;
	}

	AnimationElapsed += InDeltaTime;
	if (AnimationElapsed < ExpRevealDelay)
	{
		return;
	}

	const float EffectiveDuration = FMath::Max(ActiveExpAnimationDuration, KINDA_SMALL_NUMBER);
	const float Alpha = FMath::Clamp((AnimationElapsed - ExpRevealDelay) / EffectiveDuration, 0.0f, 1.0f);
	const float EasedAlpha = ApplySegmentedExpEase(Alpha, ExpAnimationEaseSectionRatio);
	const int32 CurrentGain = FMath::RoundToInt(static_cast<float>(TotalExpGain) * EasedAlpha);

	StartLoadingLoopSound();
	UpdateLoadingLoopSound(EasedAlpha);

	const int32 PreviousDisplayLevel = DisplayLevel;
	bool bPlayedLevelUpThisFrame = false;

	BuildDisplayedStateFromGain(CurrentGain, DisplayLevel, DisplayExp, DisplayExpToNextLevel);
	if (DisplayLevel > PreviousDisplayLevel)
	{
		PlayGameOverSound(LevelUpSound);
		bPlayedLevelUpThisFrame = true;
	}
	if (!bPlayedLevelUpThisFrame)
	{
		PlayProgressTickSounds(EasedAlpha);
	}
	RefreshDisplayedState();

	if (Alpha >= 1.0f)
	{
		bAnimationActive = false;
		DisplayLevel = FinalLevel;
		DisplayExp = FinalExp;
		DisplayExpToNextLevel = FinalExpToNextLevel;
		if (!bPlayedLevelUpThisFrame && DisplayLevel > PreviousDisplayLevel)
		{
			PlayGameOverSound(LevelUpSound);
		}
		RefreshDisplayedState();
		StopLoadingLoopSound(LoadingLoopSoundFadeOutDuration);
		PlayCompletionSound();
	}
}

void UNUI_GameOverWidget::NativeDestruct()
{
	StopLoadingLoopSound(0.0f);
	StopResultBgm(0.0f);

	Super::NativeDestruct();
}

void UNUI_GameOverWidget::SetupGameOverResult(
	bool bInSurvived,
	int32 InStartLevel,
	int32 InStartExp,
	int32 InStartExpToNextLevel,
	int32 InFinalLevel,
	int32 InFinalExp,
	int32 InFinalExpToNextLevel)
{
	bSurvived = bInSurvived;

	StartLevel = FMath::Max(1, InStartLevel);
	StartExpToNextLevel = FMath::Max(1, InStartExpToNextLevel);
	StartExp = FMath::Clamp(InStartExp, 0, StartExpToNextLevel);

	FinalLevel = FMath::Max(1, InFinalLevel);
	FinalExpToNextLevel = FMath::Max(1, InFinalExpToNextLevel);
	FinalExp = FMath::Clamp(InFinalExp, 0, FinalExpToNextLevel);

	DisplayLevel = StartLevel;
	DisplayExp = StartExp;
	DisplayExpToNextLevel = StartExpToNextLevel;

	AnimationElapsed = 0.0f;
	TotalExpGain = CalculateTotalExpGain();
	ActiveExpAnimationDuration = CalculateExpAnimationDuration(TotalExpGain);
	StopLoadingLoopSound(0.0f);
	StopResultBgm(0.0f);
	ResetExpSoundState();
	StartResultBgm();
	// 얻은 경험치가 없으면 애니메이션을 돌리지 않고 시작값 그대로 표시한다.
	bAnimationActive = TotalExpGain > 0;

	RefreshDisplayedState();
}

void UNUI_GameOverWidget::HandleContinueClicked()
{
	OnContinueClicked.Broadcast();
}

void UNUI_GameOverWidget::RefreshDisplayedState()
{
	UpdateResultText();

	if (Text_Level)
	{
		Text_Level->SetText(FText::FromString(FString::Printf(TEXT("Lv.%d"), DisplayLevel)));
	}

	if (Text_Exp)
	{
		Text_Exp->SetText(FText::FromString(FString::Printf(TEXT("%d/%d"), DisplayExp, DisplayExpToNextLevel)));
	}

	if (ProgressBar_Exp)
	{
		const float Percent = DisplayExpToNextLevel > 0
			? static_cast<float>(DisplayExp) / static_cast<float>(DisplayExpToNextLevel)
			: 0.0f;
		ProgressBar_Exp->SetPercent(Percent);
	}
}

void UNUI_GameOverWidget::UpdateResultText() const
{
	if (!Text_Result)
	{
		return;
	}

	Text_Result->SetText(FText::FromString(bSurvived ? TEXT("SURVIVE") : TEXT("YOU DIE")));
}

float UNUI_GameOverWidget::CalculateExpAnimationDuration(int32 ExpGain) const
{
	if (!bUseDynamicExpAnimationDuration)
	{
		return ExpAnimationDuration;
	}

	const float SafeReferenceGain = FMath::Max(1.0f, ExpAnimationReferenceGain);
	const float GainRatio = FMath::Max(0.0f, static_cast<float>(ExpGain) / SafeReferenceGain);
	const float DurationOffset = FMath::Log2(GainRatio + 1.0f) * ExpAnimationDurationPerGainDoubling;
	const float DynamicDuration = ExpAnimationDuration + DurationOffset;

	return FMath::Clamp(DynamicDuration, ExpAnimationMinDuration, ExpAnimationMaxDuration);
}

void UNUI_GameOverWidget::StartLoadingLoopSound()
{
	if (bLoadingLoopSoundStarted)
	{
		return;
	}

	bLoadingLoopSoundStarted = true;

	if (!LoadingLoopSound)
	{
		return;
	}

	LoadingLoopAudioComponent = UGameplayStatics::SpawnSound2D(
		this,
		LoadingLoopSound,
		LoadingLoopSoundStartVolume,
		LoadingLoopSoundStartPitch,
		0.0f,
		nullptr,
		false,
		false);
}

void UNUI_GameOverWidget::UpdateLoadingLoopSound(float EasedAlpha)
{
	if (!LoadingLoopAudioComponent)
	{
		return;
	}

	const float ClampedAlpha = FMath::Clamp(EasedAlpha, 0.0f, 1.0f);
	LoadingLoopAudioComponent->SetVolumeMultiplier(FMath::Lerp(LoadingLoopSoundStartVolume, LoadingLoopSoundEndVolume, ClampedAlpha));
	LoadingLoopAudioComponent->SetPitchMultiplier(FMath::Lerp(LoadingLoopSoundStartPitch, LoadingLoopSoundEndPitch, ClampedAlpha));
}

void UNUI_GameOverWidget::StopLoadingLoopSound(float FadeOutDuration)
{
	bLoadingLoopSoundStarted = false;

	if (!LoadingLoopAudioComponent)
	{
		return;
	}

	if (FadeOutDuration > 0.0f)
	{
		LoadingLoopAudioComponent->FadeOut(FadeOutDuration, 0.0f);
	}
	else
	{
		LoadingLoopAudioComponent->Stop();
	}

	LoadingLoopAudioComponent = nullptr;
}

void UNUI_GameOverWidget::StartResultBgm()
{
	USoundBase* ResultBgm = bSurvived ? SuccessBgmSound : FailureBgmSound;
	if (!ResultBgm)
	{
		return;
	}

	ResultBgmAudioComponent = UGameplayStatics::SpawnSound2D(
		this,
		ResultBgm,
		ResultBgmVolume,
		ResultBgmPitch,
		0.0f,
		nullptr,
		false,
		false);
}

void UNUI_GameOverWidget::StopResultBgm(float FadeOutDuration)
{
	if (!ResultBgmAudioComponent)
	{
		return;
	}

	if (FadeOutDuration > 0.0f)
	{
		ResultBgmAudioComponent->FadeOut(FadeOutDuration, 0.0f);
	}
	else
	{
		ResultBgmAudioComponent->Stop();
	}

	ResultBgmAudioComponent = nullptr;
}

void UNUI_GameOverWidget::PlayProgressTickSounds(float EasedAlpha)
{
	if (!bPlayedProgressTick25Sound && EasedAlpha >= 0.25f)
	{
		bPlayedProgressTick25Sound = true;
		PlayGameOverSound(ProgressTick25Sound);
	}

	if (!bPlayedProgressTick50Sound && EasedAlpha >= 0.5f)
	{
		bPlayedProgressTick50Sound = true;
		PlayGameOverSound(ProgressTick50Sound);
	}

	if (!bPlayedProgressTick75Sound && EasedAlpha >= 0.75f)
	{
		bPlayedProgressTick75Sound = true;
		PlayGameOverSound(ProgressTick75Sound);
	}
}

void UNUI_GameOverWidget::PlayCompletionSound()
{
	if (bPlayedLoadingCompleteSound)
	{
		return;
	}

	bPlayedLoadingCompleteSound = true;
	PlayGameOverSound(LoadingCompleteSound);
}

void UNUI_GameOverWidget::PlayGameOverSound(USoundBase* Sound) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}

void UNUI_GameOverWidget::ResetExpSoundState()
{
	bLoadingLoopSoundStarted = false;
	bPlayedProgressTick25Sound = false;
	bPlayedProgressTick50Sound = false;
	bPlayedProgressTick75Sound = false;
	bPlayedLoadingCompleteSound = false;
}

int32 UNUI_GameOverWidget::CalculateTotalExpGain() const
{
	if (FinalLevel < StartLevel)
	{
		return 0;
	}

	if (FinalLevel == StartLevel)
	{
		return FMath::Max(0, FinalExp - StartExp);
	}

	int32 TotalGain = 0;
	int32 SimLevel = StartLevel;
	int32 SimExp = StartExp;
	int32 SimRequiredExp = StartExpToNextLevel;

	while (SimLevel < FinalLevel)
	{
		TotalGain += FMath::Max(0, SimRequiredExp - SimExp);
		SimExp = 0;
		SimLevel++;
		SimRequiredExp = CalculateNextLevelRequiredExp(SimRequiredExp);
	}

	TotalGain += FMath::Max(0, FinalExp - SimExp);
	return FMath::Max(0, TotalGain);
}

int32 UNUI_GameOverWidget::CalculateNextLevelRequiredExp(int32 CurrentRequiredExp) const
{
	return FMath::Max(1, FMath::RoundToInt(static_cast<float>(CurrentRequiredExp) * 1.2f));
}

void UNUI_GameOverWidget::BuildDisplayedStateFromGain(int32 GainedExp, int32& OutLevel, int32& OutExp, int32& OutExpToNextLevel) const
{
	OutLevel = StartLevel;
	OutExp = StartExp;
	OutExpToNextLevel = StartExpToNextLevel;

	int32 RemainingGain = FMath::Max(0, GainedExp);

	// 애니메이션 중 계산값이 최종 레벨을 넘어가지 않도록 제한한다.
	while (RemainingGain > 0 && OutLevel < FinalLevel)
	{
		const int32 NeedForLevelUp = FMath::Max(1, OutExpToNextLevel - OutExp);
		if (RemainingGain < NeedForLevelUp)
		{
			OutExp += RemainingGain;
			RemainingGain = 0;
			break;
		}

		RemainingGain -= NeedForLevelUp;
		OutLevel++;
		OutExp = 0;
		OutExpToNextLevel = CalculateNextLevelRequiredExp(OutExpToNextLevel);
	}

	if (RemainingGain > 0)
	{
		OutExp = FMath::Clamp(OutExp + RemainingGain, 0, OutExpToNextLevel);
	}
}

 
