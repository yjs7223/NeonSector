// Fill out your copyright notice in the Description page of Project Settings.


#include "System/NItemMoveLibrary.h"
//#include "NInventoryComponent.h"
//#include "System/ItemManagementSubsystem.h"
//
//
//EItemMoveResult UNItemMoveLibrary::_MoveItem(FItemMoveRequest& p_Src, FItemMoveRequest& p_Dest, int32 Quantity)
//{
//	//소스 인벤 nullptr
//	if (!p_Src.InvenRef)
//	{
//		return EItemMoveResult::InvalidRequest;
//	}
//
//	//데스티네이션 인벤 nullptr
//	if (!p_Dest.InvenRef)
//	{
//		return EItemMoveResult::InvalidRequest;
//	}
//
//	//src index 체크
//	if (p_Src.Index < 0 && p_Src.Index >= p_Src.InvenRef->SlotCount)
//	{
//		return EItemMoveResult::InvalidSrcIndex;
//	}
//
//	//dest index 체크
//	if (p_Dest.Index < 0 && p_Dest.Index >= p_Dest.InvenRef->SlotCount)
//	{
//		return EItemMoveResult::InvalidDestIndex;
//	}
//
//	//소스 슬롯이 비었는지 체크(옮길 아이템이 없음)
//	if (p_Src.InvenRef->Slots[p_Src.Index].IsEmpty())
//	{
//		return EItemMoveResult::EmptySource;
//	}
//
//	//dest 슬롯이 장비칸일때 처리
//	if (p_Dest.InvenRef->bEquipmentRules)
//	{
//		int32 srcNum = static_cast<int32>(ENEquipType::Head);
//	}
//
//
//	//dest 슬롯이 비어있을때 처리
//	if(p_Dest.InvenRef->Slots[p_Dest.Index].IsEmpty())
//	{
//
//		//로그 추가예정
//
//		return EItemMoveResult::Success;
//	}
//
//	//dest 슬롯에 아이템 존재시
//	//if (p_srcRef->Slots[p_srcIndex].GetDefId() == p_destRef->Slots[p_destIndex].GetDefId())
//	//{
//	//	//같은아이템의 경우
//	//	//itemdifinition확인후 maxStack만큼 옮기고 옮긴양만큼 소스 quantity줄이기
//	//}
//	else
//	{
//		//다른 아이템의 경우
//		//스왑 처리
//		// 
//		//장비 슬롯 처리도 해야함
//	}
//	
//
//
//	return EItemMoveResult::UnknownError;
//}
//
//void UNItemMoveLibrary::_PrintLogMoveResult(EItemMoveResult p_result)
//{
//	switch (p_result)
//	{
//	case EItemMoveResult::None:
//		UE_LOG(LogTemp, Log, TEXT("[IMLibrary]PrintLogMoveResult: Result = None"));
//		break;
//	case EItemMoveResult::Success:
//		UE_LOG(LogTemp, Log, TEXT("[IMLibrary]PrintLogMoveResult: Result = Success"));
//		break;
//	case EItemMoveResult::InvalidRequest:
//		UE_LOG(LogTemp, Warning, TEXT("[IMLibrary]PrintLogMoveResult: Result = InvalidRequest"));
//		break;
//	case EItemMoveResult::EmptySource:
//		UE_LOG(LogTemp, Warning, TEXT("[IMLibrary]PrintLogMoveResult: Result = EmptySource"));
//		break;
//	case EItemMoveResult::InvalidSrcIndex:
//		UE_LOG(LogTemp, Warning, TEXT("[IMLibrary]PrintLogMoveResult: Result = InvalidSrcIndex"));
//		break;
//	case EItemMoveResult::InvalidDestIndex:
//		UE_LOG(LogTemp, Warning, TEXT("[IMLibrary]PrintLogMoveResult: Result = InvalidDestIndex"));
//		break;
//	case EItemMoveResult::DestFull:
//		UE_LOG(LogTemp, Warning, TEXT("[IMLibrary]PrintLogMoveResult: Result = DestFull"));
//		break;
//	case EItemMoveResult::EquipSlotMismatch:
//		UE_LOG(LogTemp, Warning, TEXT("[IMLibrary]PrintLogMoveResult: Result = EquipSlotMismatch"));
//		break;
//	case EItemMoveResult::UnknownError:
//		UE_LOG(LogTemp, Warning, TEXT("[IMLibrary]PrintLogMoveResult: Result = UnknownError"));
//		break;
//	default:
//		break;
//	}
//}
//
//ENEquipType UNItemMoveLibrary::_GetEquipTypeById(FName p_DefId)
//{
//	
//	/*UWorld* world = GetWorld();
//	if (!world) return;
//
//	UGameInstance* gi = world->GetGameInstance();
//	if (!gi) return;
//
//	UItemManagementSubsystem* ims = gi->GetSubsystem<UItemManagementSubsystem>();
//	if (!ims) return;
//
//	const UNItemDefinition* itemdef = ims->FindItemDefinition(p_DefId);
//	if (itemdef)
//	{
//		return itemdef->EquipSlotType;
//	}*/
//
//	return ENEquipType::None;
//}
