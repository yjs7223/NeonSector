#include "MainMenu/UNUI_SettingsContentWidget.h"

#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "System/NMenuActionSubsystem.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

namespace
{
	const TCHAR* AudioSettingsSection = TEXT("/Script/NeonUI.NUI_SettingWidget");
	const TCHAR* MasterVolumeKey = TEXT("MasterVolume");
	const TCHAR* BGMVolumeKey = TEXT("BGMVolume");
	const TCHAR* SFXVolumeKey = TEXT("SFXVolume");
	const TCHAR* UIVolumeKey = TEXT("UIVolume");

	void SetButtonSelectedState(UButton* Button, bool bSelected)
	{
		if (!Button)
		{
			return;
		}

		Button->SetIsEnabled(!bSelected);
	}

	template <typename AssetType>
	AssetType* LoadAudioAsset(const TCHAR* AssetPath)
	{
		return LoadObject<AssetType>(nullptr, AssetPath);
	}
}

void UUNUI_SettingsContentWidget::NativeConstruct()
{
	Super::NativeConstruct();

	BindSettingsEvents();
	InitializeDisplayOptions();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNMenuActionSubsystem* MenuActionSubsystem = GI->GetSubsystem<UNMenuActionSubsystem>())
		{
			MenuActionSubsystem->OnMenuFocusTargetRequested.AddUObject(this, &UUNUI_SettingsContentWidget::ApplyRequestedFocus);
		}
	}
}

void UUNUI_SettingsContentWidget::NativeDestruct()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNMenuActionSubsystem* MenuActionSubsystem = GI->GetSubsystem<UNMenuActionSubsystem>())
		{
			MenuActionSubsystem->OnMenuFocusTargetRequested.RemoveAll(this);
		}
	}

	Super::NativeDestruct();
}

void UUNUI_SettingsContentWidget::OpenSettings()
{
	SyncPendingValuesFromCurrentSettings();
	SyncPendingAudioValuesFromConfig();
	RefreshSettingsControls();
	OpenGraphicSettings();
	SetVisibility(ESlateVisibility::Visible);
	SetIsEnabled(true);
	FocusPrimaryAction();
}

void UUNUI_SettingsContentWidget::OpenGraphicSettings()
{
	ShowSettingsSwitcherPage(GraphicSettingsSwitcherIndex);
}

void UUNUI_SettingsContentWidget::OpenSoundSettings()
{
	ShowSettingsSwitcherPage(SoundSettingsSwitcherIndex);
}

void UUNUI_SettingsContentWidget::OnClickedApply()
{
	ApplyPendingSettings();
	OnApplyCompleted.Broadcast();
}

void UUNUI_SettingsContentWidget::OnClickedCancel()
{
	SyncPendingValuesFromCurrentSettings();
	SyncPendingAudioValuesFromConfig();
	RefreshSettingsControls();
	OnCancelRequested.Broadcast();
}

void UUNUI_SettingsContentWidget::OnClickedMainMenu()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNMenuActionSubsystem* MenuActionSubsystem = GI->GetSubsystem<UNMenuActionSubsystem>())
		{
			MenuActionSubsystem->RequestShowTitleMainPage();
		}
	}
}

void UUNUI_SettingsContentWidget::OnClickedQuit()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UNMenuActionSubsystem* MenuActionSubsystem = GI->GetSubsystem<UNMenuActionSubsystem>())
		{
			MenuActionSubsystem->RequestQuit(this, GetOwningPlayer());
			return;
		}
	}

	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UUNUI_SettingsContentWidget::OnClickedGraphic()
{
	OpenGraphicSettings();
}

void UUNUI_SettingsContentWidget::OnClickedSound()
{
	OpenSoundSettings();
}

void UUNUI_SettingsContentWidget::ApplyRequestedFocus(EMenuFocusTarget FocusTarget)
{
	if (FocusTarget != EMenuFocusTarget::TitleSettings)
	{
		return;
	}

	FocusPrimaryAction();
}

void UUNUI_SettingsContentWidget::FocusPrimaryAction()
{
	if (Button_MainMenu)
	{
		Button_MainMenu->SetKeyboardFocus();
		return;
	}

	if (Button_Apply)
	{
		Button_Apply->SetKeyboardFocus();
		return;
	}

	SetKeyboardFocus();
}
void UUNUI_SettingsContentWidget::OnClickedWindowModeFullscreen()
{
	SetWindowMode(EWindowMode::Fullscreen);
}

void UUNUI_SettingsContentWidget::OnClickedWindowModeBorderless()
{
	SetWindowMode(EWindowMode::WindowedFullscreen);
}

void UUNUI_SettingsContentWidget::OnClickedWindowModeWindowed()
{
	SetWindowMode(EWindowMode::Windowed);
}

void UUNUI_SettingsContentWidget::OnResolutionSelectionChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (bRefreshingControls || SelectionType == ESelectInfo::Direct || !CanChangeResolution())
	{
		return;
	}

	PendingResolutionIndex = FindResolutionIndexByDisplayString(SelectedItem);
}

void UUNUI_SettingsContentWidget::OnFPSSelectionChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (bRefreshingControls || SelectionType == ESelectInfo::Direct)
	{
		return;
	}

	PendingFPSLimitIndex = FindFPSIndexByDisplayString(SelectedItem);
}

void UUNUI_SettingsContentWidget::OnResolutionScaleChanged(float Value)
{
	if (bRefreshingControls)
	{
		return;
	}

	PendingResolutionScaleValue = ConvertSliderValueToResolutionScale(Value);

	UE_LOG(LogTemp, Warning, TEXT("Resolution Scale changed: SliderValue=%f, PendingResolutionScale=%f"),
		Value,
		PendingResolutionScaleValue);

	RefreshResolutionScaleText();
}

void UUNUI_SettingsContentWidget::OnVSyncCheckStateChanged(bool bIsChecked)
{
	if (bRefreshingControls)
	{
		return;
	}

	bPendingVSyncEnabled = bIsChecked;
}

void UUNUI_SettingsContentWidget::OnMasterVolumeChanged(float Value)
{
	if (bRefreshingControls)
	{
		return;
	}

	PendingMasterVolume = NormalizeVolumeSliderValue(Slider_MasterVolume, Value);
	RefreshAudioVolumeText();
}

void UUNUI_SettingsContentWidget::OnBGMVolumeChanged(float Value)
{
	if (bRefreshingControls)
	{
		return;
	}

	PendingBGMVolume = NormalizeVolumeSliderValue(Slider_BGMVolume, Value);
	RefreshAudioVolumeText();
}

void UUNUI_SettingsContentWidget::OnSFXVolumeChanged(float Value)
{
	if (bRefreshingControls)
	{
		return;
	}

	PendingSFXVolume = NormalizeVolumeSliderValue(Slider_SFXVolume, Value);
	RefreshAudioVolumeText();
}

