#include "NUI_MouseCursorWidget.h"

#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void UNUI_MouseCursorWidget::NativeConstruct()
{
	Super::NativeConstruct();

	bCachedPressed = false;
	RefreshCursorImage(false);
}

void UNUI_MouseCursorWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const APlayerController* PC = GetOwningPlayer();
	const bool bPressed = PC && PC->IsInputKeyDown(EKeys::LeftMouseButton);
	if (bPressed != bCachedPressed)
	{
		RefreshCursorImage(bPressed);
	}
}

void UNUI_MouseCursorWidget::RefreshCursorImage(bool bPressed)
{
	if (Img_Cursor)
	{
		if (UTexture2D* TargetImage = bPressed ? PressedCursorImage.Get() : NormalCursorImage.Get())
		{
			Img_Cursor->SetBrushFromTexture(TargetImage, true);
		}

		Img_Cursor->SetDesiredSizeOverride(CursorImageSize);
	}

	bCachedPressed = bPressed;
}
