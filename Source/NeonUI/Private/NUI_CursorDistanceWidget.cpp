#include "NUI_CursorDistanceWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

void UNUI_CursorDistanceWidget::NativeTick(const FGeometry & MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // 위젯이 숨겨져 있으면 레이캐스트 스킵
    if (GetVisibility() != ESlateVisibility::Visible) return;

    UpdateDistance_UIOnly();
}

void UNUI_CursorDistanceWidget::UpdateDistance_UIOnly()
{
    if (!Txt_Distance) return;

    APlayerController* PC = GetOwningPlayer();
    if (!PC) return;

    // 커서 아래 월드 오브젝트까지 레이캐스트
    FHitResult Hit;
    if (!PC->GetHitResultUnderCursor(ECC_Visibility, false, Hit) || !Hit.bBlockingHit)
    {
        // 히트 없으면 거리 표시 초기화
        Txt_Distance->SetText(FText::FromString(TEXT("-- m")));
        SetDistanceVisualState(false);
        return;
    }

    APawn* Pawn = PC->GetPawn();
    if (!Pawn) return;

    // 플레이어 발 위치 기준 2D 수평 거리 계산
    const float DistCm2D = FVector::Dist2D(Pawn->GetActorLocation(), Hit.ImpactPoint);
    SetDistance(DistCm2D);
}

void UNUI_CursorDistanceWidget::SetDistance(float InDistance)
{
    if (!Txt_Distance) return;

    // cm → m 변환 후 텍스트 출력
    Txt_Distance->SetText(
        FText::FromString(FString::Printf(TEXT("%.1f m"), InDistance / 100.f)));
    SetDistanceVisualState(InDistance > MaxRange);
}

void UNUI_CursorDistanceWidget::SetDistanceVisualState(bool bOutOfRange)
{
    if (Txt_Distance)
    {
        Txt_Distance->SetColorAndOpacity(FSlateColor(bOutOfRange ? ColorOutOfRange : ColorInRange));
    }

    if (Img_Distance && (bCachedOutOfRange != bOutOfRange || !Img_Distance->GetBrush().GetResourceObject()))
    {
        if (UTexture2D* TargetImage = bOutOfRange ? ImageOutOfRange.Get() : ImageInRange.Get())
        {
            Img_Distance->SetBrushFromTexture(TargetImage, true);
        }
    }

    if (Img_Distance)
    {
        Img_Distance->SetBrushSize(ImageSize);
    }

    bCachedOutOfRange = bOutOfRange;
}