void UUNUI_SettingsContentWidget::OnUIVolumeChanged(float Value)
{
	if (bRefreshingControls)
	{
		return;
	}

	PendingUIVolume = NormalizeVolumeSliderValue(Slider_UIVolume, Value);
	RefreshAudioVolumeText();
}

#define DEFINE_QUALITY_HANDLER(FuncName, RowName, QualityValue) \
void UUNUI_SettingsContentWidget::FuncName() \
{ \
	SetQualityRowValue(ENSettingsContentQualityRow::RowName, QualityValue); \
}

DEFINE_QUALITY_HANDLER(OnClickedOverallQualityLow, Overall, 0)
DEFINE_QUALITY_HANDLER(OnClickedOverallQualityMedium, Overall, 1)
DEFINE_QUALITY_HANDLER(OnClickedOverallQualityHigh, Overall, 2)
DEFINE_QUALITY_HANDLER(OnClickedOverallQualityEpic, Overall, 3)
DEFINE_QUALITY_HANDLER(OnClickedOverallQualityUltra, Overall, 4)
DEFINE_QUALITY_HANDLER(OnClickedViewDistanceLow, ViewDistance, 0)
DEFINE_QUALITY_HANDLER(OnClickedViewDistanceMedium, ViewDistance, 1)
DEFINE_QUALITY_HANDLER(OnClickedViewDistanceHigh, ViewDistance, 2)
DEFINE_QUALITY_HANDLER(OnClickedViewDistanceEpic, ViewDistance, 3)
DEFINE_QUALITY_HANDLER(OnClickedViewDistanceUltra, ViewDistance, 4)
DEFINE_QUALITY_HANDLER(OnClickedAntiAliasingLow, AntiAliasing, 0)
DEFINE_QUALITY_HANDLER(OnClickedAntiAliasingMedium, AntiAliasing, 1)
DEFINE_QUALITY_HANDLER(OnClickedAntiAliasingHigh, AntiAliasing, 2)
DEFINE_QUALITY_HANDLER(OnClickedAntiAliasingEpic, AntiAliasing, 3)
DEFINE_QUALITY_HANDLER(OnClickedAntiAliasingUltra, AntiAliasing, 4)
DEFINE_QUALITY_HANDLER(OnClickedPostProcessingLow, PostProcessing, 0)
DEFINE_QUALITY_HANDLER(OnClickedPostProcessingMedium, PostProcessing, 1)
DEFINE_QUALITY_HANDLER(OnClickedPostProcessingHigh, PostProcessing, 2)
DEFINE_QUALITY_HANDLER(OnClickedPostProcessingEpic, PostProcessing, 3)
DEFINE_QUALITY_HANDLER(OnClickedPostProcessingUltra, PostProcessing, 4)
DEFINE_QUALITY_HANDLER(OnClickedShadowsLow, Shadows, 0)
DEFINE_QUALITY_HANDLER(OnClickedShadowsMedium, Shadows, 1)
DEFINE_QUALITY_HANDLER(OnClickedShadowsHigh, Shadows, 2)
DEFINE_QUALITY_HANDLER(OnClickedShadowsEpic, Shadows, 3)
DEFINE_QUALITY_HANDLER(OnClickedShadowsUltra, Shadows, 4)
DEFINE_QUALITY_HANDLER(OnClickedGlobalIlluminationLow, GlobalIllumination, 0)
DEFINE_QUALITY_HANDLER(OnClickedGlobalIlluminationMedium, GlobalIllumination, 1)
DEFINE_QUALITY_HANDLER(OnClickedGlobalIlluminationHigh, GlobalIllumination, 2)
DEFINE_QUALITY_HANDLER(OnClickedGlobalIlluminationEpic, GlobalIllumination, 3)
DEFINE_QUALITY_HANDLER(OnClickedGlobalIlluminationUltra, GlobalIllumination, 4)
DEFINE_QUALITY_HANDLER(OnClickedReflectionsLow, Reflections, 0)
DEFINE_QUALITY_HANDLER(OnClickedReflectionsMedium, Reflections, 1)
DEFINE_QUALITY_HANDLER(OnClickedReflectionsHigh, Reflections, 2)
DEFINE_QUALITY_HANDLER(OnClickedReflectionsEpic, Reflections, 3)
DEFINE_QUALITY_HANDLER(OnClickedReflectionsUltra, Reflections, 4)
DEFINE_QUALITY_HANDLER(OnClickedTexturesLow, Textures, 0)
DEFINE_QUALITY_HANDLER(OnClickedTexturesMedium, Textures, 1)
DEFINE_QUALITY_HANDLER(OnClickedTexturesHigh, Textures, 2)
DEFINE_QUALITY_HANDLER(OnClickedTexturesEpic, Textures, 3)
DEFINE_QUALITY_HANDLER(OnClickedTexturesUltra, Textures, 4)
DEFINE_QUALITY_HANDLER(OnClickedVisualEffectsLow, VisualEffects, 0)
DEFINE_QUALITY_HANDLER(OnClickedVisualEffectsMedium, VisualEffects, 1)
DEFINE_QUALITY_HANDLER(OnClickedVisualEffectsHigh, VisualEffects, 2)
DEFINE_QUALITY_HANDLER(OnClickedVisualEffectsEpic, VisualEffects, 3)
DEFINE_QUALITY_HANDLER(OnClickedVisualEffectsUltra, VisualEffects, 4)
DEFINE_QUALITY_HANDLER(OnClickedFoliageLow, Foliage, 0)
DEFINE_QUALITY_HANDLER(OnClickedFoliageMedium, Foliage, 1)
DEFINE_QUALITY_HANDLER(OnClickedFoliageHigh, Foliage, 2)
DEFINE_QUALITY_HANDLER(OnClickedFoliageEpic, Foliage, 3)
DEFINE_QUALITY_HANDLER(OnClickedFoliageUltra, Foliage, 4)
DEFINE_QUALITY_HANDLER(OnClickedShadingLow, Shading, 0)
DEFINE_QUALITY_HANDLER(OnClickedShadingMedium, Shading, 1)
DEFINE_QUALITY_HANDLER(OnClickedShadingHigh, Shading, 2)
DEFINE_QUALITY_HANDLER(OnClickedShadingEpic, Shading, 3)
DEFINE_QUALITY_HANDLER(OnClickedShadingUltra, Shading, 4)

#undef DEFINE_QUALITY_HANDLER

