#include "NUI_MenuRootWidget.h"
#include "NUI_FullMapWidget.h"
#include "NUI_StatusMenuWidget.h"
#include "NUI_QuestWidget.h"
#include "NUI_SettingWidget.h"
#include "PlayerCharacter.h"
#include "Components/WidgetSwitcher.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "PlayerController/NPlayerController.h"
#include "Animation/WidgetAnimation.h"
#include "Engine/Texture2D.h"
#include "NGameState.h"
#include "System/NCoopSubsystem.h"

namespace
{
	const FLinearColor TabDefaultColor = FLinearColor(1.0f, 1.0f, 1.0f, 124.0f / 255.0f);
	const FLinearColor TabHoveredColor = FLinearColor(40.0f / 255.0f, 120.0f / 255.0f, 1.0f, 1.0f);
	const FLinearColor TabSelectedColor = FLinearColor(0.0f, 92.0f / 255.0f, 1.0f, 1.0f);
	const FLinearColor TabPressedColor = FLinearColor(0.0f, 140.0f / 255.0f, 1.0f, 1.0f);

	void ApplyPressedContentStyle(UTextBlock* Label, UImage* AccentImage)
	{
		if (Label)
		{
			Label->SetColorAndOpacity(FSlateColor(TabPressedColor));
			Label->SetRenderScale(FVector2D(0.94f, 0.94f));
			Label->SetRenderTranslation(FVector2D(0.0f, 1.0f));
		}

		if (AccentImage)
		{
			AccentImage->SetColorAndOpacity(TabPressedColor);
			AccentImage->SetRenderScale(FVector2D(0.96f, 0.96f));
			AccentImage->SetRenderTranslation(FVector2D(0.0f, 1.0f));
		}
	}

	void ApplyReleasedContentStyle(UTextBlock* Label, UImage* AccentImage, const FLinearColor& Color, bool bSelected)
	{
		if (Label)
		{
			Label->SetColorAndOpacity(FSlateColor(Color));
			Label->SetRenderScale(bSelected ? FVector2D(1.08f, 1.08f) : FVector2D(1.0f, 1.0f));
			Label->SetRenderTranslation(FVector2D::ZeroVector);
		}

		if (AccentImage)
		{
			AccentImage->SetColorAndOpacity(Color);
			AccentImage->SetRenderScale(FVector2D(1.0f, 1.0f));
			AccentImage->SetRenderTranslation(FVector2D::ZeroVector);
		}
	}
}

