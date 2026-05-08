// Fill out your copyright notice in the Description page of Project Settings.


#include "NItemDefinition.h"
#include "GameplayTagsManager.h"

#if WITH_EDITOR
void UNItemDefinition::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	ApplyPolicyAndAutoTags();
}
#endif
void UNItemDefinition::ApplyPolicyAndAutoTags()
{
	//이후 태그사용시 추가예정
	if (IsEquippable())
	{
		MaxStack = 1;
	}
	else if (IsStackable())
	{
		if (MaxStack <= 1)
		{
			MaxStack = 99;
		}
	}
	else
	{
		MaxStack = 1;
	}

}
