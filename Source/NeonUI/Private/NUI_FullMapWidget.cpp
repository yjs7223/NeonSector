#include "NUI_FullMapWidget.h"

#include "NBossZone.h"
#include "NExtractZone.h"
#include "PlayerCharacter.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "NPlayerState.h"
#include "NGameState_Raid.h"
#include "Styling/SlateBrush.h"

namespace
{
	bool IsMarkerActiveForActor(const AActor* Actor)
	{
		if (const ANExtractZone* ExtractZone = Cast<ANExtractZone>(Actor))
		{
			return ExtractZone->IsMapMarkerActive();
		}

		if (const ANBossZone* BossZone = Cast<ANBossZone>(Actor))
		{
			return BossZone->IsMapMarkerActive();
		}

		return false;
	}

	FVector GetMarkerLocationForActor(const AActor* Actor)
	{
		if (const ANExtractZone* ExtractZone = Cast<ANExtractZone>(Actor))
		{
			return ExtractZone->GetMapMarkerLocation();
		}

		if (const ANBossZone* BossZone = Cast<ANBossZone>(Actor))
		{
			return BossZone->GetMapMarkerLocation();
		}

		return Actor ? Actor->GetActorLocation() : FVector::ZeroVector;
	}

	UTexture2D* GetMarkerTextureForActor(const AActor* Actor, UTexture2D* ExtractTexture, UTexture2D* BossTexture)
	{
		if (Cast<ANExtractZone>(Actor))
		{
			return ExtractTexture;
		}

		if (Cast<ANBossZone>(Actor))
		{
			return BossTexture;
		}

		return nullptr;
	}

	bool IsDeadPlayerActor(const AActor* Actor)
	{
		const APlayerCharacter* PlayerActor = Cast<APlayerCharacter>(Actor);
		return PlayerActor && PlayerActor->bIsDead;
	}

	void ApplyImageTexture(UImage* Image, UTexture2D* Texture, const FVector2D& ImageSize, const FLinearColor& FallbackColor)
	{
		if (!Image)
		{
			return;
		}

		if (Texture)
		{
			FSlateBrush Brush = Image->GetBrush();
			Brush.SetResourceObject(Texture);
			Brush.ImageSize = ImageSize;
			Brush.DrawAs = ESlateBrushDrawType::Image;
			Image->SetBrush(Brush);
			Image->SetColorAndOpacity(FLinearColor::White);
			return;
		}

		Image->SetColorAndOpacity(FallbackColor);
	}

	FString ResolveDisplayNameFromPlayerState(const APlayerState* PlayerState)
	{
		if (const ANPlayerState* NeonPlayerState = Cast<ANPlayerState>(PlayerState))
		{
			if (!NeonPlayerState->ProfileData.DisplayName.IsEmpty())
			{
				return NeonPlayerState->ProfileData.DisplayName;
			}
		}

		return PlayerState ? PlayerState->GetPlayerName() : FString();
	}
}

namespace
{
	FVector2D GetCanvasSizeOrFallback(const UCanvasPanel* IconCanvas, float FallbackW, float FallbackH)
	{
		if (!IconCanvas)
		{
			return FVector2D(FallbackW, FallbackH);
		}

		const FVector2D CachedSize = IconCanvas->GetCachedGeometry().GetLocalSize();
		if (CachedSize.X > 0.f && CachedSize.Y > 0.f)
		{
			return CachedSize;
		}

		return FVector2D(FallbackW, FallbackH);
	}
}

void UNUI_FullMapWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	MapOffset = FVector2D::ZeroVector;
	ZoomLevel = ZoomMin;

	if (!PlayerIcon && IconCanvas && WidgetTree)
	{
		PlayerIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		IconCanvas->AddChild(PlayerIcon);
	}

	RefreshLayout();
	UpdateZoomLabel();
	RebuildMapMarkerEntries();
	RefreshMapMarkers();
	RebuildTeammateMarkers();
	UpdateInfoBindings();
	UpdateMapTitleText();
}