void UNUI_MenuRootWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	SetVisibility(ESlateVisibility::Collapsed);
	SetRenderOpacity(0.f);
	SetIsEnabled(false);

	if (Anim_CloseMenu)
	{
		FWidgetAnimationDynamicEvent CloseAnimFinishedEvent;
		CloseAnimFinishedEvent.BindDynamic(this, &UNUI_MenuRootWidget::OnCloseAnimFinished);
		BindToAnimationFinished(Anim_CloseMenu, CloseAnimFinishedEvent);
	}

	ANPlayerController* PC = GetOwningPlayer<ANPlayerController>();
	if (PC)
	{
		PC->OnOpenMenuRootTab.AddUObject(this, &UNUI_MenuRootWidget::HandleOpenMenuTab);
		PC->OnCloseMenuRoot.AddUObject(this, &UNUI_MenuRootWidget::HandleCloseMenuRoot);
		PC->OnPossessedPawnChanged.AddDynamic(this, &UNUI_MenuRootWidget::OnPossessedPawnChanged);
	}

	if (Button_Inventory)
	{
		Button_Inventory->OnClicked.AddDynamic(this, &UNUI_MenuRootWidget::OnClickedInventory);
		Button_Inventory->OnHovered.AddDynamic(this, &UNUI_MenuRootWidget::OnHoveredInventory);
		Button_Inventory->OnUnhovered.AddDynamic(this, &UNUI_MenuRootWidget::OnUnhoveredInventory);
		Button_Inventory->OnPressed.AddDynamic(this, &UNUI_MenuRootWidget::OnPressedInventory);
		Button_Inventory->OnReleased.AddDynamic(this, &UNUI_MenuRootWidget::OnReleasedInventory);
	}
	if (Button_Map)
	{
		Button_Map->OnClicked.AddDynamic(this, &UNUI_MenuRootWidget::OnClickedMap);
		Button_Map->OnHovered.AddDynamic(this, &UNUI_MenuRootWidget::OnHoveredMap);
		Button_Map->OnUnhovered.AddDynamic(this, &UNUI_MenuRootWidget::OnUnhoveredMap);
		Button_Map->OnPressed.AddDynamic(this, &UNUI_MenuRootWidget::OnPressedMap);
		Button_Map->OnReleased.AddDynamic(this, &UNUI_MenuRootWidget::OnReleasedMap);
	}
	if (Button_Character)
	{
		Button_Character->OnClicked.AddDynamic(this, &UNUI_MenuRootWidget::OnClickedCharacter);
		Button_Character->OnHovered.AddDynamic(this, &UNUI_MenuRootWidget::OnHoveredCharacter);
		Button_Character->OnUnhovered.AddDynamic(this, &UNUI_MenuRootWidget::OnUnhoveredCharacter);
		Button_Character->OnPressed.AddDynamic(this, &UNUI_MenuRootWidget::OnPressedCharacter);
		Button_Character->OnReleased.AddDynamic(this, &UNUI_MenuRootWidget::OnReleasedCharacter);
	}
	if (Button_Quest)
	{
		Button_Quest->OnClicked.AddDynamic(this, &UNUI_MenuRootWidget::OnClickedQuest);
		Button_Quest->OnHovered.AddDynamic(this, &UNUI_MenuRootWidget::OnHoveredQuest);
		Button_Quest->OnUnhovered.AddDynamic(this, &UNUI_MenuRootWidget::OnUnhoveredQuest);
		Button_Quest->OnPressed.AddDynamic(this, &UNUI_MenuRootWidget::OnPressedQuest);
		Button_Quest->OnReleased.AddDynamic(this, &UNUI_MenuRootWidget::OnReleasedQuest);
	}
	if (Button_Settings)
	{
		Button_Settings->OnClicked.AddDynamic(this, &UNUI_MenuRootWidget::OnClickedSettings);
		Button_Settings->OnHovered.AddDynamic(this, &UNUI_MenuRootWidget::OnHoveredSettings);
		Button_Settings->OnUnhovered.AddDynamic(this, &UNUI_MenuRootWidget::OnUnhoveredSettings);
		Button_Settings->OnPressed.AddDynamic(this, &UNUI_MenuRootWidget::OnPressedSettings);
		Button_Settings->OnReleased.AddDynamic(this, &UNUI_MenuRootWidget::OnReleasedSettings);
	}
	if (Button_Left)
	{
		Button_Left->OnClicked.AddDynamic(this, &UNUI_MenuRootWidget::OnClickedLeft);
		Button_Left->OnHovered.AddDynamic(this, &UNUI_MenuRootWidget::OnHoveredLeft);
		Button_Left->OnUnhovered.AddDynamic(this, &UNUI_MenuRootWidget::OnUnhoveredLeft);
		Button_Left->OnPressed.AddDynamic(this, &UNUI_MenuRootWidget::OnPressedLeft);
		Button_Left->OnReleased.AddDynamic(this, &UNUI_MenuRootWidget::OnReleasedLeft);

		FButtonStyle Style = Button_Left->GetStyle();
		const FSlateColor TransparentTint(FLinearColor(1.0f, 1.0f, 1.0f, 0.0f));
		Style.Normal.TintColor = TransparentTint;
		Style.Hovered.TintColor = TransparentTint;
		Style.Pressed.TintColor = TransparentTint;
		Style.Disabled.TintColor = TransparentTint;
		Style.NormalPadding = FMargin(0.0f);
		Style.PressedPadding = FMargin(0.0f);
		Button_Left->SetStyle(Style);
	}
	if (Button_Right)
	{
		Button_Right->OnClicked.AddDynamic(this, &UNUI_MenuRootWidget::OnClickedRight);
		Button_Right->OnHovered.AddDynamic(this, &UNUI_MenuRootWidget::OnHoveredRight);
		Button_Right->OnUnhovered.AddDynamic(this, &UNUI_MenuRootWidget::OnUnhoveredRight);
		Button_Right->OnPressed.AddDynamic(this, &UNUI_MenuRootWidget::OnPressedRight);
		Button_Right->OnReleased.AddDynamic(this, &UNUI_MenuRootWidget::OnReleasedRight);

		FButtonStyle Style = Button_Right->GetStyle();
		const FSlateColor TransparentTint(FLinearColor(1.0f, 1.0f, 1.0f, 0.0f));
		Style.Normal.TintColor = TransparentTint;
		Style.Hovered.TintColor = TransparentTint;
		Style.Pressed.TintColor = TransparentTint;
		Style.Disabled.TintColor = TransparentTint;
		Style.NormalPadding = FMargin(0.0f);
		Style.PressedPadding = FMargin(0.0f);
		Button_Right->SetStyle(Style);
	}

	if (Text_Left)
	{
		Text_Left->SetColorAndOpacity(FSlateColor(TabDefaultColor));
	}
	if (Text_Right)
	{
		Text_Right->SetColorAndOpacity(FSlateColor(TabDefaultColor));
	}

	ApplyHeaderStyle();
	UpdateTabButtonStyles(CurrentTab);

	if (SettingWidget)
	{
		SettingWidget->SetMenuRootWidget(this);
	}

	UpdateFullMapForCurrentPhase();
	TryBindDelegates();
}

