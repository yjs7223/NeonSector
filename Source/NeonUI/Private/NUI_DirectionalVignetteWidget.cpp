#include "NUI_DirectionalVignetteWidget.h"
#include "Components/Image.h"
#include "TimerManager.h"
#include "Engine/Texture2D.h"

void UNUI_DirectionalVignetteWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 만료 플래그 초기화
    bExpired = false;
}

// ─────────────────────────────────────────
//  SetDirection
//  HUDWidget 틱에서 이미 계산된 스크린 각도를 받아 방향 텍스처 적용
//  Angle: Atan2(ScreenDir.Y, ScreenDir.X) 결과 (도 단위)
//         0=오른쪽(E), -90=위(N), 90=아래(S)
// ─────────────────────────────────────────
void UNUI_DirectionalVignetteWidget::SetDirection(float Angle)
{
    // 각도 → 8방향 인덱스 변환 후 텍스처 적용
    const int32 DirIndex = AngleToDirectionIndex(Angle);
    ApplyDirectionTexture(DirIndex);
}

// ─────────────────────────────────────────
//  SetDirectionFromLocations
//  월드 좌표로 직접 방향을 계산할 때 사용
//  공격자와 플레이어 위치의 XY 벡터로 방향을 판단
//  (탑다운 시점이므로 Z 높이는 무시)
// ─────────────────────────────────────────
void UNUI_DirectionalVignetteWidget::SetDirectionFromLocations(FVector ShotOrigin, FVector PlayerLocation)
{
    // 공격자 → 플레이어 방향 벡터 (XY 평면만 사용)
    FVector2D Dir = FVector2D(PlayerLocation.X - ShotOrigin.X,
        PlayerLocation.Y - ShotOrigin.Y);
    if (Dir.IsNearlyZero()) return;

    // 월드 XY를 스크린 각도로 변환 후 방향 적용
    const float Angle = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
    SetDirection(Angle);
}

// ─────────────────────────────────────────
//  AngleToDirectionIndex
//  스크린 각도(도)를 8방향 인덱스로 변환
//  각 방향은 45도 간격, 경계는 ±22.5도
//
//  인덱스 매핑:
//    0=N(-90)   1=NE(-45)  2=E(0)    3=SE(45)
//    4=S(90)    5=SW(135)  6=W(180)  7=NW(-135)
// ─────────────────────────────────────────
int32 UNUI_DirectionalVignetteWidget::AngleToDirectionIndex(float Angle) const
{
    // -180~180 범위를 0~360으로 정규화
    float NormAngle = FMath::Fmod(Angle + 360.f, 360.f);

    // E(0도) 기준에서 N(인덱스 0)이 되도록 90도 오프셋 적용
    // 22.5도 추가로 경계값 반올림 처리
    float Shifted = FMath::Fmod(NormAngle + 90.f + 22.5f, 360.f);
    int32 Index = FMath::FloorToInt(Shifted / 45.f) % 8;
    return Index;
}

// ─────────────────────────────────────────
//  ApplyDirectionTexture
//  인덱스에 해당하는 텍스처를 ArrowImage에 적용
//  DirectionTextures 배열이 비어있거나 해당 인덱스 없으면 무시
// ─────────────────────────────────────────
void UNUI_DirectionalVignetteWidget::ApplyDirectionTexture(int32 DirIndex)
{
    if (!ArrowImage) return;
    if (!DirectionTextures.IsValidIndex(DirIndex)) return;

    UTexture2D* Tex = DirectionTextures[DirIndex];
    if (!IsValid(Tex)) return;

    ArrowImage->SetBrushFromTexture(Tex, true);
}

// ─────────────────────────────────────────
//  StartLifeTimer
//  LifeTime 후 OnLifeExpired 호출
//  HUDWidget에서 위젯 생성 직후 호출
// ─────────────────────────────────────────
void UNUI_DirectionalVignetteWidget::StartLifeTimer(float LifeTime)
{
    bExpired = false;
    if (!GetWorld()) return;

    GetWorld()->GetTimerManager().SetTimer(
        LifeTimer,
        this,
        &UNUI_DirectionalVignetteWidget::OnLifeExpired,
        LifeTime,
        false  // 반복 없음 — 1회만 실행
    );
}

// 수명 만료 시 플래그 세팅 후 뷰포트에서 제거
void UNUI_DirectionalVignetteWidget::OnLifeExpired()
{
    bExpired = true;
    RemoveFromParent();
}