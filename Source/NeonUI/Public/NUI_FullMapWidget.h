#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Texture2D.h"
#include "NUI_FullMapWidget.generated.h"

class AActor;
class APlayerState;
class UProgressBar;
class UTextBlock;

UCLASS()
class NEONUI_API UNUI_FullMapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 매 틱 or 맵 열릴 때 플레이어 위치/방향 갱신
	UFUNCTION(BlueprintCallable)
	void SetPlayerData(FVector InPlayerPos, float InPlayerYaw);

	UFUNCTION(BlueprintCallable)
	void SetMapTexture(UTexture2D* InTexture);

	UFUNCTION(BlueprintCallable)
	void SetPlayerIconOpacity(float InOpacity);

	UFUNCTION(BlueprintCallable)
	void SetHideoutMode(bool bInHideoutMode);

	// MapDisplayW/H 변경 후 레이아웃 재적용 (HUD에서 호출)
	UFUNCTION(BlueprintCallable)
	void RefreshLayout();

	// UI에 표시되는 맵 패널 가로 크기 (픽셀)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings")
	float MapDisplayW = 900.f;

	// UI에 표시되는 맵 패널 세로 크기 (픽셀)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings")
	float MapDisplayH = 1200.f;

	// 현재 줌 레벨 (1.0 = 기본, 값이 클수록 확대)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings")
	float ZoomLevel = 1.0f;

	// 줌 최소값 (가장 축소 = 맵 전체 보기)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings")
	float ZoomMin = 1.0f;

	// 줌 최대값 (가장 확대)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings")
	float ZoomMax = 8.0f;

	// 마우스 휠 한 칸당 줌 변화량
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings")
	float ZoomStep = 0.5f;

	// 맵 이미지 원본 텍스처 해상도 (픽셀)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings")
	FVector2D MapTextureSize = FVector2D(1592.f, 2032.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings")
	TObjectPtr<UTexture2D> DefaultMapTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings")
	TObjectPtr<UTexture2D> HideoutMapTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Markers")
	TObjectPtr<UTexture2D> ExtractMarkerTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Markers")
	TObjectPtr<UTexture2D> BossMarkerTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Markers")
	FVector2D MarkerIconSize = FVector2D(28.f, 28.f);

	// 동료 플레이어 아이콘 텍스처 (없으면 노란색으로 표시)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Markers")
	TObjectPtr<UTexture2D> TeammateMarkerTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Markers")
	FVector2D TeammateIconSize = FVector2D(32.f, 32.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Player")
	TObjectPtr<UTexture2D> PlayerMarkerTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Player")
	TObjectPtr<UTexture2D> DeadPlayerMarkerTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Player")
	FVector2D PlayerIconSize = FVector2D(48.f, 48.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Player")
	FVector2D DeadPlayerIconSize = FVector2D(48.f, 48.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Markers")
	TObjectPtr<UTexture2D> DeadTeammateMarkerTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Markers")
	FVector2D DeadTeammateIconSize = FVector2D(32.f, 32.f);

	// ── 맵 월드 좌표 범위 (미니맵 기본값과 동일하게 맞춤) ──
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings", meta = (DisplayName = "Map MinX (좌상 X)"))
	float MapMinX = -28543.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings", meta = (DisplayName = "Map MaxX (우하 X)"))
	float MapMaxX = 8600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings", meta = (DisplayName = "Map MinY (우하 Y)"))
	float MapMinY = -10200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FullMap|Settings", meta = (DisplayName = "Map MaxY (좌상 Y)"))
	float MapMaxY = 18000.f;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// 마우스 휠로 줌 조절
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// 좌클릭 드래그 시작
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// 좌클릭 드래그 종료
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// 마우스 이동 (드래그 처리)
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// 맵 배경 이미지 (BindWidget — UMG에서 이름 맞춰야 함)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UImage> MapImage;

	// Runtime-created player icon. Configure textures/sizes through BP variables.
	UPROPERTY()
	TObjectPtr<class UImage> PlayerIcon;

	// MapImage and runtime marker icons are placed on this canvas.
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UCanvasPanel> IconCanvas;

	// 줌 배율 텍스트 (BindWidgetOptional — UMG에서 이름 "ZoomLabelText" 맞춰야 함)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ZoomLabelText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AlivePlayersText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RaidTimeText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CurrentLocationText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MapName;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Mapsubname;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SquadNameText_0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SquadNameText_1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SquadHPText_0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SquadHPText_1;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> SquadHPBar_0;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> SquadHPBar_1;

private:
	// 현재 플레이어 월드 좌표
	FVector PlayerPos = FVector::ZeroVector;

	// 현재 플레이어 Yaw 회전값 (도)
	float PlayerYaw = 0.f;

	// ── 드래그 상태 ──
	bool bIsDragging = false;
	FVector2D DragStartMousePos = FVector2D::ZeroVector;
	FVector2D DragStartMapOffset = FVector2D::ZeroVector;

	// ── 맵 뷰 상태 ──
	FVector2D MapOffset = FVector2D::ZeroVector;

	// 줌/오프셋에 맞게 MapImage 크기·위치 재계산 후 적용
	void UpdateMapTransform();

	// PlayerIcon 위치·회전 갱신
	void UpdatePlayerIcon();

	// 줌 배율 텍스트 갱신
	void UpdateZoomLabel();

	void UpdateInfoBindings();
	void UpdateMapTitleText();
	void UpdateAlivePlayersText();
	void UpdateRaidTimeText();
	void UpdateCurrentLocationText();
	void UpdateSquadInfo(const TArray<AActor*>& PlayerActors);
	void SetSquadSlot(int32 SlotIndex, const class APlayerState* PlayerState, const class APlayerCharacter* PlayerActor);
	void ClearSquadSlot(int32 SlotIndex);
	static FText FormatRaidTime(float RemainingSeconds);

	// 현재 줌 배율로 맵 이미지 크기 계산
	FVector2D GetScaledMapSize() const;

	// 오프셋이 맵 밖으로 나가지 않도록 클램프
	FVector2D ClampMapOffset(FVector2D InOffset, FVector2D InScaledSize) const;

	struct FMapMarkerEntry
	{
		TWeakObjectPtr<AActor> Actor;
		TWeakObjectPtr<APlayerState> PlayerState;
		TObjectPtr<class UImage> Icon = nullptr;
	};

	void RefreshMapMarkers();
	void RebuildMapMarkerEntries();
	void UpdateMapMarkerEntry(FMapMarkerEntry& MarkerEntry);
	void CollapseMapMarkerEntries();
	FVector2D WorldToFullMap(const FVector& WorldPos) const;

	TArray<FMapMarkerEntry> MapMarkerEntries;

	// ── 동료 마커 ──
	void RebuildTeammateMarkers();
	void RefreshTeammateMarkers();
	void CollapseTeammateMarkers();

	TArray<FMapMarkerEntry> TeammateEntries;

	bool bHideoutMode = false;

	float MarkerRefreshInterval = 1.0f;
	float MarkerRefreshElapsed = 0.0f;
};