void UNUI_MenuRootWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bIsMenuOpen || CurrentTab != EMenuTab::Map || !FullMapWidget)
	{
		return;
	}

	UpdateFullMapForCurrentPhase();

	APawn* Pawn = GetOwningPlayerPawn();
	if (!Pawn)
	{
		return;
	}

	FullMapWidget->SetPlayerData(Pawn->GetActorLocation(), Pawn->GetActorRotation().Yaw);
}

void UNUI_MenuRootWidget::TryBindDelegates()
{
	APlayerCharacter* Player = Cast<APlayerCharacter>(GetOwningPlayerPawn());
	if (BoundPlayerCharacter == Player)
	{
		return;
	}

	if (BoundPlayerCharacter)
	{
		BoundPlayerCharacter->OnLevelStat.RemoveDynamic(this, &UNUI_MenuRootWidget::OnLevelChanged);
		BoundPlayerCharacter = nullptr;
	}

	if (!Player)
	{
		bDelegateBound = false;
		UpdateLevelText(0);
		return;
	}

	Player->OnLevelStat.AddDynamic(this, &UNUI_MenuRootWidget::OnLevelChanged);
	BoundPlayerCharacter = Player;
	bDelegateBound = true;
	UpdateLevelText(Player->Level);
}

void UNUI_MenuRootWidget::OnOpenMap()
{
	HandleOpenMenuTab(static_cast<int32>(EMenuTab::Map));
}

void UNUI_MenuRootWidget::OnCloseMap()
{
	HandleCloseMenuRoot();
}

void UNUI_MenuRootWidget::OnOpenCharacter()
{
	HandleOpenMenuTab(static_cast<int32>(EMenuTab::Character));
}

void UNUI_MenuRootWidget::OnCloseCharacter()
{
	HandleCloseMenuRoot();
}

void UNUI_MenuRootWidget::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	bDelegateBound = false;
	TryBindDelegates();
}

void UNUI_MenuRootWidget::OpenMenu(EMenuTab Tab)
{
	if (ANPlayerController* PC = GetOwningPlayer<ANPlayerController>())
	{
		PC->RequestMenuTabFromUI(static_cast<int32>(Tab));
		return;
	}

	OpenMenuInternal(Tab);
}

