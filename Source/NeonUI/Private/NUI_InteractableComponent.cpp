#include "NUI_InteractableComponent.h"

#include "NUI_InteractWidget.h"
#include "Components/BoxComponent.h"
#include "Blueprint/UserWidget.h"
#include "PlayerCharacter.h"

// ����������������������������������������������������������������������������������������������������������������������������������
UNUI_InteractableComponent::UNUI_InteractableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// ����������������������������������������������������������������������������������������������������������������������������������
void UNUI_InteractableComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() == NM_DedicatedServer)
		return;

	// ���ʿ��� BoxComponent �ڵ� Ž�� �� Overlap ���ε�
	InteractBox = GetOwner()->FindComponentByClass<UBoxComponent>();
	if (InteractBox)
	{
		InteractBox->OnComponentBeginOverlap.AddDynamic(this, &UNUI_InteractableComponent::OnBeginOverlap);
		InteractBox->OnComponentEndOverlap.AddDynamic(this, &UNUI_InteractableComponent::OnEndOverlap);
	}
	else
	{
		return;
	}

	CreateInteractWidget();
}

// ����������������������������������������������������������������������������������������������������������������������������������
void UNUI_InteractableComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (InteractWidget)
	{
		InteractWidget->RemoveFromParent();
		InteractWidget = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

// ����������������������������������������������������������������������������������������������������������������������������������
void UNUI_InteractableComponent::CreateInteractWidget()
{
	if (!InteractWidgetClass)
	{
		return;
	}

	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}

	InteractWidget = CreateWidget<UNUI_InteractWidget>(PC, InteractWidgetClass);
	if (InteractWidget)
	{
		InteractWidget->AddToViewport();
		InteractWidget->HideInteract();
	}
}

// ����������������������������������������������������������������������������������������������������������������������������������
void UNUI_InteractableComponent::OnBeginOverlap(
	UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (!Player || !Player->IsLocallyControlled())
		return;

	if (InteractWidget)
		InteractWidget->ShowInteract(ActionName, ObjectName);
}

// ����������������������������������������������������������������������������������������������������������������������������������
void UNUI_InteractableComponent::OnEndOverlap(
	UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (!Player || !Player->IsLocallyControlled())
		return;

	if (InteractWidget)
		InteractWidget->HideInteract();
}

// ����������������������������������������������������������������������������������������������������������������������������������
void UNUI_InteractableComponent::SetInteractText(
	const FString& NewAction, const FString& NewObject)
{
	ActionName = NewAction;
	ObjectName = NewObject;
}

void UNUI_InteractableComponent::ForceHide()
{
	if (InteractWidget)
		InteractWidget->HideInteract();
}
