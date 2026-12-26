#pragma once

#include "BaseConversion.hpp"
#include "BlockMappings.hpp"

[[nodiscard]]
bool ProcessBlock(NBT_Node &nodeV7BlockData, NBT_Type::Compound &cpdV6BlockData, const NBT_Type::Int iV7McDataVersion)
{
	NBT_Type::String *pBlockName = NULL;
	do
	{
		if (iV7McDataVersion < MC_26_3_MINECRAFT_DATA_VERSION)
		{
			//老版必须是compound，否则失败
			if (!nodeV7BlockData.IsCompound())
			{
				return false;
			}

			auto &cpdV7BlockData = nodeV7BlockData.GetCompound();
			if(cpdV7BlockData.HasString(MU8STR("Name")) == NULL)
			{
				return false;//没id的滚木方块吗，有点意思
			}

			//26.3以前则全部转移并直接从中查找
			cpdV6BlockData = std::move(cpdV7BlockData);
			pBlockName = cpdV6BlockData.HasString(MU8STR("Name"));//总是非null
			break;
		}

		//新版block可能为纯字符串
		if (nodeV7BlockData.IsString())
		{
			pBlockName = cpdV6BlockData.PutString(MU8STR("Name"), std::move(nodeV7BlockData.GetString())).first->second.GetIfString();
			break;
		}
		else if (!nodeV7BlockData.IsCompound())
		{
			return false;//啥也不是
		}

		//now is compound
		auto &cpdV7BlockData = nodeV7BlockData.GetCompound();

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
		else
		{
			return false;//没id的滚木方块吗，有点意思
		}

		//对于prop也这样做
		if (TryRenameMove<NBT_TAG::Compound>(cpdV7BlockData, MU8STRV("properties"), cpdV6BlockData, MU8STRV("Properties")) == NULL)
		{
			(void)TryMove<NBT_TAG::Compound>(cpdV7BlockData, cpdV6BlockData, MU8STRV("Properties"));
		}
	} while (false);

	//找到了则映射
	(void)BlockNameMap(*pBlockName, *pBlockName, iV7McDataVersion);//直接映射并替换，如果失败不会进行替换
	return true;
}