void UNUI_MenuRootWidget::OpenMenuInternal(EMenuTab Tab)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CloseTimerHandle);
		World->GetTimerManager().ClearTimer(CooldownHandle);
	}

	if (bIsMenuOpen)
	{
		bIsClosing = false;
		bCanOpen = true;

		if (Anim_CloseMenu && IsAnimationPlaying(Anim_CloseMenu))
		{
			StopAnimation(Anim_CloseMenu);
		}

		ApplyTab(Tab);
		return;
	}

	bIsClosing = false;
	bIsMenuOpen = true;
	bCanOpen = true;

	SetRenderOpacity(1.f);
	SetVisibility(ESlateVisibility::Visible);
	SetIsEnabled(true);
	LastMenuOpenedTime = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0;

	if (Anim_CloseMenu && IsAnimationPlaying(Anim_CloseMenu))
	{
		StopAnimation(Anim_CloseMenu);
	}

	if (Anim_OpenMenu)
	{
		PlayAnimation(Anim_OpenMenu);
	}

	SetKeyboardFocus();
	ApplyTab(Tab);
	if (Tab == EMenuTab::Map && FullMapWidget)
	{
		FullMapWidget->SetUserFocus(GetOwningPlayer());
	}
	else if (Tab == EMenuTab::Character && StatusMenuWidget)
	{
		StatusMenuWidget->SetUserFocus(GetOwningPlayer());
	}
}

void UNUI_MenuRootWidget::CloseMenu()
{
	if (ANPlayerController* PC = GetOwningPlayer<ANPlayerController>())
	{
		PC->HandleEscapeMenuHotkey();
		return;
	}

	CloseMenuInternal();
}

void UNUI_MenuRootWidget::CloseMenuInternal()
{
	if (!bIsMenuOpen)
	{
		return;
	}

	bIsClosing = true;

	if (Anim_OpenMenu && IsAnimationPlaying(Anim_OpenMenu))
	{
		StopAnimation(Anim_OpenMenu);
	}

	if (Anim_CloseMenu)
	{
		PlayAnimation(Anim_CloseMenu);
	}
	else if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(this, &UNUI_MenuRootWidget::OnCloseAnimFinished);
	}
	else
	{
		OnCloseAnimFinished();
	}
}

void UNUI_MenuRootWidget::HandleOpenMenuTab(int32 TabIndex)
{
	if (TabIndex < 0 || TabIndex > static_cast<int32>(EMenuTab::Settings))
	{
		return;
	}

	OpenMenuInternal(static_cast<EMenuTab>(TabIndex));
}

void UNUI_MenuRootWidget::HandleCloseMenuRoot()
{
	CloseMenuInternal();
}

ENGamePhase UNUI_MenuRootWidget::ResolveCurrentGamePhase() const
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UNCoopSubsystem* CoopSubsystem = GameInstance->GetSubsystem<UNCoopSubsystem>())
		{
			const ENGamePhase SubsystemPhase = CoopSubsystem->GetGamePhase();
			if (SubsystemPhase != ENGamePhase::None)
			{
				return SubsystemPhase;
			}
		}
	}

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

		const FString MapName = World->GetMapName();
		if (MapName.Contains(TEXT("Hideout")))
		{
			return ENGamePhase::Hideout;
		}
	}

	return ENGamePhase::None;
}

void UNUI_MenuRootWidget::UpdateFullMapForCurrentPhase()
{
	if (!FullMapWidget)
	{
		return;
	}

	const bool bIsHideout = ResolveCurrentGamePhase() == ENGamePhase::Hideout;
	if (bHasAppliedPhaseMapTexture && bUsingHideoutMapTexture == bIsHideout)
	{
		return;
	}

	if (bIsHideout)
	{
		FullMapWidget->SetHideoutMode(true);
		FullMapWidget->SetMapTexture(FullMapWidget->HideoutMapTexture);
		FullMapWidget->SetPlayerIconOpacity(0.f);
	}
	else
	{
		FullMapWidget->SetHideoutMode(false);
		FullMapWidget->SetMapTexture(FullMapWidget->DefaultMapTexture);
		FullMapWidget->SetPlayerIconOpacity(1.f);
	}

	bHasAppliedPhaseMapTexture = true;
	bUsingHideoutMapTexture = bIsHideout;
}