void UUNUI_SettingsContentWidget::BindSettingsEvents()
{
#define BIND_BUTTON_CLICK(ButtonPtr, Handler) if (ButtonPtr) { ButtonPtr->OnClicked.AddDynamic(this, &UUNUI_SettingsContentWidget::Handler); }
	BIND_BUTTON_CLICK(Button_Apply, OnClickedApply);
	BIND_BUTTON_CLICK(Button_Cancel, OnClickedCancel);
	BIND_BUTTON_CLICK(Button_MainMenu, OnClickedMainMenu);
	BIND_BUTTON_CLICK(Button_Quit, OnClickedQuit);
	BIND_BUTTON_CLICK(Button_Graphic, OnClickedGraphic);
	BIND_BUTTON_CLICK(Button_Sound, OnClickedSound);

	BIND_BUTTON_CLICK(Button_WindowMode_Fullscreen, OnClickedWindowModeFullscreen);
	BIND_BUTTON_CLICK(Button_WindowMode_Borderless, OnClickedWindowModeBorderless);
	BIND_BUTTON_CLICK(Button_WindowMode_Windowed, OnClickedWindowModeWindowed);

	BIND_BUTTON_CLICK(Button_OverallQuality_Low, OnClickedOverallQualityLow);
	BIND_BUTTON_CLICK(Button_OverallQuality_Medium, OnClickedOverallQualityMedium);
	BIND_BUTTON_CLICK(Button_OverallQuality_High, OnClickedOverallQualityHigh);
	BIND_BUTTON_CLICK(Button_OverallQuality_Epic, OnClickedOverallQualityEpic);
	BIND_BUTTON_CLICK(Button_OverallQuality_Ultra, OnClickedOverallQualityUltra);
	BIND_BUTTON_CLICK(Button_ViewDistance_Low, OnClickedViewDistanceLow);
	BIND_BUTTON_CLICK(Button_ViewDistance_Medium, OnClickedViewDistanceMedium);
	BIND_BUTTON_CLICK(Button_ViewDistance_High, OnClickedViewDistanceHigh);
	BIND_BUTTON_CLICK(Button_ViewDistance_Epic, OnClickedViewDistanceEpic);
	BIND_BUTTON_CLICK(Button_ViewDistance_Ultra, OnClickedViewDistanceUltra);
	BIND_BUTTON_CLICK(Button_AntiAliasing_Low, OnClickedAntiAliasingLow);
	BIND_BUTTON_CLICK(Button_AntiAliasing_Medium, OnClickedAntiAliasingMedium);
	BIND_BUTTON_CLICK(Button_AntiAliasing_High, OnClickedAntiAliasingHigh);
	BIND_BUTTON_CLICK(Button_AntiAliasing_Epic, OnClickedAntiAliasingEpic);
	BIND_BUTTON_CLICK(Button_AntiAliasing_Ultra, OnClickedAntiAliasingUltra);
	BIND_BUTTON_CLICK(Button_PostProcessing_Low, OnClickedPostProcessingLow);
	BIND_BUTTON_CLICK(Button_PostProcessing_Medium, OnClickedPostProcessingMedium);
	BIND_BUTTON_CLICK(Button_PostProcessing_High, OnClickedPostProcessingHigh);
	BIND_BUTTON_CLICK(Button_PostProcessing_Epic, OnClickedPostProcessingEpic);
	BIND_BUTTON_CLICK(Button_PostProcessing_Ultra, OnClickedPostProcessingUltra);
	BIND_BUTTON_CLICK(Button_Shadows_Low, OnClickedShadowsLow);
	BIND_BUTTON_CLICK(Button_Shadows_Medium, OnClickedShadowsMedium);
	BIND_BUTTON_CLICK(Button_Shadows_High, OnClickedShadowsHigh);
	BIND_BUTTON_CLICK(Button_Shadows_Epic, OnClickedShadowsEpic);
	BIND_BUTTON_CLICK(Button_Shadows_Ultra, OnClickedShadowsUltra);
	BIND_BUTTON_CLICK(Button_GlobalIllumination_Low, OnClickedGlobalIlluminationLow);
	BIND_BUTTON_CLICK(Button_GlobalIllumination_Medium, OnClickedGlobalIlluminationMedium);
	BIND_BUTTON_CLICK(Button_GlobalIllumination_High, OnClickedGlobalIlluminationHigh);
	BIND_BUTTON_CLICK(Button_GlobalIllumination_Epic, OnClickedGlobalIlluminationEpic);
	BIND_BUTTON_CLICK(Button_GlobalIllumination_Ultra, OnClickedGlobalIlluminationUltra);
	BIND_BUTTON_CLICK(Button_Reflections_Low, OnClickedReflectionsLow);
	BIND_BUTTON_CLICK(Button_Reflections_Medium, OnClickedReflectionsMedium);
	BIND_BUTTON_CLICK(Button_Reflections_High, OnClickedReflectionsHigh);
	BIND_BUTTON_CLICK(Button_Reflections_Epic, OnClickedReflectionsEpic);
	BIND_BUTTON_CLICK(Button_Reflections_Ultra, OnClickedReflectionsUltra);
	BIND_BUTTON_CLICK(Button_Textures_Low, OnClickedTexturesLow);
	BIND_BUTTON_CLICK(Button_Textures_Medium, OnClickedTexturesMedium);
	BIND_BUTTON_CLICK(Button_Textures_High, OnClickedTexturesHigh);
	BIND_BUTTON_CLICK(Button_Textures_Epic, OnClickedTexturesEpic);
	BIND_BUTTON_CLICK(Button_Textures_Ultra, OnClickedTexturesUltra);
	BIND_BUTTON_CLICK(Button_VisualEffects_Low, OnClickedVisualEffectsLow);
	BIND_BUTTON_CLICK(Button_VisualEffects_Medium, OnClickedVisualEffectsMedium);
	BIND_BUTTON_CLICK(Button_VisualEffects_High, OnClickedVisualEffectsHigh);
	BIND_BUTTON_CLICK(Button_VisualEffects_Epic, OnClickedVisualEffectsEpic);
	BIND_BUTTON_CLICK(Button_VisualEffects_Ultra, OnClickedVisualEffectsUltra);
	BIND_BUTTON_CLICK(Button_Foliage_Low, OnClickedFoliageLow);
	BIND_BUTTON_CLICK(Button_Foliage_Medium, OnClickedFoliageMedium);
	BIND_BUTTON_CLICK(Button_Foliage_High, OnClickedFoliageHigh);
	BIND_BUTTON_CLICK(Button_Foliage_Epic, OnClickedFoliageEpic);
	BIND_BUTTON_CLICK(Button_Foliage_Ultra, OnClickedFoliageUltra);
	BIND_BUTTON_CLICK(Button_Shading_Low, OnClickedShadingLow);
	BIND_BUTTON_CLICK(Button_Shading_Medium, OnClickedShadingMedium);
	BIND_BUTTON_CLICK(Button_Shading_High, OnClickedShadingHigh);
	BIND_BUTTON_CLICK(Button_Shading_Epic, OnClickedShadingEpic);
	BIND_BUTTON_CLICK(Button_Shading_Ultra, OnClickedShadingUltra);
#undef BIND_BUTTON_CLICK

	if (Combo_Resolution)
	{
		Combo_Resolution->OnSelectionChanged.AddDynamic(this, &UUNUI_SettingsContentWidget::OnResolutionSelectionChanged);
	}

	if (Combo_FPS)
	{
		Combo_FPS->OnSelectionChanged.AddDynamic(this, &UUNUI_SettingsContentWidget::OnFPSSelectionChanged);
	}

	if (Slider_ResolutionScale)
	{
		Slider_ResolutionScale->OnValueChanged.AddDynamic(this, &UUNUI_SettingsContentWidget::OnResolutionScaleChanged);
	}

	if (Check_VSync)
	{
		Check_VSync->OnCheckStateChanged.AddDynamic(this, &UUNUI_SettingsContentWidget::OnVSyncCheckStateChanged);
	}

	if (Slider_MasterVolume)
	{
		Slider_MasterVolume->OnValueChanged.AddDynamic(this, &UUNUI_SettingsContentWidget::OnMasterVolumeChanged);
	}

	if (Slider_BGMVolume)
	{
		Slider_BGMVolume->OnValueChanged.AddDynamic(this, &UUNUI_SettingsContentWidget::OnBGMVolumeChanged);
	}

	if (Slider_SFXVolume)
	{
		Slider_SFXVolume->OnValueChanged.AddDynamic(this, &UUNUI_SettingsContentWidget::OnSFXVolumeChanged);
	}

	if (Slider_UIVolume)
	{
		Slider_UIVolume->OnValueChanged.AddDynamic(this, &UUNUI_SettingsContentWidget::OnUIVolumeChanged);
	}
}

