// =====================================================================
//  NUI_DirectionalVignetteWidget.h  ��  8���� �̹��� ���� ������� ��ü
//  ���� ������ ��°�� ��ü�ϼ���.
// =====================================================================
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NUI_DirectionalVignetteWidget.generated.h"


class UImage;

UCLASS()
class NEONUI_API UNUI_DirectionalVignetteWidget : public UUserWidget
{
    GENERATED_BODY()

public:

    virtual void NativeConstruct() override;

    // �ѱ� ���� ��ǥ�� �÷��̾� ���� ��ǥ�� �޾�
    // �� ���� ��ũ�� ������ ����� �� ���� ����� 8���� �̹����� ����
    void SetDirectionFromLocations(FVector ShotOrigin, FVector PlayerLocation);

    // �ܺ�(HUDWidget NativeTick)���� �̹� ������ ����� ��� ���� ������ ����
    // Angle: ��ũ�� ���� ���� (��), 0=������, -90=��, 90=�Ʒ�
    void SetDirection(float Angle);

    // ���� ���� Ÿ�̸� ����
    // LifeTime �� �� �ڵ����� RemoveFromParent ȣ��
    void StartLifeTimer(float LifeTime = 1.5f);

    // NativeTick �Ǵ� �ܺο��� ���� ���� ���θ� Ȯ���ϴ� �뵵
    bool IsExpired() const { return bExpired; }

protected:

    // Ÿ�̸� ���� �� ȣ�� �� bExpired = true, RemoveFromParent
    UFUNCTION()
    void OnLifeExpired();

    // ������ 8���� �ε���(0~7)�� ��ȯ
    // 0=N, 1=NE, 2=E, 3=SE, 4=S, 5=SW, 6=W, 7=NW
    int32 AngleToDirectionIndex(float Angle) const;

    // ���� �ε����� �ش��ϴ� �ؽ�ó�� ArrowImage�� ����
    void ApplyDirectionTexture(int32 DirIndex);

protected:

    // �������Ʈ���� ���ε��� �̹��� ���� (���� ��ũ �ؽ�ó�� ǥ��)
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UImage> ArrowImage;

    // 8���� �ؽ�ó �迭
    // �������Ʈ ������ �гο��� ������� �Ҵ�:
    // [0]=N  [1]=NE  [2]=E  [3]=SE  [4]=S  [5]=SW  [6]=W  [7]=NW
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DirectionArc|Textures")
    TArray<TObjectPtr<UTexture2D>> DirectionTextures;

    // ���� ���� Ÿ�̸� �ڵ�
    FTimerHandle LifeTimer;

    // ���� ���� �÷��� (HUDWidget�� �迭���� ���� ���� �Ǵܿ� ���)
    bool bExpired = false;
};