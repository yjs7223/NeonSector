#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Project_N/Data/WeaponDataAsset.h"  // EWeaponType
#include "NUI_BulletCountWidget.generated.h"

class UTextBlock;
class UHorizontalBox;
class UImage;

UCLASS()
class NEONUI_API UNUI_BulletCountWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

public:
	UFUNCTION(BlueprintCallable, Category = "Ammo")
	void SetAmmo(int32 CurrentAmmo, int32 MaxAmmo, int32 ClipMaxAmmo = -1);

	// 무기 교체 시 호출 — 도트 모양 + 무기 이름 변경
	UFUNCTION(BlueprintCallable, Category = "Ammo")
	void SetWeaponType(EWeaponType InWeaponType);

protected:
	// 현재 탄약 숫자
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TxtCurAmmo;

	// 최대 탄약 숫자 (/ 30)
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TxtMaxAmmo;

	// 무기 이름 (RIFLE / PISTOL)
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TxtWeaponName;

	// 총알/수류탄 도트를 담는 컨테이너
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> BulletDotsBox;

	// 수류탄 도트 위젯 클래스 (BP에서 지정)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo|Grenade")
	TSubclassOf<UUserWidget> BulletDotGrenadeClass;

	// 라이플용 총알 도트 위젯 클래스 (BP에서 지정)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo|Dot")
	TSubclassOf<UUserWidget> BulletDotRifleClass;

	// 권총용 총알 도트 위젯 클래스 (BP에서 지정)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo|Dot")
	TSubclassOf<UUserWidget> BulletDotPistolClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo|Dot")
	TSubclassOf<UUserWidget> BulletDotShotgunClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ammo|Dot")
	TSubclassOf<UUserWidget> BulletDotSniperClass;

	// 25% 이하 깜빡임 애니메이션
	UPROPERTY(BlueprintReadOnly, Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> BlinkAnim;

private:
	EWeaponType CurrentWeaponType = EWeaponType::None;
	int32 CachedMax = 0;

	enum class EAmmoState { Normal, Mid, Low };
	EAmmoState CurrentState = EAmmoState::Normal;

	void UpdateBulletDots(int32 CurrentAmmo, int32 MaxAmmo);
	void UpdateGrenadeDots(int32 CurrentAmmo, int32 MaxAmmo);
	void UpdateColor(float Ratio);

	// 현재 무기 타입에 맞는 도트 클래스 반환
	TSubclassOf<UUserWidget> GetDotClass() const;
};