void UUNUI_SettingsContentWidget::InitializeDisplayOptions()
{
	BuildResolutionOptions();
	BuildFPSLimitOptions();
	PopulateFPSCombo();
	SyncPendingValuesFromCurrentSettings();
	SyncPendingAudioValuesFromConfig();
	RefreshSettingsControls();
	ApplyPendingAudioSettings();
}

void UUNUI_SettingsContentWidget::BuildResolutionOptions()
{
	ResolutionOptions.Reset();

	const TArray<FIntPoint> CandidateResolutions =
	{
		FIntPoint(1280, 720),
		FIntPoint(1366, 768),
		FIntPoint(1600, 900),
		FIntPoint(1920, 1080),
		FIntPoint(2560, 1440),
		FIntPoint(3840, 2160)
	};

	for (const FIntPoint& Candidate : CandidateResolutions)
	{
		ResolutionOptions.AddUnique(Candidate);
	}

	if (UGameUserSettings* UserSettings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		ResolutionOptions.AddUnique(UserSettings->GetScreenResolution());
	}

	ResolutionOptions.Sort([](const FIntPoint& A, const FIntPoint& B)
	{
		return (A.X == B.X) ? A.Y < B.Y : A.X < B.X;
	});
}

void UUNUI_SettingsContentWidget::RebuildResolutionOptionsForCurrentMode()
{
	const FIntPoint PreviousResolution = ResolutionOptions.IsValidIndex(PendingResolutionIndex)
		? ResolutionOptions[PendingResolutionIndex]
		: GetSafeFallbackResolution();

	BuildResolutionOptions();

	const FIntPoint DesktopResolution = GetDesktopResolution();
	if (PendingWindowMode == EWindowMode::Windowed)
	{
		ResolutionOptions = ResolutionOptions.FilterByPredicate([DesktopResolution](const FIntPoint& Resolution)
		{
			return Resolution.X <= DesktopResolution.X && Resolution.Y <= DesktopResolution.Y;
		});

		if (ResolutionOptions.Num() == 0)
		{
			ResolutionOptions.Add(GetSafeFallbackResolution());
		}
	}
	else if (PendingWindowMode == EWindowMode::WindowedFullscreen)
	{
		ResolutionOptions.Reset();
		ResolutionOptions.Add(DesktopResolution);
	}

	PendingResolutionIndex = ResolutionOptions.IndexOfByKey(PreviousResolution);
	if (!ResolutionOptions.IsValidIndex(PendingResolutionIndex))
	{
		const FIntPoint FallbackResolution = PendingWindowMode == EWindowMode::WindowedFullscreen
			? DesktopResolution
			: GetSafeFallbackResolution();
		PendingResolutionIndex = ResolutionOptions.IndexOfByKey(FallbackResolution);
		if (!ResolutionOptions.IsValidIndex(PendingResolutionIndex))
		{
			PendingResolutionIndex = ResolutionOptions.Num() > 0 ? ResolutionOptions.Num() - 1 : INDEX_NONE;
		}
	}
}

void UUNUI_SettingsContentWidget::BuildFPSLimitOptions()
{
	FPSLimitOptions = { 0.f, 30.f, 60.f, 120.f, 144.f, 165.f, 240.f };
}

void UUNUI_SettingsContentWidget::SyncPendingValuesFromCurrentSettings()
{
	UGameUserSettings* UserSettings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!UserSettings)
	{
		PendingWindowMode = EWindowMode::WindowedFullscreen;
		PendingResolutionIndex = ResolutionOptions.Num() == 0 ? INDEX_NONE : 0;
		PendingFPSLimitIndex = FPSLimitOptions.Num() == 0 ? INDEX_NONE : 0;
		bPendingVSyncEnabled = false;
		PendingResolutionScaleValue = 100.0f;
		PendingOverallQualityLevel = 3;
		SetIndividualQualityValues(3);
		return;
	}

	PendingWindowMode = UserSettings->GetFullscreenMode();
	RebuildResolutionOptionsForCurrentMode();

	const FIntPoint CurrentResolution = UserSettings->GetScreenResolution();
	PendingResolutionIndex = ResolutionOptions.IndexOfByKey(CurrentResolution);
	if (!ResolutionOptions.IsValidIndex(PendingResolutionIndex))
	{
		ResolutionOptions.AddUnique(CurrentResolution);
		PendingResolutionIndex = ResolutionOptions.IndexOfByKey(CurrentResolution);
	}

	const float CurrentFPSLimit = UserSettings->GetFrameRateLimit();
	PendingFPSLimitIndex = FPSLimitOptions.IndexOfByPredicate([CurrentFPSLimit](float Value)
	{
		return FMath::IsNearlyEqual(Value, CurrentFPSLimit);
	});
	if (!FPSLimitOptions.IsValidIndex(PendingFPSLimitIndex))
	{
		PendingFPSLimitIndex = CurrentFPSLimit <= 0.0f ? 0 : FPSLimitOptions.IndexOfByPredicate([CurrentFPSLimit](float Value)
		{
			return Value >= CurrentFPSLimit;
		});
		if (!FPSLimitOptions.IsValidIndex(PendingFPSLimitIndex))
		{
			PendingFPSLimitIndex = FPSLimitOptions.Num() - 1;
		}
	}

	bPendingVSyncEnabled = UserSettings->IsVSyncEnabled();

	float CurrentScaleNormalized = 1.0f;
	float CurrentScaleValue = 100.0f;
	float ScaleMinValue = 50.0f;
	float ScaleMaxValue = 100.0f;
	UserSettings->GetResolutionScaleInformationEx(CurrentScaleNormalized, CurrentScaleValue, ScaleMinValue, ScaleMaxValue);
	ResolutionScaleMin = ScaleMinValue;
	ResolutionScaleMax = ScaleMaxValue;
	PendingResolutionScaleValue = CurrentScaleValue;

	PendingOverallQualityLevel = UserSettings->GetOverallScalabilityLevel();
	PendingViewDistanceQuality = UserSettings->GetViewDistanceQuality();
	PendingAntiAliasingQuality = UserSettings->GetAntiAliasingQuality();
	PendingPostProcessingQuality = UserSettings->GetPostProcessingQuality();
	PendingShadowsQuality = UserSettings->GetShadowQuality();
	PendingGlobalIlluminationQuality = UserSettings->GetGlobalIlluminationQuality();
	PendingReflectionsQuality = UserSettings->GetReflectionQuality();
	PendingTexturesQuality = UserSettings->GetTextureQuality();
	PendingVisualEffectsQuality = UserSettings->GetVisualEffectQuality();
	PendingFoliageQuality = UserSettings->GetFoliageQuality();
	PendingShadingQuality = UserSettings->GetShadingQuality();

	RecalculateOverallQuality();
}

