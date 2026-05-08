#include "NUI_BulletCountWidget.h"
#include "Components/TextBlock.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Blueprint/UserWidget.h"
#include "Animation/WidgetAnimation.h"

void UNUI_BulletCountWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 텍스트는 0/0으로 초기화
	if (TxtCurAmmo)
		TxtCurAmmo->SetText(FText::FromString(TEXT("00")));
	if (TxtMaxAmmo)
		TxtMaxAmmo->SetText(FText::FromString(TEXT("/ 0")));
	if (TxtWeaponName)
		TxtWeaponName->SetText(FText::FromString(TEXT(" ")));

	// 도트는 라이플 기준 30개 더미 생성 → 레이아웃 크기 확보
	// 오파시티 0으로 숨겨두고 총 장착 시 오파시티 1로 전환
	CurrentWeaponType = EWeaponType::Rifle;
	CachedMax = -1;
	UpdateBulletDots(0, 30);

	if (BulletDotsBox)
		BulletDotsBox->SetRenderOpacity(0.f);

	CurrentWeaponType = EWeaponType::None;
	CachedMax = 0;
	SetVisibility(ESlateVisibility::Collapsed);
}

void UNUI_BulletCountWidget::SetWeaponType(EWeaponType InWeaponType)
{
	CurrentWeaponType = InWeaponType;

	const bool bEquipped = (InWeaponType != EWeaponType::None);
	const bool bUseDots = bEquipped && InWeaponType != EWeaponType::Grenade;

	// 무기 이름 텍스트 갱신
	if (TxtWeaponName)
	{
		FString Name;
		switch (InWeaponType)
		{
		case EWeaponType::Rifle:  Name = TEXT("RIFLE");  break;
		case EWeaponType::Pistol: Name = TEXT("PISTOL"); break;
		case EWeaponType::Shotgun: Name = TEXT("SHOTGUN"); break;
		case EWeaponType::Sniper:  Name = TEXT("SNIPER");  break;
		case EWeaponType::Grenade: Name = TEXT("GRENADE"); break;
		default:                  Name = TEXT("------");  break;
		}
		TxtWeaponName->SetText(FText::FromString(Name));
	}

	if (BulletDotsBox)
		BulletDotsBox->SetRenderOpacity(bEquipped ? 1.f : 0.f);

	SetVisibility(bEquipped ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);

	// 무기 바뀌면 도트 강제 재생성
	CachedMax = -1;
}

void UNUI_BulletCountWidget::SetAmmo(int32 CurrentAmmo, int32 MaxAmmo, int32 ClipMaxAmmo)
{
	// 현재 탄약 텍스트
	if (TxtCurAmmo)
	{
		TxtCurAmmo->SetText(FText::FromString(FString::Printf(TEXT("%02d"), CurrentAmmo)));
	}

	// 최대 탄약 텍스트
	if (TxtMaxAmmo)
	{
		TxtMaxAmmo->SetText(FText::FromString(FString::Printf(TEXT("/ %d"), MaxAmmo)));
	}

	// MaxAmmo가 0이면 도트 재생성 스킵 (NativeConstruct 더미 보존)
	const int32 DotMaxAmmo = ClipMaxAmmo > 0 ? ClipMaxAmmo : MaxAmmo;

	if (DotMaxAmmo > 0)
	{
		if (DotMaxAmmo != CachedMax)
			CachedMax = DotMaxAmmo;

		if (CurrentWeaponType == EWeaponType::Grenade)
			UpdateGrenadeDots(CurrentAmmo, DotMaxAmmo);
		else
			UpdateBulletDots(CurrentAmmo, DotMaxAmmo);
	}

	float Ratio = DotMaxAmmo > 0 ? (float)CurrentAmmo / (float)DotMaxAmmo : 0.f;
	UpdateColor(Ratio);
}

TSubclassOf<UUserWidget> UNUI_BulletCountWidget::GetDotClass() const
{
	switch (CurrentWeaponType)
	{
	case EWeaponType::Rifle:   return BulletDotRifleClass;
	case EWeaponType::Pistol:  return BulletDotPistolClass;
	case EWeaponType::Shotgun: return BulletDotShotgunClass ? BulletDotShotgunClass : BulletDotRifleClass;
	case EWeaponType::Sniper:  return BulletDotSniperClass ? BulletDotSniperClass : BulletDotRifleClass;
	default:                   return BulletDotRifleClass;
	}
}