void UNUI_FullMapWidget::RefreshLayout()
{
	if (IconCanvas)
	{
		IconCanvas->SetClipping(EWidgetClipping::ClipToBounds);
	}

	if (PlayerIcon)
	{
		UCanvasPanelSlot* PlayerSlot = Cast<UCanvasPanelSlot>(PlayerIcon->Slot);
		if (PlayerSlot)
		{
			PlayerSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
			PlayerSlot->SetSize(PlayerIconSize);
			PlayerSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			PlayerSlot->SetZOrder(3);
		}

		ApplyImageTexture(PlayerIcon, PlayerMarkerTexture, PlayerIconSize, FLinearColor::White);
	}

	if (MapImage)
	{
		UCanvasPanelSlot* MapSlot = Cast<UCanvasPanelSlot>(MapImage->Slot);
		if (MapSlot)
		{
			MapSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
			MapSlot->SetPosition(FVector2D(0.f, 0.f));
			MapSlot->SetSize(FVector2D(MapDisplayW, MapDisplayH));
			MapSlot->SetZOrder(0);
		}
	}

	MapOffset = FVector2D::ZeroVector;
	ZoomLevel = ZoomMin;
	UpdateMapTransform();
	UpdateZoomLabel();
}

void UNUI_FullMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (const APlayerController* LocalPC = GetOwningPlayer())
	{
		if (const APawn* LocalPawn = LocalPC->GetPawn())
		{
			PlayerPos = LocalPawn->GetActorLocation();
			PlayerYaw = LocalPawn->GetActorRotation().Yaw;
		}
	}

	UpdateMapTransform();
	UpdatePlayerIcon();

	MarkerRefreshElapsed += InDeltaTime;
	if (MarkerRefreshElapsed >= MarkerRefreshInterval)
	{
		MarkerRefreshElapsed = 0.0f;
		RebuildMapMarkerEntries();
		RebuildTeammateMarkers();
	}

	RefreshMapMarkers();
	RefreshTeammateMarkers();
	UpdateInfoBindings();
}

void UNUI_FullMapWidget::SetPlayerData(FVector InPlayerPos, float InPlayerYaw)
{
	PlayerPos = InPlayerPos;
	PlayerYaw = InPlayerYaw;

	UpdatePlayerIcon();
	UpdateRaidTimeText();
}

void UNUI_FullMapWidget::SetMapTexture(UTexture2D* InTexture)
{
	if (!MapImage || !InTexture)
	{
		return;
	}

	FSlateBrush Brush = MapImage->GetBrush();
	Brush.SetResourceObject(InTexture);
	Brush.DrawAs = ESlateBrushDrawType::Image;
	Brush.ImageSize = MapTextureSize;
	MapImage->SetBrush(Brush);
}

void UNUI_FullMapWidget::SetPlayerIconOpacity(float InOpacity)
{
	if (!PlayerIcon)
	{
		return;
	}

	PlayerIcon->SetRenderOpacity(FMath::Clamp(InOpacity, 0.f, 1.f));
}