void UUNUI_SettingsContentWidget::SyncPendingAudioValuesFromConfig()
{
	PendingMasterVolume = 1.0f;
	PendingBGMVolume = 1.0f;
	PendingSFXVolume = 1.0f;
	PendingUIVolume = 1.0f;

	if (GConfig)
	{
		GConfig->GetFloat(AudioSettingsSection, MasterVolumeKey, PendingMasterVolume, GGameUserSettingsIni);
		GConfig->GetFloat(AudioSettingsSection, BGMVolumeKey, PendingBGMVolume, GGameUserSettingsIni);
		GConfig->GetFloat(AudioSettingsSection, SFXVolumeKey, PendingSFXVolume, GGameUserSettingsIni);
		GConfig->GetFloat(AudioSettingsSection, UIVolumeKey, PendingUIVolume, GGameUserSettingsIni);
	}

	PendingMasterVolume = FMath::Clamp(PendingMasterVolume, 0.0f, 1.0f);
	PendingBGMVolume = FMath::Clamp(PendingBGMVolume, 0.0f, 1.0f);
	PendingSFXVolume = FMath::Clamp(PendingSFXVolume, 0.0f, 1.0f);
	PendingUIVolume = FMath::Clamp(PendingUIVolume, 0.0f, 1.0f);
}

void UUNUI_SettingsContentWidget::RefreshSettingsControls()
{
	bRefreshingControls = true;

	PopulateResolutionCombo();
	PopulateFPSCombo();

	if (Combo_Resolution && ResolutionOptions.IsValidIndex(PendingResolutionIndex))
	{
		Combo_Resolution->SetSelectedOption(FString::Printf(TEXT("%d x %d"), ResolutionOptions[PendingResolutionIndex].X, ResolutionOptions[PendingResolutionIndex].Y));
		Combo_Resolution->SetIsEnabled(CanChangeResolution());
	}
	else if (Combo_Resolution)
	{
		Combo_Resolution->SetIsEnabled(CanChangeResolution());
	}

	if (Combo_FPS && FPSLimitOptions.IsValidIndex(PendingFPSLimitIndex))
	{
		const float FPSLimit = FPSLimitOptions[PendingFPSLimitIndex];
		Combo_FPS->SetSelectedOption(FPSLimit <= 0.0f ? TEXT("Unlimited") : FString::Printf(TEXT("%.0f"), FPSLimit));
	}

	if (Check_VSync)
	{
		Check_VSync->SetIsChecked(bPendingVSyncEnabled);
	}

	if (Slider_ResolutionScale)
	{
		Slider_ResolutionScale->SetValue(GetResolutionScaleSliderValue());
	}

	RefreshResolutionScaleText();
	RefreshAudioControls();
	RefreshWindowModeButtons();
	RefreshQualityButtonStates();

	bRefreshingControls = false;
}

void UUNUI_SettingsContentWidget::RefreshResolutionScaleText() const
{
	if (Text_ResolutionScaleValue)
	{
		Text_ResolutionScaleValue->SetText(GetResolutionScaleDisplayText());
	}
}

void UUNUI_SettingsContentWidget::RefreshAudioControls()
{
	SetVolumeSliderValue(Slider_MasterVolume, PendingMasterVolume);
	SetVolumeSliderValue(Slider_BGMVolume, PendingBGMVolume);
	SetVolumeSliderValue(Slider_SFXVolume, PendingSFXVolume);
	SetVolumeSliderValue(Slider_UIVolume, PendingUIVolume);

	RefreshAudioVolumeText();
}

void UUNUI_SettingsContentWidget::ConfigureVolumeSlider(USlider* Slider) const
{
	if (!Slider)
	{
		return;
	}

	Slider->SetMinValue(0.0f);
	Slider->SetMaxValue(1.0f);
}

void UUNUI_SettingsContentWidget::SetVolumeSliderValue(USlider* Slider, float Volume) const
{
	if (!Slider)
	{
		return;
	}

	ConfigureVolumeSlider(Slider);
	Slider->SetValue(FMath::Clamp(Volume, 0.0f, 1.0f));
}

float UUNUI_SettingsContentWidget::NormalizeVolumeSliderValue(const USlider* Slider, float Value) const
{
	if (!Slider)
	{
		return FMath::Clamp(Value, 0.0f, 1.0f);
	}

	const float MinValue = Slider->GetMinValue();
	const float MaxValue = Slider->GetMaxValue();
	if (FMath::IsNearlyEqual(MinValue, 0.0f) && FMath::IsNearlyEqual(MaxValue, 100.0f))
	{
		return FMath::Clamp(Value / 100.0f, 0.0f, 1.0f);
	}

	return FMath::Clamp(Value, 0.0f, 1.0f);
}

void UUNUI_SettingsContentWidget::RefreshAudioVolumeText() const
{
	if (Text_MasterVolumeValue)
	{
		Text_MasterVolumeValue->SetText(GetVolumeDisplayText(PendingMasterVolume));
	}

	if (Text_BGMVolumeValue)
	{
		Text_BGMVolumeValue->SetText(GetVolumeDisplayText(PendingBGMVolume));
	}

	if (Text_SFXVolumeValue)
	{
		Text_SFXVolumeValue->SetText(GetVolumeDisplayText(PendingSFXVolume));
	}

	if (Text_UIVolumeValue)
	{
		Text_UIVolumeValue->SetText(GetVolumeDisplayText(PendingUIVolume));
	}
}

void UUNUI_SettingsContentWidget::RefreshWindowModeButtons() const
{
	SetButtonSelectedState(Button_WindowMode_Fullscreen, PendingWindowMode == EWindowMode::Fullscreen);
	SetButtonSelectedState(Button_WindowMode_Borderless, PendingWindowMode == EWindowMode::WindowedFullscreen);
	SetButtonSelectedState(Button_WindowMode_Windowed, PendingWindowMode == EWindowMode::Windowed);
}

