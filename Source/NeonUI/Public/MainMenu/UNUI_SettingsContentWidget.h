// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ComboBoxString.h"
#include "GenericPlatform/GenericWindow.h"
#include "UNUI_SettingsContentWidget.generated.h"

class UButton;
class UCheckBox;
class UComboBoxString;
class USlider;
class USoundClass;
class USoundMix;
class UTextBlock;
class UWidgetSwitcher;
enum class EMenuFocusTarget : uint8;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNSettingsContentSimpleEvent);

enum class ENSettingsContentQualityRow : uint8
{
	Overall,
	ViewDistance,
	AntiAliasing,
	PostProcessing,
	Shadows,
	GlobalIllumination,
	Reflections,
	Textures,
	VisualEffects,
	Foliage,
	Shading
};

UCLASS()
class NEONUI_API UUNUI_SettingsContentWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Settings")
	FNSettingsContentSimpleEvent OnApplyCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Settings")
	FNSettingsContentSimpleEvent OnCancelRequested;

	void OpenSettings();
	void OpenGraphicSettings();
	void OpenSoundSettings();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UWidgetSwitcher> Setting_Switcher;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Apply;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Cancel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_MainMenu;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Quit;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Graphic;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Sound;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_WindowMode_Fullscreen;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_WindowMode_Borderless;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_WindowMode_Windowed;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UComboBoxString> Combo_Resolution;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UComboBoxString> Combo_FPS;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCheckBox> Check_VSync;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<USlider> Slider_ResolutionScale;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_ResolutionScaleValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<USlider> Slider_MasterVolume;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<USlider> Slider_BGMVolume;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<USlider> Slider_SFXVolume;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<USlider> Slider_UIVolume;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_MasterVolumeValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_BGMVolumeValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_SFXVolumeValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_UIVolumeValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_OverallQuality_Low;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_OverallQuality_Medium;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_OverallQuality_High;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_OverallQuality_Epic;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_OverallQuality_Ultra;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_ViewDistance_Low;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_ViewDistance_Medium;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_ViewDistance_High;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_ViewDistance_Epic;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_ViewDistance_Ultra;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_AntiAliasing_Low;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_AntiAliasing_Medium;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_AntiAliasing_High;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_AntiAliasing_Epic;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_AntiAliasing_Ultra;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_PostProcessing_Low;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_PostProcessing_Medium;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_PostProcessing_High;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_PostProcessing_Epic;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_PostProcessing_Ultra;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Shadows_Low;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Shadows_Medium;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Shadows_High;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Shadows_Epic;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Shadows_Ultra;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_GlobalIllumination_Low;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_GlobalIllumination_Medium;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_GlobalIllumination_High;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_GlobalIllumination_Epic;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_GlobalIllumination_Ultra;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Reflections_Low;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Reflections_Medium;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Reflections_High;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Reflections_Epic;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Reflections_Ultra;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Textures_Low;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Textures_Medium;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Textures_High;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Textures_Epic;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Textures_Ultra;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_VisualEffects_Low;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_VisualEffects_Medium;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_VisualEffects_High;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_VisualEffects_Epic;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_VisualEffects_Ultra;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Foliage_Low;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Foliage_Medium;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Foliage_High;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Foliage_Epic;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Foliage_Ultra;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Shading_Low;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Shading_Medium;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Shading_High;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Shading_Epic;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UButton> Button_Shading_Ultra;

	UFUNCTION()
	void OnClickedApply();

	UFUNCTION()
	void OnClickedCancel();

	UFUNCTION()
	void OnClickedMainMenu();

	UFUNCTION()
	void OnClickedQuit();

	UFUNCTION()
	void OnClickedGraphic();

	UFUNCTION()
	void OnClickedSound();

	UFUNCTION()
	void OnClickedWindowModeFullscreen();

	UFUNCTION()
	void OnClickedWindowModeBorderless();

	UFUNCTION()
	void OnClickedWindowModeWindowed();

	UFUNCTION()
	void OnResolutionSelectionChanged(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void OnFPSSelectionChanged(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void OnResolutionScaleChanged(float Value);

	UFUNCTION()
	void OnVSyncCheckStateChanged(bool bIsChecked);

	UFUNCTION()
	void OnMasterVolumeChanged(float Value);

	UFUNCTION()
	void OnBGMVolumeChanged(float Value);

	UFUNCTION()
	void OnSFXVolumeChanged(float Value);

	UFUNCTION()
	void OnUIVolumeChanged(float Value);

	UFUNCTION() void OnClickedOverallQualityLow();
	UFUNCTION() void OnClickedOverallQualityMedium();
	UFUNCTION() void OnClickedOverallQualityHigh();
	UFUNCTION() void OnClickedOverallQualityEpic();
	UFUNCTION() void OnClickedOverallQualityUltra();
	UFUNCTION() void OnClickedViewDistanceLow();
	UFUNCTION() void OnClickedViewDistanceMedium();
	UFUNCTION() void OnClickedViewDistanceHigh();
	UFUNCTION() void OnClickedViewDistanceEpic();
	UFUNCTION() void OnClickedViewDistanceUltra();
	UFUNCTION() void OnClickedAntiAliasingLow();
	UFUNCTION() void OnClickedAntiAliasingMedium();
	UFUNCTION() void OnClickedAntiAliasingHigh();
	UFUNCTION() void OnClickedAntiAliasingEpic();
	UFUNCTION() void OnClickedAntiAliasingUltra();
	UFUNCTION() void OnClickedPostProcessingLow();
	UFUNCTION() void OnClickedPostProcessingMedium();
	UFUNCTION() void OnClickedPostProcessingHigh();
	UFUNCTION() void OnClickedPostProcessingEpic();
	UFUNCTION() void OnClickedPostProcessingUltra();
	UFUNCTION() void OnClickedShadowsLow();
	UFUNCTION() void OnClickedShadowsMedium();
	UFUNCTION() void OnClickedShadowsHigh();
	UFUNCTION() void OnClickedShadowsEpic();
	UFUNCTION() void OnClickedShadowsUltra();
	UFUNCTION() void OnClickedGlobalIlluminationLow();
	UFUNCTION() void OnClickedGlobalIlluminationMedium();
	UFUNCTION() void OnClickedGlobalIlluminationHigh();
	UFUNCTION() void OnClickedGlobalIlluminationEpic();
	UFUNCTION() void OnClickedGlobalIlluminationUltra();
	UFUNCTION() void OnClickedReflectionsLow();
	UFUNCTION() void OnClickedReflectionsMedium();
	UFUNCTION() void OnClickedReflectionsHigh();
	UFUNCTION() void OnClickedReflectionsEpic();
	UFUNCTION() void OnClickedReflectionsUltra();
	UFUNCTION() void OnClickedTexturesLow();
	UFUNCTION() void OnClickedTexturesMedium();
	UFUNCTION() void OnClickedTexturesHigh();
	UFUNCTION() void OnClickedTexturesEpic();
	UFUNCTION() void OnClickedTexturesUltra();
	UFUNCTION() void OnClickedVisualEffectsLow();
	UFUNCTION() void OnClickedVisualEffectsMedium();
	UFUNCTION() void OnClickedVisualEffectsHigh();
	UFUNCTION() void OnClickedVisualEffectsEpic();
	UFUNCTION() void OnClickedVisualEffectsUltra();
	UFUNCTION() void OnClickedFoliageLow();
	UFUNCTION() void OnClickedFoliageMedium();
	UFUNCTION() void OnClickedFoliageHigh();
	UFUNCTION() void OnClickedFoliageEpic();
	UFUNCTION() void OnClickedFoliageUltra();
	UFUNCTION() void OnClickedShadingLow();
	UFUNCTION() void OnClickedShadingMedium();
	UFUNCTION() void OnClickedShadingHigh();
	UFUNCTION() void OnClickedShadingEpic();
	UFUNCTION() void OnClickedShadingUltra();

private:
	void ApplyRequestedFocus(EMenuFocusTarget FocusTarget);
	void FocusPrimaryAction();
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings|Audio", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundMix> SettingsSoundMix;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings|Audio", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundClass> MasterSoundClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings|Audio", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundClass> BGMSoundClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings|Audio", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundClass> SFXSoundClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings|Audio", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundClass> UISoundClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings|Navigation", meta = (AllowPrivateAccess = "true"))
	int32 GraphicSettingsSwitcherIndex = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Settings|Navigation", meta = (AllowPrivateAccess = "true"))
	int32 SoundSettingsSwitcherIndex = 1;

	TArray<FIntPoint> ResolutionOptions;
	TArray<float> FPSLimitOptions;
	float ResolutionScaleMin = 50.0f;
	float ResolutionScaleMax = 100.0f;
	bool bRefreshingControls = false;

	EWindowMode::Type PendingWindowMode = EWindowMode::WindowedFullscreen;
	int32 PendingResolutionIndex = INDEX_NONE;
	int32 PendingFPSLimitIndex = INDEX_NONE;
	bool bPendingVSyncEnabled = false;
	float PendingResolutionScaleValue = 100.0f;
	int32 PendingOverallQualityLevel = INDEX_NONE;
	int32 PendingViewDistanceQuality = 3;
	int32 PendingAntiAliasingQuality = 3;
	int32 PendingPostProcessingQuality = 3;
	int32 PendingShadowsQuality = 3;
	int32 PendingGlobalIlluminationQuality = 3;
	int32 PendingReflectionsQuality = 3;
	int32 PendingTexturesQuality = 3;
	int32 PendingVisualEffectsQuality = 3;
	int32 PendingFoliageQuality = 3;
	int32 PendingShadingQuality = 3;
	float PendingMasterVolume = 1.0f;
	float PendingBGMVolume = 1.0f;
	float PendingSFXVolume = 1.0f;
	float PendingUIVolume = 1.0f;

	void BindSettingsEvents();
	void InitializeDisplayOptions();
	void BuildResolutionOptions();
	void RebuildResolutionOptionsForCurrentMode();
	void BuildFPSLimitOptions();
	void SyncPendingValuesFromCurrentSettings();
	void SyncPendingAudioValuesFromConfig();
	void RefreshSettingsControls();
	void RefreshResolutionScaleText() const;
	void RefreshAudioControls();
	void ConfigureVolumeSlider(USlider* Slider) const;
	void SetVolumeSliderValue(USlider* Slider, float Volume) const;
	float NormalizeVolumeSliderValue(const USlider* Slider, float Value) const;
	void RefreshAudioVolumeText() const;
	void RefreshWindowModeButtons() const;
	void RefreshQualityButtonStates() const;
	void ShowSettingsSwitcherPage(int32 PageIndex);
	void ApplyPendingSettings();
	void ApplyPendingAudioSettings();
	void SavePendingAudioSettings() const;
	void ApplySoundClassVolume(USoundClass* SoundClass, float Volume) const;
	void RecalculateOverallQuality();
	void SetWindowMode(EWindowMode::Type InWindowMode);
	void SetQualityRowValue(ENSettingsContentQualityRow Row, int32 QualityLevel);
	int32 GetQualityRowValue(ENSettingsContentQualityRow Row) const;
	void SetIndividualQualityValues(int32 QualityLevel);
	void PopulateResolutionCombo();
	bool CanChangeResolution() const;
	void PopulateFPSCombo();
	int32 FindResolutionIndexByDisplayString(const FString& DisplayString) const;
	int32 FindFPSIndexByDisplayString(const FString& DisplayString) const;
	FIntPoint GetDesktopResolution() const;
	FIntPoint GetSafeFallbackResolution() const;
	float GetResolutionScaleSliderValue() const;
	float ConvertSliderValueToResolutionScale(float SliderValue) const;
	float ConvertResolutionScaleToSliderValue(float ResolutionScaleValue) const;
	FText GetResolutionScaleDisplayText() const;
	FText GetVolumeDisplayText(float Volume) const;
	USoundMix* ResolveSettingsSoundMix() const;
	USoundClass* ResolveMasterSoundClass() const;
	USoundClass* ResolveBGMSoundClass() const;
	USoundClass* ResolveSFXSoundClass() const;
	USoundClass* ResolveUISoundClass() const;
};
