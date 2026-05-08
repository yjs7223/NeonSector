#include "System/ItemManagementSubsystem.h"

#include "System/InventoryRuleSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

void UItemManagementSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

EItemMoveResult UItemManagementSubsystem::MoveItem(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest, int32 p_Quantity)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return EItemMoveResult::UnknownError;
	}

	UGameInstance* GI = World->GetGameInstance();
	if (!GI)
	{
		return EItemMoveResult::UnknownError;
	}

	UInventoryRuleSubsystem* RuleSys = GI->GetSubsystem<UInventoryRuleSubsystem>();
	if (!RuleSys)
	{
		return EItemMoveResult::UnknownError;
	}

	return RuleSys->MoveItem(p_Src, p_Dest, p_Quantity);
}

EItemMoveResult UItemManagementSubsystem::EquipItem(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest, int32 p_Quantity)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return EItemMoveResult::UnknownError;
	}

	UGameInstance* GI = World->GetGameInstance();
	if (!GI)
	{
		return EItemMoveResult::UnknownError;
	}

	UInventoryRuleSubsystem* RuleSys = GI->GetSubsystem<UInventoryRuleSubsystem>();
	if (!RuleSys)
	{
		return EItemMoveResult::UnknownError;
	}

	return RuleSys->EquipItem(p_Src, p_Dest, p_Quantity);
}

EItemMoveResult UItemManagementSubsystem::UnEquipItem(const FItemMoveRequest& p_Src, const FItemMoveRequest& p_Dest, int32 p_Quantity)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return EItemMoveResult::UnknownError;
	}

	UGameInstance* GI = World->GetGameInstance();
	if (!GI)
	{
		return EItemMoveResult::UnknownError;
	}

	UInventoryRuleSubsystem* RuleSys = GI->GetSubsystem<UInventoryRuleSubsystem>();
	if (!RuleSys)
	{
		return EItemMoveResult::UnknownError;
	}

	return RuleSys->UnEquipItem(p_Src, p_Dest, p_Quantity);
}

void UItemManagementSubsystem::PrintLogMoveResult(EItemMoveResult p_result)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UGameInstance* GI = World->GetGameInstance();
	if (!GI)
	{
		return;
	}

	UInventoryRuleSubsystem* RuleSys = GI->GetSubsystem<UInventoryRuleSubsystem>();
	if (!RuleSys)
	{
		return;
	}

	RuleSys->PrintLogMoveResult(p_result);
}