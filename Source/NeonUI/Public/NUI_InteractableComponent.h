#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NUI_InteractableComponent.generated.h"

class UBoxComponent;
class UNUI_InteractWidget;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NEONUI_API UNUI_InteractableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNUI_InteractableComponent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ���� �����Ϳ��� ���� ����������������������������������������������������������������������������������
	// ��) "����", "�����ϱ�"
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interact")
	FString ActionName;

	// ��) "���� ����", "ö��"
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interact")
	FString ObjectName;

	// WBP���� ���� ���� Ŭ���� �Ҵ�
	UPROPERTY(EditAnywhere, Category = "Interact")
	TSubclassOf<UNUI_InteractWidget> InteractWidgetClass;

public:
	// ���� �ܺ�(Door / Crate BP)���� ȣ�� ��������������������������������������������������

	UFUNCTION(BlueprintCallable, Category = "Interact")
	void SetInteractText(const FString& NewAction, const FString& NewObject);

	UFUNCTION(BlueprintCallable, Category = "Interact")
	void ForceHide();

private:
	// ���� Overlap ���� ����������������������������������������������������������������������������������������
	UPROPERTY()
	TObjectPtr<UBoxComponent> InteractBox;

	UFUNCTION()
	void OnBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// ���� ���� �ν��Ͻ� ����������������������������������������������������������������������������������������
	UPROPERTY()
	TObjectPtr<UNUI_InteractWidget> InteractWidget;

	void CreateInteractWidget();
};