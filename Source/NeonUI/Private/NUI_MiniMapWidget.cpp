#include "NUI_MiniMapWidget.h"

#include "NBossZone.h"
#include "NExtractZone.h"
#include "PlayerCharacter.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/RetainerBox.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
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
}

void UNUI_MiniMapWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!PlayerIcon && IconCanvas && WidgetTree)
	{
		PlayerIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		IconCanvas->AddChild(PlayerIcon);
	}

	if (PlayerIcon)
	{
		UCanvasPanelSlot* PlayerSlot = Cast<UCanvasPanelSlot>(PlayerIcon->Slot);
		if (PlayerSlot)
		{
			PlayerSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
			PlayerSlot->SetSize(FVector2D(PlayerIconSize, PlayerIconSize));
			PlayerSlot->SetPosition(FVector2D(MinimapSize / 2.f, MinimapSize / 2.f));
			PlayerSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		}

		ApplyImageTexture(PlayerIcon, PlayerMarkerTexture, FVector2D(PlayerIconSize, PlayerIconSize), FLinearColor::White);
	}

	CurMapMinX = DefaultMapMinX;
	CurMapMaxX = DefaultMapMaxX;
	CurMapMinY = DefaultMapMinY;
	CurMapMaxY = DefaultMapMaxY;

	if (MapImage)
	{
		DefaultMapBrush = MapImage->GetBrush();
	}

	SetupBorderAndMask();
	RebuildMapMarkerEntries();
	RebuildTeammateMarkers();
}

void UNUI_MiniMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdateZone();
	UpdateMapImage();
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
}

void UNUI_MiniMapWidget::SetPlayerData(FVector InPlayerPos, float InPlayerYaw)
{
	PlayerPos = InPlayerPos;
	PlayerYaw = InPlayerYaw;
}

void UNUI_MiniMapWidget::SetupBorderAndMask()
{
	if (MapRetainer)
	{
		UCanvasPanelSlot* RetainerSlot = Cast<UCanvasPanelSlot>(MapRetainer->Slot);
		if (RetainerSlot)
		{
			RetainerSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
			RetainerSlot->SetPosition(FVector2D(0.f, 0.f));
			RetainerSlot->SetSize(FVector2D(MinimapSize, MinimapSize));
			RetainerSlot->SetZOrder(0);
		}
	}

	if (IconCanvas)
	{
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(IconCanvas->Slot))
		{
			CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
			CanvasSlot->SetPosition(FVector2D(0.f, 0.f));
			CanvasSlot->SetSize(FVector2D(MinimapSize, MinimapSize));
			CanvasSlot->SetZOrder(0);
		}
	}

	if (MapImage)
	{
		if (UCanvasPanelSlot* MapSlot = Cast<UCanvasPanelSlot>(MapImage->Slot))
		{
			MapSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
			MapSlot->SetPosition(FVector2D(0.f, 0.f));
			MapSlot->SetSize(FVector2D(MinimapSize, MinimapSize));
			MapSlot->SetAlignment(FVector2D::ZeroVector);
			MapSlot->SetZOrder(0);
		}

		FSlateBrush Brush = MapImage->GetBrush();
		Brush.ImageSize = FVector2D(MinimapSize, MinimapSize);
		Brush.DrawAs = ESlateBrushDrawType::Image;
		MapImage->SetBrush(Brush);
	}

	if (BorderImage)
	{
		if (BorderTexture)
		{
			FSlateBrush Brush;
			Brush.SetResourceObject(BorderTexture);
			Brush.ImageSize = FVector2D(MinimapSize, MinimapSize);
			Brush.DrawAs = ESlateBrushDrawType::Image;
			Brush.TintColor = FSlateColor(FLinearColor(1.f, 1.f, 1.f, 1.f));
			BorderImage->SetBrush(Brush);
		}

		const float BorderSize = MinimapSize;// +20.f;
		const float BorderOffset = 0.f;

		UCanvasPanelSlot* BorderSlot = Cast<UCanvasPanelSlot>(BorderImage->Slot);
		if (BorderSlot)
		{
			BorderSlot->SetAnchors(FAnchors(0.f, 0.f, 0.f, 0.f));
			BorderSlot->SetPosition(FVector2D(BorderOffset, BorderOffset));
			BorderSlot->SetSize(FVector2D(BorderSize, BorderSize));
			BorderSlot->SetZOrder(3);
		}

		BorderImage->SetVisibility(
			bShowBorder ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed
		);
	}
}

void UNUI_MiniMapWidget::UpdateZone()
{
	int32 FoundZone = -1;
	for (int32 i = 0; i < Zones.Num(); ++i)
	{
		const FMinimapZone& Z = Zones[i];

		if (PlayerPos.X < Z.TriggerX.X || PlayerPos.X > Z.TriggerX.Y) continue;
		if (PlayerPos.Y < Z.TriggerY.X || PlayerPos.Y > Z.TriggerY.Y) continue;

		if (Z.bUseZTrigger)
		{
			if (PlayerPos.Z < Z.TriggerZ.X || PlayerPos.Z > Z.TriggerZ.Y) continue;
		}

		FoundZone = i;
		break;
	}

	if (FoundZone != CurrentZoneIndex)
	{
		CurrentZoneIndex = FoundZone;
		ApplyZone(FoundZone);
	}
}