void UNUI_BulletCountWidget::UpdateGrenadeDots(int32 CurrentAmmo, int32 MaxAmmo)
{
	if (!BulletDotsBox || !BulletDotGrenadeClass) return;

	BulletDotsBox->ClearChildren();

	int32 Show = FMath::Clamp(MaxAmmo, 0, 10);
	int32 Filled = FMath::Clamp(CurrentAmmo, 0, Show);

	FLinearColor FilledColor = FLinearColor(0.83f, 0.78f, 0.60f, 1.f);
	FLinearColor EmptyColor  = FLinearColor(1.f, 1.f, 1.f, 0.08f);

	for (int32 i = 0; i < Show; i++)
	{
		UUserWidget* DotWidget = CreateWidget<UUserWidget>(GetOwningPlayer(), BulletDotGrenadeClass);
		if (!DotWidget) continue;

		DotWidget->SetColorAndOpacity(i < Filled ? FilledColor : EmptyColor);

		UHorizontalBoxSlot* HBoxSlot = BulletDotsBox->AddChildToHorizontalBox(DotWidget);
		if (HBoxSlot)
		{
			FSlateChildSize SlotSize;
			SlotSize.SizeRule = ESlateSizeRule::Automatic;
			HBoxSlot->SetSize(SlotSize);
			HBoxSlot->SetPadding(FMargin(2.f, 0.f, 0.f, 0.f));
		}
	}
}

void UNUI_BulletCountWidget::UpdateBulletDots(int32 CurrentAmmo, int32 MaxAmmo)
{
	if (!BulletDotsBox) return;

	TSubclassOf<UUserWidget> DotClass = GetDotClass();
	if (!DotClass) return;

	BulletDotsBox->ClearChildren();

	int32 Show = FMath::Clamp(MaxAmmo, 0, 30);
	float Ratio = MaxAmmo > 0 ? (float)CurrentAmmo / (float)MaxAmmo : 0.f;
	int32 Filled = FMath::Clamp(CurrentAmmo, 0, Show);

	// 채워진 도트 색상 (무기 타입별로 색조 약간 다르게)
	FLinearColor FilledColor;
	if (Ratio <= 0.25f)
		FilledColor = FLinearColor(1.f, 0.27f, 0.27f, 1.f);         // 빨강
	else if (Ratio <= 0.5f)
		FilledColor = FLinearColor(1.f, 0.67f, 0.27f, 1.f);         // 주황
	else if (CurrentWeaponType == EWeaponType::Pistol)
		FilledColor = FLinearColor(0.75f, 0.72f, 0.50f, 1.f);       // 권총 - 약간 밝은 황동
	else
		FilledColor = FLinearColor(0.83f, 0.78f, 0.60f, 1.f);       // 라이플 - 황동

	FLinearColor EmptyColor = FLinearColor(1.f, 1.f, 1.f, 0.08f);

	// 역순으로 추가 → 오른쪽이 1번탄, 탄 소모 시 오른쪽부터 사라지며 왼쪽으로 확장
	for (int32 i = Show - 1; i >= 0; i--)
	{
		UUserWidget* DotWidget = CreateWidget<UUserWidget>(GetOwningPlayer(), DotClass);
		if (!DotWidget) continue;

		DotWidget->SetColorAndOpacity(i < Filled ? FilledColor : EmptyColor);

		UHorizontalBoxSlot* HBoxSlot = BulletDotsBox->AddChildToHorizontalBox(DotWidget);
		if (HBoxSlot)
		{
			FSlateChildSize SlotSize;
			SlotSize.SizeRule = ESlateSizeRule::Automatic;
			HBoxSlot->SetSize(SlotSize);

			FMargin DotPadding(2.f, 0.f, 0.f, 0.f);
			HBoxSlot->SetPadding(DotPadding);
		}
	}
}

void UNUI_BulletCountWidget::UpdateColor(float Ratio)
{
	EAmmoState NewState;
	// MaxAmmo가 0이면 무기 미장착 상태 — 깜빡임 없이 Normal 유지
	if (CachedMax <= 0)               NewState = EAmmoState::Normal;
	else if (Ratio <= 0.25f)          NewState = EAmmoState::Low;
	else if (Ratio <= 0.5f)           NewState = EAmmoState::Mid;
	else                              NewState = EAmmoState::Normal;

	if (NewState == CurrentState) return;
	CurrentState = NewState;

	FLinearColor CurColor;
	switch (CurrentState)
	{
	case EAmmoState::Low:  CurColor = FLinearColor(1.f, 0.27f, 0.27f, 1.f); break;
	case EAmmoState::Mid:  CurColor = FLinearColor(1.f, 0.67f, 0.27f, 1.f); break;
	default:               CurColor = FLinearColor::White;                   break;
	}

	if (TxtCurAmmo)
		TxtCurAmmo->SetColorAndOpacity(FSlateColor(CurColor));

	if (BlinkAnim)
	{
		if (CurrentState == EAmmoState::Low)
			PlayAnimation(BlinkAnim, 0.f, 0);
		else
			StopAnimation(BlinkAnim);
	}
}
