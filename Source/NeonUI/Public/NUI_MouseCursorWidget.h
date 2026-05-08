#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_MouseCursorWidget.generated.h"

class UImage;
class UTexture2D;

UCLASS()
class NEONUI_API UNUI_MouseCursorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

protected:
	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_Cursor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cursor")
	TObjectPtr<UTexture2D> NormalCursorImage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cursor")
	TObjectPtr<UTexture2D> PressedCursorImage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cursor")
	FVector2D CursorImageSize = FVector2D(32.f, 32.f);

private:
	bool bCachedPressed = false;

	void RefreshCursorImage(bool bPressed);
};
