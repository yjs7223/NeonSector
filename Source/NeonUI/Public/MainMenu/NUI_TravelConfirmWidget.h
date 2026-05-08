#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "NUI_TravelConfirmWidget.generated.h"

UCLASS()
class NEONUI_API UNUI_TravelConfirmWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Confirm;

private:
	UFUNCTION()
	void OnConfirmClicked();
};
