#include "System/NLoadingScreenWidgetBase.h"

void UNLoadingScreenWidgetBase::OpenWidget(ENLoadingScreenType InLoadingType)
{
    CurrentLoadingType = InLoadingType;
    SetVisibility(ESlateVisibility::Visible);
}

void UNLoadingScreenWidgetBase::CloseWidget()
{
    SetVisibility(ESlateVisibility::Collapsed);
}