void UUNUI_SettingsContentWidget::RefreshQualityButtonStates() const
{
	auto ApplyRowState = [](int32 SelectedValue, UButton* Low, UButton* Medium, UButton* High, UButton* Epic, UButton* Ultra)
	{
		SetButtonSelectedState(Low, SelectedValue == 0);
		SetButtonSelectedState(Medium, SelectedValue == 1);
		SetButtonSelectedState(High, SelectedValue == 2);
		SetButtonSelectedState(Epic, SelectedValue == 3);
		SetButtonSelectedState(Ultra, SelectedValue == 4);
	};

	ApplyRowState(PendingOverallQualityLevel, Button_OverallQuality_Low, Button_OverallQuality_Medium, Button_OverallQuality_High, Button_OverallQuality_Epic, Button_OverallQuality_Ultra);
	ApplyRowState(PendingViewDistanceQuality, Button_ViewDistance_Low, Button_ViewDistance_Medium, Button_ViewDistance_High, Button_ViewDistance_Epic, Button_ViewDistance_Ultra);
	ApplyRowState(PendingAntiAliasingQuality, Button_AntiAliasing_Low, Button_AntiAliasing_Medium, Button_AntiAliasing_High, Button_AntiAliasing_Epic, Button_AntiAliasing_Ultra);
	ApplyRowState(PendingPostProcessingQuality, Button_PostProcessing_Low, Button_PostProcessing_Medium, Button_PostProcessing_High, Button_PostProcessing_Epic, Button_PostProcessing_Ultra);
	ApplyRowState(PendingShadowsQuality, Button_Shadows_Low, Button_Shadows_Medium, Button_Shadows_High, Button_Shadows_Epic, Button_Shadows_Ultra);
	ApplyRowState(PendingGlobalIlluminationQuality, Button_GlobalIllumination_Low, Button_GlobalIllumination_Medium, Button_GlobalIllumination_High, Button_GlobalIllumination_Epic, Button_GlobalIllumination_Ultra);
	ApplyRowState(PendingReflectionsQuality, Button_Reflections_Low, Button_Reflections_Medium, Button_Reflections_High, Button_Reflections_Epic, Button_Reflections_Ultra);
	ApplyRowState(PendingTexturesQuality, Button_Textures_Low, Button_Textures_Medium, Button_Textures_High, Button_Textures_Epic, Button_Textures_Ultra);
	ApplyRowState(PendingVisualEffectsQuality, Button_VisualEffects_Low, Button_VisualEffects_Medium, Button_VisualEffects_High, Button_VisualEffects_Epic, Button_VisualEffects_Ultra);
	ApplyRowState(PendingFoliageQuality, Button_Foliage_Low, Button_Foliage_Medium, Button_Foliage_High, Button_Foliage_Epic, Button_Foliage_Ultra);
	ApplyRowState(PendingShadingQuality, Button_Shading_Low, Button_Shading_Medium, Button_Shading_High, Button_Shading_Epic, Button_Shading_Ultra);
}

void UUNUI_SettingsContentWidget::ShowSettingsSwitcherPage(int32 PageIndex)
{
	if (!Setting_Switcher)
	{
		return;
	}

	Setting_Switcher->SetActiveWidgetIndex(PageIndex);
}

void UUNUI_SettingsContentWidget::ApplyPendingSettings()
{
	UGameUserSettings* UserSettings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!UserSettings)
	{
		return;
	}

	UserSettings->SetFullscreenMode(PendingWindowMode);

	if (ResolutionOptions.IsValidIndex(PendingResolutionIndex))
	{
		UserSettings->SetScreenResolution(ResolutionOptions[PendingResolutionIndex]);
	}

	if (FPSLimitOptions.IsValidIndex(PendingFPSLimitIndex))
	{
		UserSettings->SetFrameRateLimit(FPSLimitOptions[PendingFPSLimitIndex]);
	}

	UserSettings->SetVSyncEnabled(bPendingVSyncEnabled);

	if (PendingOverallQualityLevel != INDEX_NONE)
	{
		UserSettings->SetOverallScalabilityLevel(PendingOverallQualityLevel);
	}

	UserSettings->SetViewDistanceQuality(PendingViewDistanceQuality);
	UserSettings->SetAntiAliasingQuality(PendingAntiAliasingQuality);
	UserSettings->SetPostProcessingQuality(PendingPostProcessingQuality);
	UserSettings->SetShadowQuality(PendingShadowsQuality);
	UserSettings->SetGlobalIlluminationQuality(PendingGlobalIlluminationQuality);
	UserSettings->SetReflectionQuality(PendingReflectionsQuality);
	UserSettings->SetTextureQuality(PendingTexturesQuality);
	UserSettings->SetVisualEffectQuality(PendingVisualEffectsQuality);
	UserSettings->SetFoliageQuality(PendingFoliageQuality);
	UserSettings->SetShadingQuality(PendingShadingQuality);

	UE_LOG(LogTemp, Warning, TEXT("Applying Resolution Scale: PendingResolutionScale=%f"),
		PendingResolutionScaleValue);

	UserSettings->SetResolutionScaleValueEx(PendingResolutionScaleValue);

	UserSettings->ApplyResolutionSettings(false);
	UserSettings->ApplySettings(false);
	UserSettings->ConfirmVideoMode();
	UserSettings->SaveSettings();

	ApplyPendingAudioSettings();
	SavePendingAudioSettings();
	SyncPendingValuesFromCurrentSettings();
	SyncPendingAudioValuesFromConfig();
	RefreshSettingsControls();
}

void UUNUI_SettingsContentWidget::ApplyPendingAudioSettings()
{
	if (USoundMix* SoundMix = ResolveSettingsSoundMix())
	{
		UGameplayStatics::PushSoundMixModifier(this, SoundMix);
	}

	ApplySoundClassVolume(ResolveMasterSoundClass(), PendingMasterVolume);
	ApplySoundClassVolume(ResolveBGMSoundClass(), PendingBGMVolume);
	ApplySoundClassVolume(ResolveSFXSoundClass(), PendingSFXVolume);
	ApplySoundClassVolume(ResolveUISoundClass(), PendingUIVolume);
}