FReply UNUI_MenuRootWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	ANPlayerController* NPC = GetOwningPlayer<ANPlayerController>();
	const double CurrentTime = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0;
	const bool bIgnoreImmediateRepeat = bIsMenuOpen && LastMenuOpenedTime >= 0.0 && (CurrentTime - LastMenuOpenedTime) < 0.15;

	if (!bIgnoreImmediateRepeat && NPC)
	{
		if (Key == EKeys::Tab)
		{
			NPC->HandleInventoryMenuHotkey();
			return FReply::Handled();
		}
		if (Key == EKeys::M)
		{
			NPC->HandleMapMenuHotkey();
			return FReply::Handled();
		}
		if (Key == EKeys::C)
		{
			NPC->HandleCharacterMenuHotkey();
			return FReply::Handled();
		}
		if (Key == EKeys::Q)
		{
			NPC->HandleQuestMenuHotkey();
			return FReply::Handled();
		}
	}

	if (Key == EKeys::Escape)
	{
		if (NPC)
		{
			NPC->HandleEscapeMenuHotkey();
		}
		else
		{
			CloseMenuInternal();
		}
		return FReply::Handled();
	}
	if (Key == EKeys::Left)
	{
		SwitchTab(-1);
		return FReply::Handled();
	}
	if (Key == EKeys::Right)
	{
		SwitchTab(1);
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UNUI_MenuRootWidget::SwitchTab(int32 Direction)
{
	const int32 TabCount = static_cast<int32>(EMenuTab::Settings) + 1;
	const int32 Next = (static_cast<int32>(CurrentTab) + Direction + TabCount) % TabCount;
	OpenMenu(static_cast<EMenuTab>(Next));
}

void UNUI_MenuRootWidget::ApplyTab(EMenuTab Tab)
{
	CurrentTab = Tab;

	if (MenuSwitcher)
	{
		const int32 Index = static_cast<int32>(Tab);
		if (Index >= 0 && Index < MenuSwitcher->GetChildrenCount())
		{
			MenuSwitcher->SetActiveWidgetIndex(Index);
		}
	}

	UpdateHeaderContent(Tab);

	if (Tab == EMenuTab::Quest && QuestWidget)
	{
		QuestWidget->RefreshQuestList();
	}

	if (Tab == EMenuTab::Map && FullMapWidget)
	{
		FullMapWidget->SetUserFocus(GetOwningPlayer());
	}
	else if (Tab == EMenuTab::Character && StatusMenuWidget)
	{
		StatusMenuWidget->SetUserFocus(GetOwningPlayer());
	}
	else
	{
		SetKeyboardFocus();
	}

	UpdateTabButtonStyles(Tab);
}

void UNUI_MenuRootWidget::UpdateTabButtonStyles(EMenuTab ActiveTab)
{
	UpdateSingleTabVisuals(Button_Inventory, Text_Inventory, Image_Glow_Inventory, Image_Accent_Inventory, EMenuTab::Inventory, ActiveTab);
	UpdateSingleTabVisuals(Button_Map, Text_Map, Image_Glow_Map, Image_Accent_Map, EMenuTab::Map, ActiveTab);
	UpdateSingleTabVisuals(Button_Character, Text_Character, Image_Glow_Character, Image_Accent_Character, EMenuTab::Character, ActiveTab);
	UpdateSingleTabVisuals(Button_Quest, Text_Quest, Image_Glow_Quest, Image_Accent_Quest, EMenuTab::Quest, ActiveTab);
	UpdateSingleTabVisuals(Button_Settings, Text_Settings, Image_Glow_Settings, Image_Accent_Settings, EMenuTab::Settings, ActiveTab);
}

void UNUI_MenuRootWidget::UpdateSingleTabVisuals(UButton* Button, UTextBlock* Label, UImage* GlowImage, UImage* AccentImage, EMenuTab Tab, EMenuTab ActiveTab)
{
	const bool bIsSelected = ActiveTab == Tab;
	const bool bIsHovered = HoveredTab.IsSet() && HoveredTab.GetValue() == Tab && !bIsSelected;
	const FLinearColor ContentColor = bIsSelected ? TabSelectedColor : (bIsHovered ? TabHoveredColor : TabDefaultColor);

	if (Button)
	{
		FButtonStyle Style = Button->GetStyle();
		const FSlateColor TransparentTint(FLinearColor(1.0f, 1.0f, 1.0f, 0.0f));
		Style.Normal.TintColor = TransparentTint;
		Style.Hovered.TintColor = TransparentTint;
		Style.Pressed.TintColor = TransparentTint;
		Style.Disabled.TintColor = TransparentTint;
		Style.NormalPadding = FMargin(0.0f);
		Style.PressedPadding = FMargin(0.0f);
		Button->SetStyle(Style);
	}

	if (Label)
	{
		Label->SetColorAndOpacity(FSlateColor(ContentColor));
		Label->SetRenderScale(bIsSelected ? FVector2D(1.08f, 1.08f) : FVector2D(1.0f, 1.0f));
		Label->SetRenderTranslation(FVector2D::ZeroVector);
	}

	if (AccentImage)
	{
		AccentImage->SetColorAndOpacity(ContentColor);
		AccentImage->SetRenderScale(FVector2D(1.0f, 1.0f));
		AccentImage->SetRenderTranslation(FVector2D::ZeroVector);
	}

	if (GlowImage)
	{
		GlowImage->SetVisibility(bIsSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		GlowImage->SetRenderOpacity(bIsSelected ? 1.0f : 0.0f);
	}
}

void UNUI_MenuRootWidget::HandleTabHovered(EMenuTab Tab)
{
	HoveredTab = Tab;
	UpdateTabButtonStyles(CurrentTab);
}

void UNUI_MenuRootWidget::HandleTabUnhovered(EMenuTab Tab)
{
	if (HoveredTab.IsSet() && HoveredTab.GetValue() == Tab)
	{
		HoveredTab.Reset();
		UpdateTabButtonStyles(CurrentTab);
	}
}

void UNUI_MenuRootWidget::UpdateLevelText(int32 LevelValue)
{
	if (!Text_Level)
	{
		return;
	}

	const int32 ClampedLevel = FMath::Max(0, LevelValue);
	Text_Level->SetText(FText::FromString(FString::Printf(TEXT("LV. %02d"), ClampedLevel)));
}

void UNUI_MenuRootWidget::UpdateHeaderContent(EMenuTab Tab)
{
	ApplyHeaderStyle();

	const FText HeaderLabel = GetHeaderLabelForTab(Tab);
	const bool bShouldShowHeader = !HeaderLabel.IsEmpty();

	if (Text_Name)
	{
		Text_Name->SetText(HeaderLabel);
		Text_Name->SetVisibility(bShouldShowHeader ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (Image_icon)
	{
		if (UTexture2D* HeaderIcon = GetHeaderIconForTab(Tab))
		{
			Image_icon->SetBrushFromTexture(HeaderIcon, true);
			Image_icon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Image_icon->SetBrushFromTexture(nullptr);
			Image_icon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UNUI_MenuRootWidget::ApplyHeaderStyle()
{
	if (Image_icon)
	{
		FSlateBrush Brush = Image_icon->GetBrush();
		Brush.ImageSize = FVector2D(HeaderIconWidth, HeaderIconHeight);
		Image_icon->SetBrush(Brush);
		Image_icon->SetDesiredSizeOverride(FVector2D(HeaderIconWidth, HeaderIconHeight));
	}

	if (Text_Name)
	{
		FSlateFontInfo FontInfo = HeaderTextFont;
		if (HeaderTextSize > 0)
		{
			FontInfo.Size = HeaderTextSize;
		}

		if (FontInfo.Size <= 0)
		{
			FontInfo.Size = 28;
		}

		Text_Name->SetFont(FontInfo);
	}
}

void UNUI_MenuRootWidget::OnClickedInventory() { OpenMenu(EMenuTab::Inventory); }
void UNUI_MenuRootWidget::OnClickedMap() { OpenMenu(EMenuTab::Map); }
void UNUI_MenuRootWidget::OnClickedCharacter() { OpenMenu(EMenuTab::Character); }
void UNUI_MenuRootWidget::OnClickedQuest() { OpenMenu(EMenuTab::Quest); }
void UNUI_MenuRootWidget::OnClickedSettings() { OpenMenu(EMenuTab::Settings); }
void UNUI_MenuRootWidget::OnClickedLeft() { SwitchTab(-1); }
void UNUI_MenuRootWidget::OnClickedRight() { SwitchTab(1); }
void UNUI_MenuRootWidget::OnHoveredLeft() { if (Text_Left) { Text_Left->SetColorAndOpacity(FSlateColor(TabHoveredColor)); } }
void UNUI_MenuRootWidget::OnHoveredRight() { if (Text_Right) { Text_Right->SetColorAndOpacity(FSlateColor(TabHoveredColor)); } }
void UNUI_MenuRootWidget::OnUnhoveredLeft()
{
	if (Text_Left)
	{
		Text_Left->SetColorAndOpacity(FSlateColor(TabDefaultColor));
		Text_Left->SetRenderScale(FVector2D(1.0f, 1.0f));
		Text_Left->SetRenderTranslation(FVector2D::ZeroVector);
	}
}
void UNUI_MenuRootWidget::OnUnhoveredRight()
{
	if (Text_Right)
	{
		Text_Right->SetColorAndOpacity(FSlateColor(TabDefaultColor));
		Text_Right->SetRenderScale(FVector2D(1.0f, 1.0f));
		Text_Right->SetRenderTranslation(FVector2D::ZeroVector);
	}
}
void UNUI_MenuRootWidget::OnPressedLeft()
{
	if (Text_Left)
	{
		Text_Left->SetColorAndOpacity(FSlateColor(TabPressedColor));
		Text_Left->SetRenderScale(FVector2D(0.94f, 0.94f));
		Text_Left->SetRenderTranslation(FVector2D(0.0f, 1.0f));
	}
}
void UNUI_MenuRootWidget::OnPressedRight()
{
	if (Text_Right)
	{
		Text_Right->SetColorAndOpacity(FSlateColor(TabPressedColor));
		Text_Right->SetRenderScale(FVector2D(0.94f, 0.94f));
		Text_Right->SetRenderTranslation(FVector2D(0.0f, 1.0f));
	}
}
void UNUI_MenuRootWidget::OnReleasedLeft()
{
	if (Text_Left)
	{
		Text_Left->SetColorAndOpacity(FSlateColor(TabHoveredColor));
		Text_Left->SetRenderScale(FVector2D(1.0f, 1.0f));
		Text_Left->SetRenderTranslation(FVector2D::ZeroVector);
	}
}
void UNUI_MenuRootWidget::OnReleasedRight()
{
	if (Text_Right)
	{
		Text_Right->SetColorAndOpacity(FSlateColor(TabHoveredColor));
		Text_Right->SetRenderScale(FVector2D(1.0f, 1.0f));
		Text_Right->SetRenderTranslation(FVector2D::ZeroVector);
	}
}
void UNUI_MenuRootWidget::OnHoveredInventory() { HandleTabHovered(EMenuTab::Inventory); }
void UNUI_MenuRootWidget::OnHoveredMap() { HandleTabHovered(EMenuTab::Map); }
void UNUI_MenuRootWidget::OnHoveredCharacter() { HandleTabHovered(EMenuTab::Character); }
void UNUI_MenuRootWidget::OnHoveredQuest() { HandleTabHovered(EMenuTab::Quest); }
void UNUI_MenuRootWidget::OnHoveredSettings() { HandleTabHovered(EMenuTab::Settings); }
void UNUI_MenuRootWidget::OnUnhoveredInventory() { HandleTabUnhovered(EMenuTab::Inventory); }
void UNUI_MenuRootWidget::OnUnhoveredMap() { HandleTabUnhovered(EMenuTab::Map); }
void UNUI_MenuRootWidget::OnUnhoveredCharacter() { HandleTabUnhovered(EMenuTab::Character); }
void UNUI_MenuRootWidget::OnUnhoveredQuest() { HandleTabUnhovered(EMenuTab::Quest); }
void UNUI_MenuRootWidget::OnUnhoveredSettings() { HandleTabUnhovered(EMenuTab::Settings); }
void UNUI_MenuRootWidget::OnPressedInventory() { ApplyPressedContentStyle(Text_Inventory, Image_Accent_Inventory); }
void UNUI_MenuRootWidget::OnPressedMap() { ApplyPressedContentStyle(Text_Map, Image_Accent_Map); }
void UNUI_MenuRootWidget::OnPressedCharacter() { ApplyPressedContentStyle(Text_Character, Image_Accent_Character); }
void UNUI_MenuRootWidget::OnPressedQuest() { ApplyPressedContentStyle(Text_Quest, Image_Accent_Quest); }
void UNUI_MenuRootWidget::OnPressedSettings() { ApplyPressedContentStyle(Text_Settings, Image_Accent_Settings); }
void UNUI_MenuRootWidget::OnReleasedInventory() { ApplyReleasedContentStyle(Text_Inventory, Image_Accent_Inventory, CurrentTab == EMenuTab::Inventory ? TabSelectedColor : TabHoveredColor, CurrentTab == EMenuTab::Inventory); }
void UNUI_MenuRootWidget::OnReleasedMap() { ApplyReleasedContentStyle(Text_Map, Image_Accent_Map, CurrentTab == EMenuTab::Map ? TabSelectedColor : TabHoveredColor, CurrentTab == EMenuTab::Map); }
void UNUI_MenuRootWidget::OnReleasedCharacter() { ApplyReleasedContentStyle(Text_Character, Image_Accent_Character, CurrentTab == EMenuTab::Character ? TabSelectedColor : TabHoveredColor, CurrentTab == EMenuTab::Character); }
void UNUI_MenuRootWidget::OnReleasedQuest() { ApplyReleasedContentStyle(Text_Quest, Image_Accent_Quest, CurrentTab == EMenuTab::Quest ? TabSelectedColor : TabHoveredColor, CurrentTab == EMenuTab::Quest); }
void UNUI_MenuRootWidget::OnReleasedSettings() { ApplyReleasedContentStyle(Text_Settings, Image_Accent_Settings, CurrentTab == EMenuTab::Settings ? TabSelectedColor : TabHoveredColor, CurrentTab == EMenuTab::Settings); }

void UNUI_MenuRootWidget::OnLevelChanged(float Value)
{
	UpdateLevelText(FMath::RoundToInt(Value));
}

FText UNUI_MenuRootWidget::GetTabName(EMenuTab Tab) const
{
	switch (Tab)
	{
	case EMenuTab::Inventory: return INVTEXT("Inventory");
	case EMenuTab::Map: return INVTEXT("Map");
	case EMenuTab::Character: return INVTEXT("Character");
	case EMenuTab::Quest: return INVTEXT("Quest");
	case EMenuTab::Settings: return INVTEXT("Settings");
	default: return FText::GetEmpty();
	}
}

UTexture2D* UNUI_MenuRootWidget::GetHeaderIconForTab(EMenuTab Tab) const
{
	switch (Tab)
	{
	case EMenuTab::Inventory:
		return InventoryHeaderIcon;
	case EMenuTab::Map:
		return MapHeaderIcon;
	case EMenuTab::Character:
		return StatusHeaderIcon;
	case EMenuTab::Quest:
		return QuestHeaderIcon;
	default:
		return nullptr;
	}
}

FText UNUI_MenuRootWidget::GetHeaderLabelForTab(EMenuTab Tab) const
{
	switch (Tab)
	{
	case EMenuTab::Inventory:
		return INVTEXT("INVEN");
	case EMenuTab::Map:
		return INVTEXT("MAP");
	case EMenuTab::Character:
		return INVTEXT("STATUS");
	case EMenuTab::Quest:
		return INVTEXT("QUEST");
	default:
		return FText::GetEmpty();
	}
}

void UNUI_MenuRootWidget::OnCloseAnimFinished()
{
	if (!bIsClosing)
	{
		return;
	}

	bIsMenuOpen = false;
	bIsClosing = false;

	if (Anim_CloseMenu && IsAnimationPlaying(Anim_CloseMenu))
	{
		StopAnimation(Anim_CloseMenu);
	}

	SetRenderOpacity(0.f);
	SetVisibility(ESlateVisibility::Collapsed);
	SetIsEnabled(false);
	bCanOpen = true;
}

void UNUI_MenuRootWidget::OnCooldownEnd()
{
	bCanOpen = true;
}