void UNUI_MiniMapWidget::ApplyZone(int32 ZoneIndex)
{
	if (!MapImage) return;

	UTexture2D* NewTexture = nullptr;

	if (ZoneIndex == -1)
	{
		CurMapMinX = DefaultMapMinX;
		CurMapMaxX = DefaultMapMaxX;
		CurMapMinY = DefaultMapMinY;
		CurMapMaxY = DefaultMapMaxY;
		NewTexture = DefaultMapTexture;

		if (!NewTexture)
		{
			FSlateBrush Brush = DefaultMapBrush;
			Brush.ImageSize = FVector2D(MinimapSize, MinimapSize);
			Brush.DrawAs = ESlateBrushDrawType::Image;
			MapImage->SetBrush(Brush);
			return;
		}
	}
	else
	{
		const FMinimapZone& Z = Zones[ZoneIndex];
		CurMapMinX = Z.MapMinX;
		CurMapMaxX = Z.MapMaxX;
		CurMapMinY = Z.MapMinY;
		CurMapMaxY = Z.MapMaxY;
		NewTexture = Z.MapTexture;
	}

	if (NewTexture)
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(NewTexture);
		Brush.ImageSize = FVector2D(MinimapSize, MinimapSize);
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.TintColor = FSlateColor(FLinearColor::White);
		MapImage->SetBrush(Brush);
	}
}

void UNUI_MiniMapWidget::UpdateMapImage()
{
	if (!MapImage) return;

	const float MapSizeX = CurMapMaxX - CurMapMinX;
	const float MapSizeY = CurMapMaxY - CurMapMinY;

	if (MapSizeX <= 0.f || MapSizeY <= 0.f) return;

	const float RenderedW = MinimapSize * MapSizeY / (2.f * ZoomScale);
	const float RenderedH = MinimapSize * MapSizeX / (2.f * ZoomScale);

	const float NormU = (PlayerPos.Y - CurMapMinY) / MapSizeY;
	const float NormV = 1.f - (PlayerPos.X - CurMapMinX) / MapSizeX;

	const float MapOffsetX = RenderedW * (0.5f - NormU);
	const float MapOffsetY = RenderedH * (0.5f - NormV);

	MapImage->SetRenderScale(FVector2D(RenderedW / MinimapSize, RenderedH / MinimapSize));
	MapImage->SetRenderTranslation(FVector2D(MapOffsetX, MapOffsetY));
}

void UNUI_MiniMapWidget::UpdatePlayerIcon()
{
	if (!PlayerIcon) return;

	const APlayerController* LocalPC = GetOwningPlayer();
	const AActor* LocalPawn = LocalPC ? LocalPC->GetPawn() : nullptr;
	const bool bDead = IsDeadPlayerActor(LocalPawn);
	const float IconSizeValue = bDead ? DeadPlayerIconSize : PlayerIconSize;
	const FVector2D IconSize(IconSizeValue, IconSizeValue);
	UTexture2D* IconTexture = bDead && DeadPlayerMarkerTexture ? DeadPlayerMarkerTexture.Get() : PlayerMarkerTexture.Get();

	if (UCanvasPanelSlot* PlayerSlot = Cast<UCanvasPanelSlot>(PlayerIcon->Slot))
	{
		PlayerSlot->SetSize(IconSize);
		PlayerSlot->SetPosition(FVector2D(MinimapSize / 2.f, MinimapSize / 2.f));
	}

	ApplyImageTexture(PlayerIcon, IconTexture, IconSize, FLinearColor::White);

	if (bRotatePlayerIcon && !bDead)
	{
		PlayerIcon->SetRenderTransformAngle(PlayerYaw);
	}
	else
	{
		PlayerIcon->SetRenderTransformAngle(0.f);
	}
}

FVector2D UNUI_MiniMapWidget::WorldToMinimap(FVector TargetWorldPos)
{
	const float MapSizeX = CurMapMaxX - CurMapMinX;
	const float MapSizeY = CurMapMaxY - CurMapMinY;
	if (MapSizeX <= 0.f || MapSizeY <= 0.f)
	{
		return FVector2D(MinimapSize * 0.5f, MinimapSize * 0.5f);
	}

	const float RenderedW = MinimapSize * MapSizeY / (2.f * ZoomScale);
	const float RenderedH = MinimapSize * MapSizeX / (2.f * ZoomScale);
	const float DeltaU = (TargetWorldPos.Y - PlayerPos.Y) / MapSizeY;
	const float DeltaV = -(TargetWorldPos.X - PlayerPos.X) / MapSizeX;

	return FVector2D(
		(MinimapSize * 0.5f) + (DeltaU * RenderedW),
		(MinimapSize * 0.5f) + (DeltaV * RenderedH)
	);
}

