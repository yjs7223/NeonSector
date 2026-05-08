// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Animation/WidgetAnimation.h"
#include "Rendering/DrawElements.h"
#include "NUI_CrossHairWidget.generated.h"

UENUM(BlueprintType)
enum class ECrosshairState : uint8
{
    Idle    UMETA(DisplayName = "Idle"),
    Walk    UMETA(DisplayName = "Walk"),
    Sprint  UMETA(DisplayName = "Sprint"),
    ADS     UMETA(DisplayName = "ADS"),
};

UCLASS()
class NEONUI_API UNUI_CrossHairWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Crosshair")
    void SetCrosshairState(ECrosshairState NewState);

    UFUNCTION(BlueprintCallable, Category = "Crosshair")
    void AddShootKick(float KickAmount);

    // 외부에서 크로스헤어 기준 위치(화면 중앙 등)를 설정할 때 사용
    // 킥 오프셋은 이 위치에 누적되어 적용됨
    UFUNCTION(BlueprintCallable, Category = "Crosshair")
    void SetCrosshairPosition(FVector2D NewPos);

    UFUNCTION(BlueprintCallable, Category = "Crosshair")
    ECrosshairState GetCrosshairState() const { return CurrentState; }

    // ── 재장전 링 ────────────────────────────────────────────
    // NUI_HUDWidget이 OnReloadProgress 콜백을 받으면 이 함수를 호출
    // Progress: 0.0(시작) ~ 1.0(완료)
    // 1.0이 되면 0.3초 후 링이 자동으로 숨겨짐
    UFUNCTION(BlueprintCallable, Category = "Crosshair")
    void SetReloadProgress(float Progress);

    UFUNCTION(BlueprintCallable, Category = "Crosshair")
    void SetGunSpread(float SpreadPixels);

    // 발사 중 여부 — true면 킥 복귀 차단
    UFUNCTION(BlueprintCallable, Category = "Crosshair")
    void SetIsFiring(bool bFiring);

protected:
    virtual void NativeConstruct() override;

    // NativePaint: 매 프레임 재장전 링을 Slate로 직접 그림
    virtual int32 NativePaint(
        const FPaintArgs& Args,
        const FGeometry& AllottedGeometry,
        const FSlateRect& MyCullingRect,
        FSlateWindowElementList& OutDrawElements,
        int32 LayerId,
        const FWidgetStyle& InWidgetStyle,
        bool bParentEnabled) const override;

    // ── BindWidget : 노말 크로스헤어 ──
    UPROPERTY(meta = (BindWidget))
    class UImage* Img_Up;

    UPROPERTY(meta = (BindWidget))
    class UImage* Img_Down;

    UPROPERTY(meta = (BindWidget))
    class UImage* Img_Left;

    UPROPERTY(meta = (BindWidget))
    class UImage* Img_Right;



    // ── WBP 기준 위치/크기 ──
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Layout")
    FVector2D NormalPos_Up = FVector2D(0.f, -20.f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Layout")
    FVector2D NormalPos_Down = FVector2D(0.f, 20.f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Layout")
    FVector2D NormalPos_Left = FVector2D(-20.f, 0.f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Layout")
    FVector2D NormalPos_Right = FVector2D(20.f, 0.f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Layout")
    FVector2D NormalSize_V = FVector2D(14.f, 25.f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Layout")
    FVector2D NormalSize_H = FVector2D(25.f, 14.f);

    // ADS 시 대각선 위치 (45도 방향으로 이동)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Layout")
    float ADSDiagOffset = 18.f;

    // ── 상태별 Spread ──
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Spread")
    float IdleSpread = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Spread")
    float WalkSpread = 6.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Spread")
    float SprintSpread = 16.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Spread")
    float ADSSpread = 0.f;

    // 일반 크로스헤어 기본 원 반지름
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Layout")
    float NormalCircleRadius = 20.f;

    // 조준 시 원 크기 배율 (0.5 = 일반의 절반)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Layout")
    float AdsCircleScale = 0.5f;

    // ── 상태별 색상 ──
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Color")
    FLinearColor IdleColor = FLinearColor::White;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Color")
    FLinearColor WalkColor = FLinearColor::White;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Color")
    FLinearColor SprintColor = FLinearColor(1.f, 0.6f, 0.1f, 1.f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Color")
    FLinearColor ADSColor = FLinearColor(0.4f, 1.f, 0.4f, 1.f);

    // ── 보간 ──
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Interp")
    float InterpSpeed = 12.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Interp")
    float ColorInterpSpeed = 8.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Interp")
    float UpdateInterval = 1.f / 60.f;

    // ── 반동 킥 파라미터 (BP 디테일에서 튜닝) ──
    // 수직 반동 복귀 속도 (높을수록 빠르게 돌아옴)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|Kick")
    float KickRecoverySpeed = 10.f;

    // ── 재장전 링 파라미터 ──
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|ReloadRing")
    float ReloadRingRadius = 36.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|ReloadRing")
    float ReloadRingThickness = 3.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|ReloadRing")
    FLinearColor ReloadRingColor = FLinearColor(0.25f, 0.72f, 1.f, 1.f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|ReloadRing")
    FLinearColor ReloadRingTrackColor = FLinearColor(0.25f, 0.72f, 1.f, 0.12f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|ReloadRing")
    FLinearColor ReloadRingCompleteColor = FLinearColor(0.6f, 0.95f, 1.f, 1.f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair|ReloadRing")
    int32 ReloadRingSegments = 48;

private:
    ECrosshairState CurrentState = ECrosshairState::Idle;

    float TargetSpread = 0.f;
    float CurrentSpread = 0.f;

    FLinearColor TargetColor = FLinearColor::White;
    FLinearColor CurrentColor = FLinearColor::White;

    static constexpr float StopTolerance = 0.05f;

    FTimerHandle SpreadTimerHandle;

    // ── 반동 킥 내부 상태 ──
    // BasePosition: SetCrosshairPosition으로 지정된 기준 위치 (킥 없을 때 돌아오는 곳)
    FVector2D BasePosition = FVector2D::ZeroVector;
    // TargetKickOffset: AddShootKick 호출마다 누적되는 목표 오프셋
    FVector2D TargetKickOffset = FVector2D::ZeroVector;
    // CurrentKickOffset: 실제 보간 중인 현재 오프셋
    FVector2D CurrentKickOffset = FVector2D::ZeroVector;

    // ── 재장전 링 내부 상태 ──
    float CurrentReloadProgress = -1.f;
    FTimerHandle ReloadHideTimerHandle;

    void UpdateSpreadTimer();
    void StartSpreadTimerIfNeeded();
    void StopSpreadTimer();

    void SetTargetSpread(float InSpread);
    void SetTargetColor(FLinearColor InColor);

    void ApplySlotTransform(class UImage* Img, FVector2D Pos, FVector2D Size);
    void ApplySpreadToSlots(float Spread);
    void ApplyColorToImages(FLinearColor Color);

    // 킥 오프셋을 위젯 슬롯 위치에 실제로 반영
    void ApplyKickToPosition();



    // 총기 퍼짐 전용 오프셋 (상태 Spread와 별도로 더해짐)
    float GunSpreadOffset = 0.f;

    // 발사 중 여부 — true면 TargetKickOffset이 Zero로 복귀하지 않음
    bool bIsFiring = false;
};