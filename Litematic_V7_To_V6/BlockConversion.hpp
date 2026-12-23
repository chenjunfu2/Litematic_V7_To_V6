#pragma once

#include "BaseConversion.hpp"
#include "BlockMappings.hpp"

void ProcessBlock(NBT_Type::Compound &cpdV7BlockData, NBT_Type::Compound &cpdV6BlockData, const NBT_Type::Int iV7McDataVersion)
{
	//目前，仅有name-name映射，没有方块state的相关处理，暂时不使用复杂方案，仅对name进行映射，有需要后续再改
	

	NBT_Type::String *pBlockName = NULL;
	if (iV7McDataVersion >= MC_26_3_MINECRAFT_DATA_VERSION)
	{
		//尝试新版id
		NBT_Node *pTmp = TryRenameMove<NBT_TAG::String>(cpdV7BlockData, MU8STRV("id"), cpdV6BlockData, MU8STR("Name"));
		if (pTmp == NULL)//失败再次尝试旧版id
		{
			pTmp = TryMove<NBT_TAG::String>(cpdV7BlockData, cpdV6BlockData, MU8STR("Name"));
		}

		//如果找到了，那么赋值一下给方块映射
		if (pTmp != NULL)
		{
			pBlockName = &pTmp->GetString();
		}

		//对于prop也这样做
		if (TryRenameMove<NBT_TAG::Compound>(cpdV7BlockData, MU8STRV("properties"), cpdV6BlockData, MU8STRV("Properties")) == NULL)
		{
			(void)TryMove<NBT_TAG::Compound>(cpdV7BlockData, cpdV6BlockData, MU8STRV("Properties"));
		}
	}
	else
	{
		//26.3以前则全部转移并直接从中查找
		cpdV6BlockData = std::move(cpdV7BlockData);
		pBlockName = cpdV6BlockData.HasString(MU8STR("Name"));
	}

	//找到了则映射
	if (pBlockName != NULL)
	{
		(void)BlockNameMap(*pBlockName, *pBlockName, iV7McDataVersion);//直接映射并替换，如果失败不会进行替换
	}
}