bool UNUI_MiniMapWidget::IsIconInMinimapBounds(FVector2D IconPos)
{
	const float CX = MinimapSize / 2.f;
	const float CY = MinimapSize / 2.f;
	const float Radius = MinimapSize / 2.f;

	const float DistSq = FMath::Square(IconPos.X - CX) + FMath::Square(IconPos.Y - CY);
	return DistSq <= FMath::Square(Radius);
}

void UNUI_MiniMapWidget::RefreshMapMarkers()
{
	for (FMapMarkerEntry& MarkerEntry : MapMarkerEntries)
	{
		UpdateMapMarkerEntry(MarkerEntry);
	}
}

void UNUI_MiniMapWidget::RebuildMapMarkerEntries()
{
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

	auto AddMarkerForActors = [this, &ExistingActors](const TArray<AActor*>& Actors, const FLinearColor& FallbackColor)
	{
		for (AActor* Actor : Actors)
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
				MarkerIcon->SetColorAndOpacity(FallbackColor);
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
	};

	TArray<AActor*> FoundExtractZones;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ANExtractZone::StaticClass(), FoundExtractZones);
	AddMarkerForActors(FoundExtractZones, FLinearColor::Green);

	TArray<AActor*> FoundBossZones;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ANBossZone::StaticClass(), FoundBossZones);
	AddMarkerForActors(FoundBossZones, FLinearColor::Red);
}

void UNUI_MiniMapWidget::RebuildTeammateMarkers()
{
	if (!IconCanvas || !GetWorld())
	{
		return;
	}

	APlayerController* LocalPC = GetOwningPlayer();
	APawn* LocalPawn = LocalPC ? LocalPC->GetPawn() : nullptr;

	// 유효하지 않은 항목 제거
	TSet<TWeakObjectPtr<AActor>> ExistingActors;
	for (int32 i = TeammateEntries.Num() - 1; i >= 0; --i)
	{
		if (!TeammateEntries[i].Actor.IsValid())
		{
			if (TeammateEntries[i].Icon)
			{
				TeammateEntries[i].Icon->RemoveFromParent();
			}
			TeammateEntries.RemoveAt(i);
			continue;
		}
		ExistingActors.Add(TeammateEntries[i].Actor);
	}

	// 모든 플레이어 캐릭터 검색 후 로컬 플레이어 제외
	TArray<AActor*> FoundPlayers;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerCharacter::StaticClass(), FoundPlayers);

	for (AActor* Actor : FoundPlayers)
	{
		if (!Actor || Actor == LocalPawn || ExistingActors.Contains(Actor))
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
			CanvasSlot->SetZOrder(2);
		}

		FMapMarkerEntry& NewEntry = TeammateEntries.AddDefaulted_GetRef();
		NewEntry.Actor = Actor;
		NewEntry.Icon = Icon;
		ExistingActors.Add(Actor);
	}
}

void UNUI_MiniMapWidget::RefreshTeammateMarkers()
{
	for (FMapMarkerEntry& Entry : TeammateEntries)
	{
		if (!Entry.Actor.IsValid() || !Entry.Icon)
		{
			continue;
		}

		const FVector TeammatePos = Entry.Actor->GetActorLocation();
		const FVector2D IconPos = WorldToMinimap(TeammatePos);
		const bool bDead = IsDeadPlayerActor(Entry.Actor.Get());
		const FVector2D IconSize = bDead ? DeadTeammateIconSize : TeammateIconSize;
		UTexture2D* IconTexture = bDead && DeadTeammateMarkerTexture ? DeadTeammateMarkerTexture.Get() : TeammateMarkerTexture.Get();

		if (!IsIconInMinimapBounds(IconPos))
		{
			Entry.Icon->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}

		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Entry.Icon->Slot))
		{
			CanvasSlot->SetPosition(IconPos);
			CanvasSlot->SetSize(IconSize);
		}

		ApplyImageTexture(Entry.Icon, IconTexture, IconSize, FLinearColor::Yellow);
		Entry.Icon->SetRenderTransformAngle(bDead ? 0.f : Entry.Actor->GetActorRotation().Yaw);
		Entry.Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UNUI_MiniMapWidget::UpdateMapMarkerEntry(FMapMarkerEntry& MarkerEntry)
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

	const FVector MarkerWorldLocation = GetMarkerLocationForActor(MarkerEntry.Actor.Get());
	const FVector2D WorldDelta(
		MarkerWorldLocation.X - PlayerPos.X,
		MarkerWorldLocation.Y - PlayerPos.Y);

	const float WorldRadius = (MinimapSize * 0.5f) * ZoomScale;

	if (WorldDelta.SizeSquared() > FMath::Square(WorldRadius))
	{
		MarkerEntry.Icon->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const FVector2D MarkerPos = WorldToMinimap(MarkerWorldLocation);
	if (!IsIconInMinimapBounds(MarkerPos))
	{
		MarkerEntry.Icon->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	if (UCanvasPanelSlot* MarkerSlot = Cast<UCanvasPanelSlot>(MarkerEntry.Icon->Slot))
	{
		MarkerSlot->SetPosition(MarkerPos);
	}

	MarkerEntry.Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
}