void UNUI_FullMapWidget::SetHideoutMode(bool bInHideoutMode)
{
	if (bHideoutMode == bInHideoutMode)
	{
		UpdateMapTitleText();
		return;
	}

	bHideoutMode = bInHideoutMode;
	UpdateMapTitleText();

	if (PlayerIcon)
	{
		PlayerIcon->SetVisibility(bHideoutMode ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	if (bHideoutMode)
	{
		CollapseMapMarkerEntries();
		CollapseTeammateMarkers();
	}
	else
	{
		RebuildMapMarkerEntries();
		RebuildTeammateMarkers();
	}
}

FReply UNUI_FullMapWidget::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const float WheelDelta = InMouseEvent.GetWheelDelta();
	const float OldZoom = ZoomLevel;
	ZoomLevel = FMath::Clamp(ZoomLevel + WheelDelta * ZoomStep, ZoomMin, ZoomMax);

	if (FMath::IsNearlyEqual(OldZoom, ZoomLevel))
	{
		return FReply::Handled();
	}

	const FVector2D MouseLocal = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	const FVector2D OldScaledSize = FVector2D(MapDisplayW * OldZoom, MapDisplayH * OldZoom);
	const FVector2D CanvasSize = GetCanvasSizeOrFallback(IconCanvas, MapDisplayW, MapDisplayH);
	const FVector2D OldBaseOrigin = (CanvasSize - OldScaledSize) * 0.5f;
	const FVector2D MouseOnMap = (MouseLocal - (OldBaseOrigin + MapOffset)) / OldScaledSize;
	const FVector2D NewScaledSize = GetScaledMapSize();
	const FVector2D NewBaseOrigin = (CanvasSize - NewScaledSize) * 0.5f;
	const FVector2D NewOffset = MouseLocal - NewBaseOrigin - MouseOnMap * NewScaledSize;
	MapOffset = ClampMapOffset(NewOffset, NewScaledSize);

	UpdateZoomLabel();
	return FReply::Handled();
}

FReply UNUI_FullMapWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.IsMouseButtonDown(FKey("LeftMouseButton")))
	{
		bIsDragging = true;
		DragStartMousePos = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		DragStartMapOffset = MapOffset;

		TSharedPtr<SWidget> SlateWidget = GetCachedWidget();
		if (SlateWidget.IsValid())
		{
			return FReply::Handled().CaptureMouse(SlateWidget.ToSharedRef());
		}

		return FReply::Handled();
	}

	return FReply::Unhandled();
}

FReply UNUI_FullMapWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!InMouseEvent.IsMouseButtonDown(FKey("LeftMouseButton")) && bIsDragging)
	{
		bIsDragging = false;
		return FReply::Handled().ReleaseMouseCapture();
	}

	return FReply::Unhandled();
}

