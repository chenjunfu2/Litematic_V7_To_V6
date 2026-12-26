#pragma once

#include "BaseConversion.hpp"
#include "BlockConversion.hpp"
#include "ItemConversion.hpp"
#include "TileEntityConversion.hpp"
#include "EntityConversion.hpp"
#include "TextConversion.hpp"

bool ProcessRegion(NBT_Type::Compound &cpdV7RegionData, NBT_Type::Compound &cpdV6RegionData, const NBT_Type::Int iV7McDataVersion, std::string &strErrorMessage)
{
	//先转移不变数据，然后处理实体与方块实体
	//这两个必须有，否则失败
	if (!TryMove<NBT_TAG::Compound>(cpdV7RegionData, cpdV6RegionData, MU8STR("Position")))
	{
		strErrorMessage = "Position not found!\n";
		return false;
	}

	if (!TryMove<NBT_TAG::Compound>(cpdV7RegionData, cpdV6RegionData, MU8STR("Size")))
	{
		strErrorMessage = "Size not found!\n";
		return false;
	}

	//下面的可能没有，没有则跳过插入
	(void)TryMove<NBT_TAG::List>(cpdV7RegionData, cpdV6RegionData, MU8STR("PendingBlockTicks"));
	(void)TryMove<NBT_TAG::List>(cpdV7RegionData, cpdV6RegionData, MU8STR("PendingFluidTicks"));
	(void)TryMove<NBT_TAG::LongArray>(cpdV7RegionData, cpdV6RegionData, MU8STR("BlockStates"));

	//如果没有则跳过转换处理

	//方块调色板处理（方块可能有同名注册实体，根据转换映射注册表决定）
	do
	{
		auto *pBlockStatePalette = cpdV7RegionData.HasList(MU8STR("BlockStatePalette"));
		if (pBlockStatePalette == NULL)
		{
			break;
		}

		auto &listV6BlockStatePalette = cpdV6RegionData.PutList(MU8STR("BlockStatePalette"), {}).first->second.GetList();
		TryTransferList<NBT_TAG::ENUM_END, NBT_TAG::ENUM_END>(
			*pBlockStatePalette,
			listV6BlockStatePalette,
			[&](auto &nodeV7BlockState, auto &nodeV6BlockState, size_t i)
			{
				if (!ProcessBlock(nodeV7BlockState, nodeV6BlockState.SetCompound(), iV7McDataVersion))//失败必须fallback原样保留，方块调色板需要维持索引不变
				{
					nodeV6BlockState = std::move(nodeV7BlockState);//fallback
				}
				return true;
			}
		);
	} while (false);

	//实体处理（包含物品处理，备注：实体内可能包含物品，物品实体本身就算一种内部包含物品的实体，根据NBT标签的形式来看可以这么分类）
	do
	{
		auto *pEntities = cpdV7RegionData.HasList(MU8STR("Entities"));
		if (pEntities == NULL)
		{
			break;
		}

		auto &listV6EntityList = cpdV6RegionData.PutList(MU8STR("Entities"), {}).first->second.GetList();
		TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
			*pEntities,
			listV6EntityList,
			[&](auto &cpdV7Entity, auto &cpdV6Entity, size_t i)
			{
				ProcessEntity(cpdV7Entity, cpdV6Entity, iV7McDataVersion);
				return true;
			},
			KeepElement{}//fallback
		);
	} while (false);

	//方块实体处理（包含物品处理，备注：方块实体内可能包含物品）
	do
	{
		auto *pTileEntities = cpdV7RegionData.HasList(MU8STR("TileEntities"));
		if (pTileEntities == NULL)
		{
			break;
		}

		auto &listV6TileEntityList = cpdV6RegionData.PutList(MU8STR("TileEntities"), {}).first->second.GetList();
		TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
			*pTileEntities,
			listV6TileEntityList,
			[&](auto &cpdV7TileEntity, auto &cpdV6TileEntity, size_t i)
			{
				ProcessTileEntity(cpdV7TileEntity, cpdV6TileEntity, iV7McDataVersion);
				return true;
			},
			KeepElement{}//fallback
		);
	} while (false);


	return true;
}
