#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "NInteractable.h"
#include "NInteractableBase.generated.h"


class UBoxComponent;
class ANWorldItem;

UCLASS()
class PROJECT_N_API ANInteractableBase : public AActor, public INInteractable
{
	GENERATED_BODY()


public:
	ANInteractableBase();

protected:
	virtual void BeginPlay() override;

	//씬 컴포넌트
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> SceneRoot;

	//상호작용 박스
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> InteractBox;

	//외곽선 머티리얼
	UPROPERTY(EditDefaultsOnly, Category = "Outline")
	UMaterialInterface* OutlineMaterial;


	UPROPERTY()
	TArray<UMeshComponent*> CachedMeshes;

	UPROPERTY()
	TArray<UMaterialInstanceDynamic*> OutlineMIDs;

	// 상호작용 근접 여부
	UPROPERTY(VisibleAnywhere)
	bool bPlayerInRange = false;

	//상호작용이 가능한지 여부
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bCanInteract = true;


	// 외곽선 색 결정함(예를 들어 잠겨 있는 문은 빨강, 열수 있으면 초록) 
	virtual FLinearColor GetOutlineColor() const;

	// 외곽선 상태 업데이트
	void UpdateOutlineVisual();

	// 외곽선 색 변경
	void SetOutlineColor(FLinearColor Color);

	// 외곽선 굵기 설정
	void SetOutlineThickness(float Thickness);
public:

	// 상호작용 인터페이스
	virtual void Interact(ACharacter* Player) override;

	// 상호작용 가능한지 체크
	UFUNCTION(BlueprintCallable)
	bool CanInteract(ACharacter* Player) const;

	// 자식 클래스에서 오버라이드 - InteractWidget에 표시할 텍스트
	virtual FString GetInteractActionName() const { return TEXT("Interact"); }
	virtual FString GetInteractObjectName() const { return TEXT(""); }

	// 자식 클래스에서 오버라이드 - 잠김 여부 반환
	// Crate -> bLocked / Door -> bDoorLocked
	virtual bool IsLocked() const { return false; }

	// 자식 클래스에서 오버라이드 - 잠금 해제에 필요한 키 ID
	virtual FName GetRequiredKeyID() const { return NAME_None; }

	// Called every frame
	virtual void Tick(float DeltaTime) override;

protected:

	UFUNCTION()
	void OnBoxBegin(UPrimitiveComponent* Overlapped, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnBoxEnd(UPrimitiveComponent* Overlapped, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	//퀘스트 상호작용 ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName InteractId;

	//퀘스트 받기용 ID
	UPROPERTY(EditAnywhere, Category = "Quest")
	FName GiveQuestId;
};