FReply UNUI_FullMapWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDragging)
	{
		const FVector2D CurrentMousePos = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		const FVector2D Delta = CurrentMousePos - DragStartMousePos;
		MapOffset = ClampMapOffset(DragStartMapOffset + Delta, GetScaledMapSize());
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

void UNUI_FullMapWidget::UpdateMapTransform()
{
	if (!MapImage) return;

	UCanvasPanelSlot* MapSlot = Cast<UCanvasPanelSlot>(MapImage->Slot);
	if (!MapSlot) return;

	const FVector2D ScaledSize = GetScaledMapSize();
	const FVector2D CanvasSize = GetCanvasSizeOrFallback(IconCanvas, MapDisplayW, MapDisplayH);
	const FVector2D BaseOrigin = (CanvasSize - ScaledSize) * 0.5f;
	if (FMath::IsNearlyEqual(ZoomLevel, ZoomMin))
	{
		MapOffset = FVector2D::ZeroVector;
	}

	MapSlot->SetPosition(BaseOrigin + MapOffset);
	MapSlot->SetSize(ScaledSize);
}

void UNUI_FullMapWidget::UpdatePlayerIcon()
{
	if (!PlayerIcon) return;

	if (bHideoutMode)
	{
		PlayerIcon->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const APlayerController* LocalPC = GetOwningPlayer();
	const AActor* LocalPawn = LocalPC ? LocalPC->GetPawn() : nullptr;
	const bool bDead = IsDeadPlayerActor(LocalPawn);
	const FVector2D IconSize = bDead ? DeadPlayerIconSize : PlayerIconSize;
	UTexture2D* IconTexture = bDead && DeadPlayerMarkerTexture ? DeadPlayerMarkerTexture.Get() : PlayerMarkerTexture.Get();

	const FVector2D IconPosition = WorldToFullMap(PlayerPos);
	if (UCanvasPanelSlot* PlayerSlot = Cast<UCanvasPanelSlot>(PlayerIcon->Slot))
	{
		PlayerSlot->SetPosition(IconPosition);
		PlayerSlot->SetSize(IconSize);
	}

	ApplyImageTexture(PlayerIcon, IconTexture, IconSize, FLinearColor::White);
	PlayerIcon->SetRenderTransformAngle(bDead ? 0.f : PlayerYaw);
	PlayerIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UNUI_FullMapWidget::UpdateZoomLabel()
{
	if (!ZoomLabelText) return;
	ZoomLabelText->SetText(FText::FromString(FString::Printf(TEXT("X%.1f"), ZoomLevel)));
}

void UNUI_FullMapWidget::UpdateInfoBindings()
{
	TArray<AActor*> PlayerActors;
	if (GetWorld())
	{
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerCharacter::StaticClass(), PlayerActors);
	}

	UpdateAlivePlayersText();
	UpdateRaidTimeText();
	UpdateCurrentLocationText();
	UpdateSquadInfo(PlayerActors);
}

void UNUI_FullMapWidget::UpdateMapTitleText()
{
	if (MapName)
	{
		MapName->SetText(FText::FromString(bHideoutMode ? TEXT("Hide out") : TEXT("Cyber City")));
	}

	if (Mapsubname)
	{
		Mapsubname->SetText(FText::FromString(bHideoutMode ? TEXT("Sector 00 - FULL MAP") : TEXT("Sector 01 - FULL MAP")));
	}
}

void UNUI_FullMapWidget::UpdateAlivePlayersText()
{
	if (!AlivePlayersText)
	{
		return;
	}

	int32 PlayerCount = 0;
	if (const UWorld* World = GetWorld())
	{
		if (const AGameStateBase* GameState = World->GetGameState())
		{
			for (const APlayerState* PlayerState : GameState->PlayerArray)
			{
				if (IsValid(PlayerState))
				{
					++PlayerCount;
				}
			}
		}
	}

	AlivePlayersText->SetText(FText::AsNumber(PlayerCount));
}

void UNUI_FullMapWidget::UpdateRaidTimeText()
{
	if (!RaidTimeText)
	{
		return;
	}

	float ElapsedSeconds = 0.0f;
	if (const UWorld* World = GetWorld())
	{
		if (const ANGameState_Raid* RaidGameState = World->GetGameState<ANGameState_Raid>())
		{
			ElapsedSeconds = RaidGameState->GetRaidElapsedServerTime();
		}
	}

	RaidTimeText->SetText(FormatRaidTime(ElapsedSeconds));
}

void UNUI_FullMapWidget::UpdateCurrentLocationText()
{
	if (!CurrentLocationText)
	{
		return;
	}

	CurrentLocationText->SetText(FText::FromString(
		FString::Printf(TEXT("X %.0f   Y %.0f"), PlayerPos.X, PlayerPos.Y)));
}

void UNUI_FullMapWidget::UpdateSquadInfo(const TArray<AActor*>& PlayerActors)
{
	TMap<const APlayerState*, const APlayerCharacter*> PlayerCharacterByState;
	for (const AActor* Actor : PlayerActors)
	{
		const APlayerCharacter* PlayerActor = Cast<APlayerCharacter>(Actor);
		const APlayerState* PlayerState = PlayerActor ? PlayerActor->GetPlayerState() : nullptr;
		if (PlayerState && PlayerActor)
		{
			PlayerCharacterByState.Add(PlayerState, PlayerActor);
		}
	}

	TArray<const APlayerState*> SquadPlayerStates;
	const APlayerController* LocalPC = GetOwningPlayer();
	const APlayerState* LocalPlayerState = LocalPC ? LocalPC->PlayerState : nullptr;

	if (const UWorld* World = GetWorld())
	{
		if (const AGameStateBase* GameState = World->GetGameState())
		{
			for (const APlayerState* PlayerState : GameState->PlayerArray)
			{
				if (!IsValid(PlayerState))
				{
					continue;
				}

				if (PlayerState == LocalPlayerState)
				{
					SquadPlayerStates.Insert(PlayerState, 0);
				}
				else
				{
					SquadPlayerStates.Add(PlayerState);
				}
			}
		}
	}

	for (int32 SlotIndex = 0; SlotIndex < 2; ++SlotIndex)
	{
		if (SquadPlayerStates.IsValidIndex(SlotIndex))
		{
			const APlayerState* PlayerState = SquadPlayerStates[SlotIndex];
			const APlayerCharacter* const* FoundCharacter = PlayerCharacterByState.Find(PlayerState);
			SetSquadSlot(SlotIndex, PlayerState, FoundCharacter ? *FoundCharacter : nullptr);
		}
		else
		{
			ClearSquadSlot(SlotIndex);
		}
	}
}

void UNUI_FullMapWidget::SetSquadSlot(int32 SlotIndex, const APlayerState* PlayerState, const APlayerCharacter* PlayerActor)
{
	UTextBlock* const NameTexts[] = { SquadNameText_0, SquadNameText_1 };
	UTextBlock* const HPTexts[] = { SquadHPText_0, SquadHPText_1 };
	UProgressBar* const HPBars[] = { SquadHPBar_0, SquadHPBar_1 };

	if (!PlayerState || SlotIndex < 0 || SlotIndex >= 2)
	{
		return;
	}

	FString DisplayName = ResolveDisplayNameFromPlayerState(PlayerState);
	if (DisplayName.IsEmpty())
	{
		DisplayName = FString::Printf(TEXT("Player %d"), SlotIndex + 1);
	}

	if (PlayerState == (GetOwningPlayer() ? GetOwningPlayer()->PlayerState : nullptr))
	{
		DisplayName += TEXT(" (YOU)");
	}

	const bool bDeadOrMissing = !PlayerActor || PlayerActor->bIsDead;
	const float MaxHP = PlayerActor ? FMath::Max(1.0f, PlayerActor->MaxHP) : 1.0f;
	const float CurHP = PlayerActor ? FMath::Clamp(PlayerActor->CurHP, 0.0f, MaxHP) : 0.0f;
	const float HPRatio = bDeadOrMissing ? 0.0f : CurHP / MaxHP;

	if (NameTexts[SlotIndex])
	{
		NameTexts[SlotIndex]->SetText(FText::FromString(DisplayName));
		NameTexts[SlotIndex]->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	if (HPTexts[SlotIndex])
	{
		const FString HPString = bDeadOrMissing
			? TEXT("KIA")
			: FString::Printf(TEXT("%.0f"), CurHP);
		HPTexts[SlotIndex]->SetText(FText::FromString(HPString));
		HPTexts[SlotIndex]->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	if (HPBars[SlotIndex])
	{
		HPBars[SlotIndex]->SetPercent(HPRatio);
		HPBars[SlotIndex]->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UNUI_FullMapWidget::ClearSquadSlot(int32 SlotIndex)
{
	UTextBlock* const NameTexts[] = { SquadNameText_0, SquadNameText_1 };
	UTextBlock* const HPTexts[] = { SquadHPText_0, SquadHPText_1 };
	UProgressBar* const HPBars[] = { SquadHPBar_0, SquadHPBar_1 };

	if (SlotIndex < 0 || SlotIndex >= 2)
	{
		return;
	}

	if (NameTexts[SlotIndex])
	{
		NameTexts[SlotIndex]->SetText(FText::GetEmpty());
		NameTexts[SlotIndex]->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (HPTexts[SlotIndex])
	{
		HPTexts[SlotIndex]->SetText(FText::GetEmpty());
		HPTexts[SlotIndex]->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (HPBars[SlotIndex])
	{
		HPBars[SlotIndex]->SetPercent(0.0f);
		HPBars[SlotIndex]->SetVisibility(ESlateVisibility::Collapsed);
	}
}

FText UNUI_FullMapWidget::FormatRaidTime(float ElapsedSeconds)
{
	const int32 TotalSeconds = FMath::Max(0, FMath::FloorToInt(ElapsedSeconds));
	const int32 Minutes = TotalSeconds / 60;
	const int32 Seconds = TotalSeconds % 60;

	return FText::FromString(FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds));
}

FVector2D UNUI_FullMapWidget::GetScaledMapSize() const
{
	return FVector2D(MapDisplayW * ZoomLevel, MapDisplayH * ZoomLevel);
}

FVector2D UNUI_FullMapWidget::ClampMapOffset(FVector2D InOffset, FVector2D InScaledSize) const
{
	const FVector2D CanvasSize = GetCanvasSizeOrFallback(IconCanvas, MapDisplayW, MapDisplayH);

	if (InScaledSize.X <= CanvasSize.X)
	{
		InOffset.X = 0.f;
	}
	else
	{
		const float HalfOverflowX = (InScaledSize.X - CanvasSize.X) * 0.5f;
		InOffset.X = FMath::Clamp(InOffset.X, -HalfOverflowX, HalfOverflowX);
	}

	if (InScaledSize.Y <= CanvasSize.Y)
	{
		InOffset.Y = 0.f;
	}
	else
	{
		const float HalfOverflowY = (InScaledSize.Y - CanvasSize.Y) * 0.5f;
		InOffset.Y = FMath::Clamp(InOffset.Y, -HalfOverflowY, HalfOverflowY);
	}

	return InOffset;
}

void UNUI_FullMapWidget::RefreshMapMarkers()
{
	if (bHideoutMode)
	{
		CollapseMapMarkerEntries();
		return;
	}

	for (FMapMarkerEntry& MarkerEntry : MapMarkerEntries)
	{
		UpdateMapMarkerEntry(MarkerEntry);
	}
}

void UNUI_FullMapWidget::RebuildMapMarkerEntries()
{
	if (bHideoutMode)
	{
		CollapseMapMarkerEntries();
		return;
	}

	if (!IconCanvas || !GetWorld())
	{
		return;
	}

	TSet<TWeakObjectPtr<AActor>> ExistingActors;
	for (int32 Index = MapMarkerEntries.Num() - 1; Index >= 0; --Index)
	{
		FMapMarkerEntry& MarkerEntry = MapMarkerEntries[Index];
		if (!MarkerEntry.Actor.IsValid())
		{
			if (MarkerEntry.Icon)
			{
				MarkerEntry.Icon->RemoveFromParent();
			}
			MapMarkerEntries.RemoveAt(Index);
			continue;
		}

		ExistingActors.Add(MarkerEntry.Actor);
	}

	TArray<AActor*> FoundExtractZones;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ANExtractZone::StaticClass(), FoundExtractZones);
	for (AActor* Actor : FoundExtractZones)
	{
		if (!Actor || ExistingActors.Contains(Actor))
		{
			continue;
		}

		UImage* MarkerIcon = WidgetTree ? WidgetTree->ConstructWidget<UImage>(UImage::StaticClass()) : nullptr;
		if (!MarkerIcon)
		{
			continue;
		}

		if (UTexture2D* MarkerTexture = GetMarkerTextureForActor(Actor, ExtractMarkerTexture, BossMarkerTexture))
		{
			FSlateBrush Brush;
			Brush.SetResourceObject(MarkerTexture);
			Brush.ImageSize = MarkerIconSize;
			Brush.DrawAs = ESlateBrushDrawType::Image;
			MarkerIcon->SetBrush(Brush);
		}
		else
		{
			MarkerIcon->SetColorAndOpacity(FLinearColor::Green);
		}

		MarkerIcon->SetVisibility(ESlateVisibility::Collapsed);
		IconCanvas->AddChild(MarkerIcon);

		if (UCanvasPanelSlot* MarkerSlot = Cast<UCanvasPanelSlot>(MarkerIcon->Slot))
		{
			MarkerSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
			MarkerSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			MarkerSlot->SetSize(MarkerIconSize);
			MarkerSlot->SetZOrder(2);
		}

		FMapMarkerEntry& NewEntry = MapMarkerEntries.AddDefaulted_GetRef();
		NewEntry.Actor = Actor;
		NewEntry.Icon = MarkerIcon;
		ExistingActors.Add(Actor);
	}

	TArray<AActor*> FoundBossZones;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ANBossZone::StaticClass(), FoundBossZones);
	for (AActor* Actor : FoundBossZones)
	{
		if (!Actor || ExistingActors.Contains(Actor))
		{
			continue;
		}

		UImage* MarkerIcon = WidgetTree ? WidgetTree->ConstructWidget<UImage>(UImage::StaticClass()) : nullptr;
		if (!MarkerIcon)
		{
			continue;
		}

		if (UTexture2D* MarkerTexture = GetMarkerTextureForActor(Actor, ExtractMarkerTexture, BossMarkerTexture))
		{
			FSlateBrush Brush;
			Brush.SetResourceObject(MarkerTexture);
			Brush.ImageSize = MarkerIconSize;
			Brush.DrawAs = ESlateBrushDrawType::Image;
			MarkerIcon->SetBrush(Brush);
		}
		else
		{
			MarkerIcon->SetColorAndOpacity(FLinearColor::Red);
		}

		MarkerIcon->SetVisibility(ESlateVisibility::Collapsed);
		IconCanvas->AddChild(MarkerIcon);

		if (UCanvasPanelSlot* MarkerSlot = Cast<UCanvasPanelSlot>(MarkerIcon->Slot))
		{
			MarkerSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
			MarkerSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			MarkerSlot->SetSize(MarkerIconSize);
			MarkerSlot->SetZOrder(2);
		}

		FMapMarkerEntry& NewEntry = MapMarkerEntries.AddDefaulted_GetRef();
		NewEntry.Actor = Actor;
		NewEntry.Icon = MarkerIcon;
		ExistingActors.Add(Actor);
	}
}

void UNUI_FullMapWidget::RebuildTeammateMarkers()
{
	if (bHideoutMode)
	{
		CollapseTeammateMarkers();
		return;
	}

	if (!IconCanvas || !GetWorld())
	{
		return;
	}

	APlayerController* LocalPC = GetOwningPlayer();
	const APlayerState* LocalPlayerState = LocalPC ? LocalPC->PlayerState : nullptr;

	TSet<TWeakObjectPtr<APlayerState>> ExistingPlayerStates;
	for (int32 i = TeammateEntries.Num() - 1; i >= 0; --i)
	{
		if (!TeammateEntries[i].PlayerState.IsValid())
		{
			if (TeammateEntries[i].Icon)
			{
				TeammateEntries[i].Icon->RemoveFromParent();
			}
			TeammateEntries.RemoveAt(i);
			continue;
		}
		ExistingPlayerStates.Add(TeammateEntries[i].PlayerState);
	}

	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState)
	{
		return;
	}

	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		if (!IsValid(PlayerState) || PlayerState == LocalPlayerState || ExistingPlayerStates.Contains(PlayerState))
		{
			continue;
		}

		APawn* PlayerPawn = PlayerState->GetPawn();
		AActor* Actor = Cast<AActor>(PlayerPawn);
		if (!Actor)
		{
			continue;
		}

		UImage* Icon = WidgetTree ? WidgetTree->ConstructWidget<UImage>(UImage::StaticClass()) : nullptr;
		if (!Icon)
		{
			continue;
		}

		if (TeammateMarkerTexture)
		{
			ApplyImageTexture(Icon, TeammateMarkerTexture, TeammateIconSize, FLinearColor::Yellow);
		}
		else
		{
			Icon->SetColorAndOpacity(FLinearColor::Yellow);
		}

		Icon->SetVisibility(ESlateVisibility::Collapsed);
		IconCanvas->AddChild(Icon);

		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Icon->Slot))
		{
			CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
			CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			CanvasSlot->SetSize(TeammateIconSize);
			CanvasSlot->SetZOrder(3);
		}

		FMapMarkerEntry& NewEntry = TeammateEntries.AddDefaulted_GetRef();
		NewEntry.Actor = Actor;
		NewEntry.PlayerState = PlayerState;
		NewEntry.Icon = Icon;
		ExistingPlayerStates.Add(PlayerState);
	}
}

void UNUI_FullMapWidget::RefreshTeammateMarkers()
{
	if (bHideoutMode)
	{
		CollapseTeammateMarkers();
		return;
	}

	for (FMapMarkerEntry& Entry : TeammateEntries)
	{
		if (!Entry.Icon)
		{
			continue;
		}

		AActor* MarkerActor = Entry.Actor.Get();
		if (!MarkerActor && Entry.PlayerState.IsValid())
		{
			MarkerActor = Entry.PlayerState->GetPawn();
			Entry.Actor = MarkerActor;
		}

		if (!MarkerActor)
		{
			Entry.Icon->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}

		const FVector2D IconPos = WorldToFullMap(MarkerActor->GetActorLocation());
		const bool bDead = IsDeadPlayerActor(MarkerActor);
		const FVector2D IconSize = bDead ? DeadTeammateIconSize : TeammateIconSize;
		UTexture2D* IconTexture = bDead && DeadTeammateMarkerTexture ? DeadTeammateMarkerTexture.Get() : TeammateMarkerTexture.Get();

		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Entry.Icon->Slot))
		{
			CanvasSlot->SetPosition(IconPos);
			CanvasSlot->SetSize(IconSize);
		}

		ApplyImageTexture(Entry.Icon, IconTexture, IconSize, FLinearColor::Yellow);
		Entry.Icon->SetRenderTransformAngle(bDead ? 0.f : MarkerActor->GetActorRotation().Yaw);
		Entry.Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UNUI_FullMapWidget::CollapseMapMarkerEntries()
{
	for (FMapMarkerEntry& Entry : MapMarkerEntries)
	{
		if (Entry.Icon)
		{
			Entry.Icon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UNUI_FullMapWidget::CollapseTeammateMarkers()
{
	for (FMapMarkerEntry& Entry : TeammateEntries)
	{
		if (Entry.Icon)
		{
			Entry.Icon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UNUI_FullMapWidget::UpdateMapMarkerEntry(FMapMarkerEntry& MarkerEntry)
{
	if (!MarkerEntry.Actor.IsValid() || !MarkerEntry.Icon)
	{
		return;
	}

	if (!IsMarkerActiveForActor(MarkerEntry.Actor.Get()))
	{
		MarkerEntry.Icon->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const FVector2D MarkerPos = WorldToFullMap(GetMarkerLocationForActor(MarkerEntry.Actor.Get()));
	if (UCanvasPanelSlot* MarkerSlot = Cast<UCanvasPanelSlot>(MarkerEntry.Icon->Slot))
	{
		MarkerSlot->SetPosition(MarkerPos);
	}

	MarkerEntry.Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
}

FVector2D UNUI_FullMapWidget::WorldToFullMap(const FVector& WorldPos) const
{
	const float MapSizeX = MapMaxX - MapMinX;
	const float MapSizeY = MapMaxY - MapMinY;
	if (MapSizeX <= 0.f || MapSizeY <= 0.f)
	{
		return FVector2D::ZeroVector;
	}

	const float NormU = (WorldPos.Y - MapMinY) / MapSizeY;
	const float NormV = 1.f - (WorldPos.X - MapMinX) / MapSizeX;
	const FVector2D ScaledSize = GetScaledMapSize();
	const FVector2D CanvasSize = GetCanvasSizeOrFallback(IconCanvas, MapDisplayW, MapDisplayH);
	const FVector2D BaseOrigin = (CanvasSize - ScaledSize) * 0.5f;

	return FVector2D(
		BaseOrigin.X + MapOffset.X + NormU * ScaledSize.X,
		BaseOrigin.Y + MapOffset.Y + NormV * ScaledSize.Y);
}
