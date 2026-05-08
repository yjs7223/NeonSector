#include "MainMenu/NUI_LoadingWidget.h"

#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Math/UnrealMathUtility.h"

void UNUI_LoadingWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::Collapsed);
	ApplyLoadingScreenType(ENLoadingScreenType::Default);
	CurrentAngle = 0.f;
}

void UNUI_LoadingWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!Image_Spinner || !IsVisible())
	{
		return;
	}

	CurrentAngle += SpinSpeed * InDeltaTime;
	if (CurrentAngle >= 360.f)
	{
		CurrentAngle -= 360.f;
	}

	Image_Spinner->SetRenderTransformAngle(CurrentAngle);
}

void UNUI_LoadingWidget::OpenWidget(ENLoadingScreenType InLoadingType)
{
	Super::OpenWidget(InLoadingType);
	ApplyLoadingScreenType(InLoadingType);

	if (Image_Background)
	{
		Image_Background->SetVisibility(ESlateVisibility::Visible);
		Image_Background->SetRenderOpacity(1.f);
	}

	if (Image_Spinner)
	{
		Image_Spinner->SetVisibility(ESlateVisibility::Visible);
		Image_Spinner->SetRenderOpacity(1.f);
	}

	CurrentAngle = 0.f;
}

void UNUI_LoadingWidget::CloseWidget()
{
	Super::CloseWidget();
}

void UNUI_LoadingWidget::ApplyLoadingScreenType(ENLoadingScreenType InLoadingType)
{
	if (!Image_Background)
	{
		return;
	}

	UTexture2D* BackgroundTexture = ResolveBackgroundTexture(InLoadingType);

	if (BackgroundTexture)
	{
		Image_Background->SetBrushFromTexture(BackgroundTexture, true);
	}
}

UTexture2D* UNUI_LoadingWidget::ResolveBackgroundTexture(ENLoadingScreenType InLoadingType) const
{
	switch (InLoadingType)
	{
	case ENLoadingScreenType::MenuToHideout:
		if (Tex_MenuToHideout)
		{
			return Tex_MenuToHideout;
		}
		break;

	case ENLoadingScreenType::HideoutToRaid:
		if (Tex_HideoutToRaid && Tex_HideoutToRaid_Alt)
		{
			return FMath::RandBool() ? Tex_HideoutToRaid.Get() : Tex_HideoutToRaid_Alt.Get();
		}
		if (Tex_HideoutToRaid)
		{
			return Tex_HideoutToRaid;
		}
		if (Tex_HideoutToRaid_Alt)
		{
			return Tex_HideoutToRaid_Alt;
		}
		if (Tex_MenuToHideout)
		{
			return Tex_MenuToHideout;
		}
		break;

	case ENLoadingScreenType::RaidToHideout:
		if (Tex_RaidToHideout)
		{
			return Tex_RaidToHideout;
		}
		if (Tex_MenuToHideout)
		{
			return Tex_MenuToHideout;
		}
		if (Tex_HideoutToRaid)
		{
			return Tex_HideoutToRaid;
		}
		break;

	case ENLoadingScreenType::Default:
	default:
		break;
	}

	return Tex_Default;
}