void UUNUI_SettingsContentWidget::SavePendingAudioSettings() const
{
	if (!GConfig)
	{
		return;
	}

	GConfig->SetFloat(AudioSettingsSection, MasterVolumeKey, PendingMasterVolume, GGameUserSettingsIni);
	GConfig->SetFloat(AudioSettingsSection, BGMVolumeKey, PendingBGMVolume, GGameUserSettingsIni);
	GConfig->SetFloat(AudioSettingsSection, SFXVolumeKey, PendingSFXVolume, GGameUserSettingsIni);
	GConfig->SetFloat(AudioSettingsSection, UIVolumeKey, PendingUIVolume, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void UUNUI_SettingsContentWidget::ApplySoundClassVolume(USoundClass* SoundClass, float Volume) const
{
	USoundMix* SoundMix = ResolveSettingsSoundMix();
	if (!SoundMix || !SoundClass)
	{
		return;
	}

	const float ClampedVolume = FMath::Clamp(Volume, 0.0f, 1.0f);
	UGameplayStatics::SetSoundMixClassOverride(this, SoundMix, SoundClass, ClampedVolume, 1.0f, 0.0f, true);
}

void UUNUI_SettingsContentWidget::RecalculateOverallQuality()
{
	const int32 FirstValue = PendingViewDistanceQuality;
	const bool bAllSame =
		PendingAntiAliasingQuality == FirstValue &&
		PendingPostProcessingQuality == FirstValue &&
		PendingShadowsQuality == FirstValue &&
		PendingGlobalIlluminationQuality == FirstValue &&
		PendingReflectionsQuality == FirstValue &&
		PendingTexturesQuality == FirstValue &&
		PendingVisualEffectsQuality == FirstValue &&
		PendingFoliageQuality == FirstValue &&
		PendingShadingQuality == FirstValue;

	PendingOverallQualityLevel = bAllSame ? FirstValue : INDEX_NONE;
}

void UUNUI_SettingsContentWidget::SetWindowMode(EWindowMode::Type InWindowMode)
{
	const EWindowMode::Type PreviousWindowMode = PendingWindowMode;
	PendingWindowMode = InWindowMode;
	RebuildResolutionOptionsForCurrentMode();

	if (InWindowMode == EWindowMode::Windowed)
	{
		const FIntPoint TargetResolution = GetSafeFallbackResolution();
		const int32 TargetResolutionIndex = ResolutionOptions.IndexOfByKey(TargetResolution);
		if (ResolutionOptions.IsValidIndex(TargetResolutionIndex))
		{
			PendingResolutionIndex = TargetResolutionIndex;
		}
		else if (!ResolutionOptions.IsValidIndex(PendingResolutionIndex))
		{
			PendingResolutionIndex = ResolutionOptions.Num() > 0 ? ResolutionOptions.Num() - 1 : INDEX_NONE;
		}
	}
	else if (InWindowMode == EWindowMode::WindowedFullscreen ||
		(InWindowMode == EWindowMode::Fullscreen && PreviousWindowMode == EWindowMode::Windowed))
	{
		const FIntPoint DesktopResolution = GetDesktopResolution();
		const int32 DesktopResolutionIndex = ResolutionOptions.IndexOfByKey(DesktopResolution);
		if (ResolutionOptions.IsValidIndex(DesktopResolutionIndex))
		{
			PendingResolutionIndex = DesktopResolutionIndex;
		}
	}

	RefreshSettingsControls();
}

void UUNUI_SettingsContentWidget::SetQualityRowValue(ENSettingsContentQualityRow Row, int32 QualityLevel)
{
	const int32 ClampedQuality = FMath::Clamp(QualityLevel, 0, 4);

	if (Row == ENSettingsContentQualityRow::Overall)
	{
		PendingOverallQualityLevel = ClampedQuality;
		SetIndividualQualityValues(ClampedQuality);
	}
	else
	{
		switch (Row)
		{
		case ENSettingsContentQualityRow::ViewDistance:
			PendingViewDistanceQuality = ClampedQuality;
			break;
		case ENSettingsContentQualityRow::AntiAliasing:
			PendingAntiAliasingQuality = ClampedQuality;
			break;
		case ENSettingsContentQualityRow::PostProcessing:
			PendingPostProcessingQuality = ClampedQuality;
			break;
		case ENSettingsContentQualityRow::Shadows:
			PendingShadowsQuality = ClampedQuality;
			break;
		case ENSettingsContentQualityRow::GlobalIllumination:
			PendingGlobalIlluminationQuality = ClampedQuality;
			break;
		case ENSettingsContentQualityRow::Reflections:
			PendingReflectionsQuality = ClampedQuality;
			break;
		case ENSettingsContentQualityRow::Textures:
			PendingTexturesQuality = ClampedQuality;
			break;
		case ENSettingsContentQualityRow::VisualEffects:
			PendingVisualEffectsQuality = ClampedQuality;
			break;
		case ENSettingsContentQualityRow::Foliage:
			PendingFoliageQuality = ClampedQuality;
			break;
		case ENSettingsContentQualityRow::Shading:
			PendingShadingQuality = ClampedQuality;
			break;
		default:
			break;
		}

		RecalculateOverallQuality();
	}

	RefreshQualityButtonStates();
}

int32 UUNUI_SettingsContentWidget::GetQualityRowValue(ENSettingsContentQualityRow Row) const
{
	switch (Row)
	{
	case ENSettingsContentQualityRow::Overall:
		return PendingOverallQualityLevel;
	case ENSettingsContentQualityRow::ViewDistance:
		return PendingViewDistanceQuality;
	case ENSettingsContentQualityRow::AntiAliasing:
		return PendingAntiAliasingQuality;
	case ENSettingsContentQualityRow::PostProcessing:
		return PendingPostProcessingQuality;
	case ENSettingsContentQualityRow::Shadows:
		return PendingShadowsQuality;
	case ENSettingsContentQualityRow::GlobalIllumination:
		return PendingGlobalIlluminationQuality;
	case ENSettingsContentQualityRow::Reflections:
		return PendingReflectionsQuality;
	case ENSettingsContentQualityRow::Textures:
		return PendingTexturesQuality;
	case ENSettingsContentQualityRow::VisualEffects:
		return PendingVisualEffectsQuality;
	case ENSettingsContentQualityRow::Foliage:
		return PendingFoliageQuality;
	case ENSettingsContentQualityRow::Shading:
		return PendingShadingQuality;
	default:
		return INDEX_NONE;
	}
}

void UUNUI_SettingsContentWidget::SetIndividualQualityValues(int32 QualityLevel)
{
	const int32 ClampedQuality = FMath::Clamp(QualityLevel, 0, 4);
	PendingViewDistanceQuality = ClampedQuality;
	PendingAntiAliasingQuality = ClampedQuality;
	PendingPostProcessingQuality = ClampedQuality;
	PendingShadowsQuality = ClampedQuality;
	PendingGlobalIlluminationQuality = ClampedQuality;
	PendingReflectionsQuality = ClampedQuality;
	PendingTexturesQuality = ClampedQuality;
	PendingVisualEffectsQuality = ClampedQuality;
	PendingFoliageQuality = ClampedQuality;
	PendingShadingQuality = ClampedQuality;
}

void UUNUI_SettingsContentWidget::PopulateResolutionCombo()
{
	if (!Combo_Resolution)
	{
		return;
	}

	Combo_Resolution->ClearOptions();

	for (const FIntPoint& Resolution : ResolutionOptions)
	{
		Combo_Resolution->AddOption(FString::Printf(TEXT("%d x %d"), Resolution.X, Resolution.Y));
	}
}

bool UUNUI_SettingsContentWidget::CanChangeResolution() const
{
	return PendingWindowMode == EWindowMode::Windowed;
}

void UUNUI_SettingsContentWidget::PopulateFPSCombo()
{
	if (!Combo_FPS)
	{
		return;
	}

	Combo_FPS->ClearOptions();

	for (const float FPSLimit : FPSLimitOptions)
	{
		Combo_FPS->AddOption(FPSLimit <= 0.0f ? TEXT("Unlimited") : FString::Printf(TEXT("%.0f"), FPSLimit));
	}
}

int32 UUNUI_SettingsContentWidget::FindResolutionIndexByDisplayString(const FString& DisplayString) const
{
	for (int32 Index = 0; Index < ResolutionOptions.Num(); ++Index)
	{
		const FIntPoint& Resolution = ResolutionOptions[Index];
		if (DisplayString.Equals(FString::Printf(TEXT("%d x %d"), Resolution.X, Resolution.Y)))
		{
			return Index;
		}
	}

	return INDEX_NONE;
}

int32 UUNUI_SettingsContentWidget::FindFPSIndexByDisplayString(const FString& DisplayString) const
{
	for (int32 Index = 0; Index < FPSLimitOptions.Num(); ++Index)
	{
		const float FPSLimit = FPSLimitOptions[Index];
		const FString Candidate = FPSLimit <= 0.0f ? TEXT("Unlimited") : FString::Printf(TEXT("%.0f"), FPSLimit);
		if (DisplayString.Equals(Candidate))
		{
			return Index;
		}
	}

	return INDEX_NONE;
}

FIntPoint UUNUI_SettingsContentWidget::GetDesktopResolution() const
{
	if (UGameUserSettings* UserSettings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		const FIntPoint DesktopResolution = UserSettings->GetDesktopResolution();
		if (DesktopResolution.X > 0 && DesktopResolution.Y > 0)
		{
			return DesktopResolution;
		}

		const FIntPoint CurrentResolution = UserSettings->GetScreenResolution();
		if (CurrentResolution.X > 0 && CurrentResolution.Y > 0)
		{
			return CurrentResolution;
		}
	}

	return FIntPoint(1920, 1080);
}

FIntPoint UUNUI_SettingsContentWidget::GetSafeFallbackResolution() const
{
	const FIntPoint DesktopResolution = GetDesktopResolution();
	if (PendingWindowMode == EWindowMode::WindowedFullscreen)
	{
		return DesktopResolution;
	}

	FIntPoint BestResolution(1280, 720);
	bool bFoundStrictlySmallerResolution = false;
	for (const FIntPoint& Resolution : ResolutionOptions)
	{
		const bool bFitsDesktop = Resolution.X <= DesktopResolution.X && Resolution.Y <= DesktopResolution.Y;
		const bool bStrictlySmallerThanDesktop = Resolution.X < DesktopResolution.X || Resolution.Y < DesktopResolution.Y;
		if (bFitsDesktop && bStrictlySmallerThanDesktop)
		{
			BestResolution = Resolution;
			bFoundStrictlySmallerResolution = true;
		}
	}

	if (!bFoundStrictlySmallerResolution)
	{
		for (const FIntPoint& Resolution : ResolutionOptions)
		{
			if (Resolution.X <= DesktopResolution.X && Resolution.Y <= DesktopResolution.Y)
			{
				BestResolution = Resolution;
			}
		}
	}

	return BestResolution;
}

float UUNUI_SettingsContentWidget::GetResolutionScaleSliderValue() const
{
	if (Slider_ResolutionScale)
	{
		const float SliderMin = Slider_ResolutionScale->GetMinValue();
		const float SliderMax = Slider_ResolutionScale->GetMaxValue();
		if (!FMath::IsNearlyEqual(SliderMin, 0.0f) || !FMath::IsNearlyEqual(SliderMax, 1.0f))
		{
			return FMath::Clamp(PendingResolutionScaleValue, SliderMin, SliderMax);
		}
	}

	return ConvertResolutionScaleToSliderValue(PendingResolutionScaleValue);
}

float UUNUI_SettingsContentWidget::ConvertSliderValueToResolutionScale(float SliderValue) const
{
	if (SliderValue > 1.0f)
	{
		return FMath::Clamp(SliderValue, ResolutionScaleMin, ResolutionScaleMax);
	}

	return FMath::Lerp(ResolutionScaleMin, ResolutionScaleMax, FMath::Clamp(SliderValue, 0.0f, 1.0f));
}

float UUNUI_SettingsContentWidget::ConvertResolutionScaleToSliderValue(float ResolutionScaleValue) const
{
	if (FMath::IsNearlyEqual(ResolutionScaleMax, ResolutionScaleMin))
	{
		return 1.0f;
	}

	return FMath::Clamp((ResolutionScaleValue - ResolutionScaleMin) / (ResolutionScaleMax - ResolutionScaleMin), 0.0f, 1.0f);
}

FText UUNUI_SettingsContentWidget::GetResolutionScaleDisplayText() const
{
	return FText::FromString(FString::Printf(TEXT("%.0f"), PendingResolutionScaleValue));
}

FText UUNUI_SettingsContentWidget::GetVolumeDisplayText(float Volume) const
{
	return FText::FromString(FString::Printf(TEXT("%.0f"), FMath::Clamp(Volume, 0.0f, 1.0f) * 100.0f));
}

USoundMix* UUNUI_SettingsContentWidget::ResolveSettingsSoundMix() const
{
	return SettingsSoundMix ? SettingsSoundMix.Get() : LoadAudioAsset<USoundMix>(TEXT("/Game/Sound/Sound_Class_Mix/SM_Settings.SM_Settings"));
}

USoundClass* UUNUI_SettingsContentWidget::ResolveMasterSoundClass() const
{
	return MasterSoundClass ? MasterSoundClass.Get() : LoadAudioAsset<USoundClass>(TEXT("/Game/Sound/Sound_Class_Mix/SC_Master.SC_Master"));
}

USoundClass* UUNUI_SettingsContentWidget::ResolveBGMSoundClass() const
{
	return BGMSoundClass ? BGMSoundClass.Get() : LoadAudioAsset<USoundClass>(TEXT("/Game/Sound/Sound_Class_Mix/SC_BGM.SC_BGM"));
}

USoundClass* UUNUI_SettingsContentWidget::ResolveSFXSoundClass() const
{
	return SFXSoundClass ? SFXSoundClass.Get() : LoadAudioAsset<USoundClass>(TEXT("/Game/Sound/Sound_Class_Mix/SC_SFX.SC_SFX"));
}

USoundClass* UUNUI_SettingsContentWidget::ResolveUISoundClass() const
{
	return UISoundClass ? UISoundClass.Get() : LoadAudioAsset<USoundClass>(TEXT("/Game/Sound/Sound_Class_Mix/SC_UI.SC_UI"));
}
