#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Texture2D.h"
#include "NUI_MiniMapWidget.generated.h"

class AActor;

// ── 존별 미니맵 설정 ──────────────────────────────────────────────────────────
USTRUCT(BlueprintType)
struct FMinimapZone
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone", meta = (DisplayName = "존 이름"))
	FString ZoneName = TEXT("New Zone");

	// 이 존의 트리거 범위 (플레이어 X 좌표)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone", meta = (DisplayName = "트리거 X (Min/Max)"))
	FVector2D TriggerX = FVector2D(-99999.f, 99999.f);

	// 이 존의 트리거 범위 (플레이어 Y 좌표)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone", meta = (DisplayName = "트리거 Y (Min/Max)"))
	FVector2D TriggerY = FVector2D(-99999.f, 99999.f);

	// Z 체크 활성화 (층 구분이 필요한 건물에서만 true)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone", meta = (DisplayName = "Z 체크 사용 (층 구분)"))
	bool bUseZTrigger = false;

	// 이 존의 트리거 범위 (플레이어 Z 좌표 / bUseZTrigger=true 일 때만 적용)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone", meta = (DisplayName = "트리거 Z (Min/Max)", EditCondition = "bUseZTrigger"))
	FVector2D TriggerZ = FVector2D(-99999.f, 99999.f);

	// 이 존에서 표시할 맵 텍스처
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone", meta = (DisplayName = "맵 텍스처"))
	TObjectPtr<UTexture2D> MapTexture = nullptr;

	// 이 존의 맵 월드 경계값 (좌상 X, 우하 X)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone", meta = (DisplayName = "Map MinX (좌상 X)"))
	float MapMinX = -28543.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone", meta = (DisplayName = "Map MaxX (우하 X)"))
	float MapMaxX = 8600.f;

	// 이 존의 맵 월드 경계값 (우하 Y, 좌상 Y)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone", meta = (DisplayName = "Map MinY (우하 Y)"))
	float MapMinY = -10200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zone", meta = (DisplayName = "Map MaxY (좌상 Y)"))
	float MapMaxY = 18000.f;
};

// ─────────────────────────────────────────────────────────────────────────────

UCLASS()
class NEONUI_API UNUI_MiniMapWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable)
	void SetPlayerData(FVector InPlayerPos, float InPlayerYaw);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Settings")
	float MinimapSize = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Settings")
	float ZoomScale = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Settings")
	bool bRotatePlayerIcon = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Settings")
	float PlayerIconSize = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Player")
	TObjectPtr<UTexture2D> PlayerMarkerTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Player")
	TObjectPtr<UTexture2D> DeadPlayerMarkerTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Player")
	float DeadPlayerIconSize = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Settings")
	FVector2D MapTextureSize = FVector2D(390.f, 495.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Border")
	TObjectPtr<class UTexture2D> BorderTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Border")
	bool bShowBorder = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	TObjectPtr<UTexture2D> ExtractMarkerTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	TObjectPtr<UTexture2D> BossMarkerTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	FVector2D MarkerIconSize = FVector2D(18.f, 18.f);

	// 동료 플레이어 아이콘 텍스처 (없으면 노란색으로 표시)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	TObjectPtr<UTexture2D> TeammateMarkerTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	FVector2D TeammateIconSize = FVector2D(20.f, 20.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	TObjectPtr<UTexture2D> DeadTeammateMarkerTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	FVector2D DeadTeammateIconSize = FVector2D(20.f, 20.f);

	// ── 기본 맵 설정 (레벨마다 BP에서 설정) ──
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Default", meta = (DisplayName = "기본 맵 텍스처"))
	TObjectPtr<UTexture2D> DefaultMapTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Default", meta = (DisplayName = "Map MinX (좌상 X)"))
	float DefaultMapMinX = -28543.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Default", meta = (DisplayName = "Map MaxX (우하 X)"))
	float DefaultMapMaxX = 8600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Default", meta = (DisplayName = "Map MinY (우하 Y)"))
	float DefaultMapMinY = -10200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Default", meta = (DisplayName = "Map MaxY (좌상 Y)"))
	float DefaultMapMaxY = 18000.f;

	// 존 목록 — BP 디테일에서 추가/수정
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Zones", meta = (DisplayName = "존 목록"))
	TArray<FMinimapZone> Zones;

protected:

	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UImage> MapImage;

	// Runtime-created player icon. Configure textures/sizes through BP variables.
	UPROPERTY()
	TObjectPtr<class UImage> PlayerIcon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UCanvasPanel> IconCanvas;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class URetainerBox> MapRetainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<class UImage> BorderImage;

private:
	// ── 현재 활성 경계값 (존 전환 시 갱신) ──
	float CurMapMinX = 0.f;
	float CurMapMaxX = 0.f;
	float CurMapMinY = 0.f;
	float CurMapMaxY = 0.f;

	// 현재 활성 존 인덱스 (-1 = 기본 맵)
	int32 CurrentZoneIndex = -1;

	// NativeConstruct 시점의 MapImage 브러시 (기본 맵 복원용)
	FSlateBrush DefaultMapBrush;

	FVector  PlayerPos = FVector::ZeroVector;
	float    PlayerYaw = 0.f;

	void UpdateMapImage();
	void UpdatePlayerIcon();
	void UpdateZone();          // 플레이어 위치에 따라 존 전환
	void ApplyZone(int32 ZoneIndex);  // 존 적용 (텍스처 + 경계값 교체)
	void SetupBorderAndMask();
	bool IsIconInMinimapBounds(FVector2D IconPos);
	FVector2D WorldToMinimap(FVector TargetWorldPos);

	struct FMapMarkerEntry
	{
		TWeakObjectPtr<AActor> Actor;
		TObjectPtr<class UImage> Icon = nullptr;
	};

	void RefreshMapMarkers();
	void RebuildMapMarkerEntries();
	void UpdateMapMarkerEntry(FMapMarkerEntry& MarkerEntry);

	TArray<FMapMarkerEntry> MapMarkerEntries;

	// ── 동료 마커 ──
	void RebuildTeammateMarkers();
	void RefreshTeammateMarkers();

	TArray<FMapMarkerEntry> TeammateEntries;

	float MarkerRefreshInterval = 1.0f;
	float MarkerRefreshElapsed = 0.0f;
};
