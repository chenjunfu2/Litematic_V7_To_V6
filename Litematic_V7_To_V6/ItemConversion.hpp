#pragma once

#include "BaseConversion.hpp"

#include "ItemMappings.hpp"

//可能递归调用，前向声明
void ProcessComponentsTag(NBT_Type::Compound &cpdV7Tag, const NBT_Type::String &strItemId, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion);

template<IsMU8StringArray auto NewKey>
void ProcessEnchantments(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)
{
	auto strNewKey = RAWARR2STR(NewKey);

	if (!nodeV7TagVal.IsCompound())
	{
		cpdV6TagData.Put(strNewKey, std::move(nodeV7TagVal));
		return;
	}

	NBT_Type::Compound *pEnchantments = NULL;

	if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)//1.21.4及之前，附魔在二级Compound："levels"中
	{
		auto &cpdV7 = nodeV7TagVal.GetCompound();
		TrySetHideFlag(cpdV7, cpdV6TagData, HideFlag::ENCHANTMENTS);//尝试设置HideFlag

		auto *pLevels = cpdV7.HasCompound(MU8STR("levels"));
		if (pLevels == NULL)
		{
			cpdV6TagData.Put(strNewKey, std::move(nodeV7TagVal));
			return;
		}

		pEnchantments = pLevels;
	}
	else//1.21.4之后，附魔在当前一级Compound中
	{
		pEnchantments = &GetCompound(nodeV7TagVal);
	}

	auto &listV6 = cpdV6TagData.PutList(strNewKey, {}).first->second.GetList();
	for (auto &[strV7Key, nodeV7Val] : *pEnchantments)//*pEnchantments集合相当于列表，每个key是附魔，val是值
	{
		NBT_Type::Compound cpdV6Entry;

		//插入名称
		cpdV6Entry.PutString(MU8STR("id"), strV7Key);

		//插入等级
		//新版本为Int，检查范围
		auto iLevel = nodeV7Val.IsInt() ? nodeV7Val.GetInt() : 1;
		iLevel = iLevel > NBT_Type::Short_Max ? NBT_Type::Short_Max : iLevel;
		iLevel = iLevel < NBT_Type::Short_Min ? NBT_Type::Short_Min : iLevel;
		//转换为老版本Short
		cpdV6Entry.PutShort(MU8STR("lvl"), (NBT_Type::Short)iLevel);

		//集合放入旧版列表
		listV6.AddBackCompound(std::move(cpdV6Entry));
	}

	return;
}

void ProcessEntityTag(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsCompound())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	ProcessEntity(nodeV7Tag.GetCompound(), nodeV6Tag.SetCompound(), iV7McDataVersion);
	return;
}

void ProcessFireworkExplosion(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsCompound())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto &cpdV7Tag = nodeV7Tag.GetCompound();
	auto &cpdV6Tag = nodeV6Tag.SetCompound();

	auto *pShape = cpdV7Tag.HasString(MU8STR("shape"));
	if (pShape != NULL)
	{
		NBT_Type::Byte bType = FireworkShapeMap(*pShape);
		cpdV6Tag.PutByte(MU8STR("Type"), bType);
	}

	auto *pColors = cpdV7Tag.HasIntArray(MU8STR("colors"));
	if (pColors != NULL)
	{
		cpdV6Tag.PutIntArray(MU8STR("Colors"), *pColors);
	}

	auto *pFadeColors = cpdV7Tag.HasIntArray(MU8STR("fade_colors"));
	if (pFadeColors != NULL)
	{
		cpdV6Tag.PutIntArray(MU8STR("FadeColors"), *pFadeColors);
	}

	auto *pHasTrail = cpdV7Tag.HasByte(MU8STR("has_trail"));
	if (pHasTrail != NULL)
	{
		cpdV6Tag.PutByte(MU8STR("Trail"), *pHasTrail);
	}

	auto *pHasTwinkle = cpdV7Tag.HasByte(MU8STR("has_twinkle"));
	if (pHasTwinkle != NULL)
	{
		cpdV6Tag.PutByte(MU8STR("Flicker"), *pHasTwinkle);
	}

	return;
}

void ProcessFireworks(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsCompound())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto &cpdV7 = nodeV7Tag.GetCompound();
	auto &cpdV6 = nodeV6Tag.SetCompound();

	TryRenameMove<NBT_TAG::Byte>(cpdV7, MU8STR("flight_duration"), cpdV6, MU8STR("Flight"), 1);

	auto *pExplosions = cpdV7.HasList(MU8STR("explosions"));
	if (pExplosions != NULL)
	{
		auto &listV7 = *pExplosions;
		NBT_Type::List listV6;

		for (auto &itV7Entry : listV7)
		{
			if (!itV7Entry.IsCompound())
			{
				continue;
			}

			NBT_Node nodeV6Explosion;
			ProcessFireworkExplosion(itV7Entry, nodeV6Explosion, iV7McDataVersion);
			listV6.AddBack(std::move(nodeV6Explosion));
		}

		cpdV6.PutList(MU8STR("Explosions"), std::move(listV6));
	}

	return;
}

void ProcessMapDecorations(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsCompound())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto &cpdV7 = nodeV7Tag.GetCompound();
	auto &listV6 = nodeV6Tag.SetList();

	for (auto &[strV7Key, nodeV7Val] : cpdV7)
	{
		if (!nodeV7Val.IsCompound())
		{
			continue;
		}

		auto &cpdV7Entry = nodeV7Val.GetCompound();
		NBT_Type::Compound cpdV6Entry;

		cpdV6Entry.PutString(MU8STR("id"), strV7Key);
		TryRenameMove<NBT_TAG::Double>(cpdV7Entry, MU8STR("x"), cpdV6Entry, MU8STR("x"), 0.0);
		TryRenameMove<NBT_TAG::Double>(cpdV7Entry, MU8STR("z"), cpdV6Entry, MU8STR("z"), 0.0);
		TryRenameCast<NBT_TAG::Float, NBT_TAG::Double>(cpdV7Entry, MU8STR("rotation"), cpdV6Entry, MU8STR("rot"), 0.0);

		NBT_Type::Byte bType = 0;//default
		if (auto *pType = cpdV7Entry.HasString(MU8STR("type")); pType != NULL)
		{
			bType = DecorationTypeMap(*pType);
		}
		cpdV6Entry.PutByte(MU8STR("type"), bType);

		listV6.AddBackCompound(std::move(cpdV6Entry));
	}

	return;
}

template<IsMU8StringArray auto NewKey>
void ProcessUnbreakable(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)
{
	static constexpr auto strNewKey = RAWARR2STR(NewKey);

	if (!nodeV7TagVal.IsCompound())
	{
		cpdV6TagData.Put(strNewKey, std::move(nodeV7TagVal));
		return;
	}

	if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)// else -> empty compound
	{
		auto &cpdV7 = nodeV7TagVal.GetCompound();
		TrySetHideFlag(cpdV7, cpdV6TagData, HideFlag::UNBREAKABLE);
	}
	
	//只要挂载了这个标签，也就是这个函数被调用则生效Unbreakable，
	//所以直接设置nodeV6Tag为boolean=true（也就是byte=1）
	cpdV6TagData.PutByte(strNewKey, 1);

	return;
}

void ProcessCustomData(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7TagVal.IsCompound())
	{
		cpdV6TagData.Put(strV7TagKey, std::move(nodeV7TagVal));
		return;
	}

	//事实上，CustomData内部存储的key val在低版本是直接放在外面的，所以，解包出来的值直接合并即可
	cpdV6TagData.Merge(std::move(nodeV7TagVal.GetCompound()));
	return;
}

void ProcessLodestoneTracker(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7TagVal.IsCompound())
	{
		cpdV6TagData.Put(strV7TagKey, std::move(nodeV7TagVal));
		return;
	}

	auto &cpdV7 = nodeV7TagVal.GetCompound();

	//与CustomData一致，数据存储在外面，但是名称有变化
	if (auto *pTracked = cpdV7.HasByte(MU8STR("tracked")); pTracked != NULL)
	{
		cpdV6TagData.PutByte(MU8STR("LodestoneTracked"), std::move(*pTracked));
	}

	if (auto *pTarget = cpdV7.HasCompound(MU8STR("target")); pTarget != NULL)
	{
		if (auto *pDimension = pTarget->HasString(MU8STR("dimension")); pDimension != NULL)
		{
			cpdV6TagData.PutString(MU8STR("LodestoneDimension"), std::move(*pDimension));
		}

		if (auto *pPos = pTarget->Has(MU8STR("pos")); pPos != NULL)
		{
			NBT_Node nodeV6Pos;
			ProcessBlockPos(*pPos, nodeV6Pos, iV7McDataVersion);
			cpdV6TagData.Put(MU8STR("LodestonePos"), std::move(nodeV6Pos));
		}
	}

	return;
}

void ProcessPotionContents(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7TagVal.IsCompound())
	{
		cpdV6TagData.Put(strV7TagKey, std::move(nodeV7TagVal));
		return;
	}

	auto &cpdV7 = nodeV7TagVal.GetCompound();
	if (auto *pPotion = cpdV7.HasString(MU8STR("potion")); pPotion != NULL)
	{
		cpdV6TagData.PutString(MU8STR("Potion"), std::move(*pPotion));
	}
	if (auto *pCustomColor = cpdV7.HasInt(MU8STR("custom_color")); pCustomColor != NULL)
	{
		cpdV6TagData.PutInt(MU8STR("CustomPotionColor"), std::move(*pCustomColor));
	}
	if (auto *pCustomEffects = cpdV7.HasList(MU8STR("custom_effects")); pCustomEffects != NULL)
	{
		cpdV6TagData.PutList(MU8STR("custom_potion_effects"), std::move(*pCustomEffects));
	}

	return;
}

void ProcessWritableBookContent(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7TagVal.IsCompound())
	{
		cpdV6TagData.Put(strV7TagKey, std::move(nodeV7TagVal));
		return;
	}

	auto *pPages = GetCompound(nodeV7TagVal).HasList(MU8STR("pages"));
	if (pPages == NULL)
	{
		cpdV6TagData.Put(strV7TagKey, std::move(nodeV7TagVal));
		return;
	}

	NBT_Type::Compound cpdFilteredPages;
	NBT_Type::List listPages;
	NBT_Type::Int iPageNum = -1;
	for (auto &itPage : *pPages)
	{
		++iPageNum;//每次递增

		if (itPage.IsCompound())
		{
			//获取filtered与raw，filtered设置为页面号插入cpdFilteredPages，raw直接插入listPages尾部
			auto &cpdPage = itPage.GetCompound();
			auto *pRaw = cpdPage.HasString(MU8STR("raw"));
			if (pRaw == NULL)//页面不可用
			{
				listPages.AddBackString({});
				continue;//未知页面保持页码
			}
			listPages.AddBackString(*pRaw);

			auto *pFiltered = cpdPage.HasString(MU8STR("filtered"));
			if (pFiltered != NULL)
			{
				auto strPageNum = MUTF8_Tool<uint8_t, char16_t, char>::U8ToMU8(std::to_string(iPageNum));
				cpdFilteredPages.PutString(strPageNum, std::move(*pFiltered));//页面号作为Key
			}
		}
		else if (itPage.IsString())
		{
			listPages.AddBack(std::move(itPage));//不解包为string然后再次封装成nbt_node，直接插入以减少开销
		}
		else
		{
			listPages.AddBackString({});
			continue;//未知页面保持页码
		}
	}


	if (!cpdFilteredPages.Empty())
	{
		cpdV6TagData.PutCompound(MU8STR("filtered_pages"), std::move(cpdFilteredPages));
	}
	if (!listPages.Empty())
	{
		cpdV6TagData.PutList(MU8STR("pages"), std::move(listPages));
	}

	return;
}

void ProcessWrittenBookContent(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7TagVal.IsCompound())
	{
		cpdV6TagData.Put(strV7TagKey, std::move(nodeV7TagVal));
		return;
	}

	//处理书的信息
	auto &cpdBook = nodeV7TagVal.GetCompound();
	if (auto *pAuthor = cpdBook.HasString(MU8STR("author")); pAuthor != NULL)
	{
		cpdV6TagData.PutString(MU8STR("author"), std::move(*pAuthor));
	}
	if (auto *pTitle = cpdBook.Has(MU8STR("title")); pTitle != NULL)
	{
		if (pTitle->IsCompound())
		{
			auto &cpdTitle = pTitle->GetCompound();
			TryRenameMove<NBT_TAG::String>(cpdTitle, MU8STR("raw"), cpdV6TagData, MU8STR("title"), MU8STR(""));//必选段
			if (auto *pFilteredTitle = cpdTitle.HasString(MU8STR("filtered")); pFilteredTitle != NULL)//可选段
			{
				cpdV6TagData.PutString(MU8STR("filtered_title"), *pFilteredTitle);
			}
		}
		else if (pTitle->IsString())
		{
			auto &strTitle = pTitle->GetString();
			cpdV6TagData.PutString(MU8STR("title"), std::move(strTitle));//bare str
		}
		else
		{
			//ignore
		}
	}
	if (auto *pResolved = cpdBook.HasByte(MU8STR("resolved")); pResolved != NULL)
	{
		cpdV6TagData.PutByte(MU8STR("resolved"), *pResolved);
	}
	if (auto *pGeneration = cpdBook.HasInt(MU8STR("generation")); pGeneration != NULL)
	{
		cpdV6TagData.PutInt(MU8STR("generation"), *pGeneration);
	}

	//不存在无需处理 
	auto *pPages = cpdBook.HasList(MU8STRV("pages"));
	if (pPages == NULL)
	{
		return;
	}

	//处理书的页面
	if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)
	{
		//低版本使用书与笔处理过程的代理，平台格式，字符串处理
		ProcessWritableBookContent(strV7TagKey, nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
	}
	else
	{
		//组件格式，解析转换
		NBT_Type::List listV6Pages{};
		NBT_Type::Compound cpdV6Filtered{};
		NBT_Type::Int iPageIndex = -1;
		for (auto &page : *pPages)
		{
			++iPageIndex;

			NBT_Node *pRaw = NULL;
			NBT_Node *pFiltered = NULL;

			if (page.IsCompound() && page.GetCompound().Contains(MU8STRV("raw")))
			{
				auto &tmp = page.GetCompound();
				pRaw = &tmp.Get(MU8STRV("raw"));
				pFiltered = tmp.Has(MU8STRV("filtered"));//可选
			}
			else
			{
				pRaw = &page;
				pFiltered = NULL;
			}

			NBT_Type::String strJson{};
			if (pRaw != NULL)
			{
				(void)ProcessTextComponent(*pRaw, strJson, iV7McDataVersion);
			}

			listV6Pages.AddBackString(std::move(strJson));//如果失败或不存在写入空
			
			if (pFiltered != NULL)
			{
				strJson = {};
				ProcessTextComponent(*pFiltered, strJson, iV7McDataVersion);
				auto strPageIndex = MUTF8_Tool<uint8_t, char16_t, char>::U8ToMU8(std::to_string(iPageIndex));
				cpdV6Filtered.PutString(strPageIndex, std::move(strJson));//页面号是key
			}
		}

		if (!listV6Pages.Empty())
		{
			cpdV6TagData.PutList(MU8STR("pages"), std::move(listV6Pages));
		}
		if (!cpdV6Filtered.Empty())
		{
			cpdV6TagData.PutCompound(MU8STR("filtered_pages"), std::move(cpdV6Filtered));
		}
	}

	return;
}

void ProcessDyedColor(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsCompound())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto *pRGB = GetCompound(nodeV7Tag).Has(MU8STR("rgb"));
	if (pRGB == NULL)
	{
		nodeV6Tag.SetInt(16777215);//default
		return;
	}

	//要么是Int，要么是列表，否则失败
	if (pRGB->IsInt())
	{
		nodeV6Tag.SetInt(pRGB->GetInt());
		return;
	}
	else if (pRGB->IsList())
	{
		auto &listRGB = pRGB->GetList();
		if (listRGB.Size() != 3 ||
			listRGB.HasFloat(0) == NULL ||
			listRGB.HasFloat(1) == NULL ||
			listRGB.HasFloat(2) == NULL)
		{
			nodeV6Tag.SetInt(0xFF'FF'FF'FF);//default
			return;
		}

		auto fR = listRGB.GetFloat(0);
		auto fG = listRGB.GetFloat(1);
		auto fB = listRGB.GetFloat(2);

		auto bR = (uint8_t)(255.0 * fR);
		auto bG = (uint8_t)(255.0 * fG);
		auto bB = (uint8_t)(255.0 * fB);

		NBT_Type::Int iRGB =
			(uint32_t)255 << 24 |
			(uint32_t)bR << 16 |
			(uint32_t)bG << 8 |
			(uint32_t)bB << 0;

		nodeV6Tag.SetInt(iRGB);
	}
	else
	{
		nodeV6Tag.SetInt(16777215);//default
		return;
	}

	return;
}

void ProcessBlockEntityData(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7TagVal.IsCompound())
	{
		cpdV6TagData.Put(strV7TagKey, std::move(nodeV7TagVal));
		return;
	}

	//直接转换到根
	ProcessTileEntity(nodeV7TagVal.GetCompound(), cpdV6TagData, iV7McDataVersion);
	return;
}

void ProcessAxolotlVariant(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsString())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto &strVariant = nodeV7Tag.GetString();
	auto iVariant = AxolotlVariantMap(strVariant);

	nodeV6Tag.SetInt(iVariant);
	return;
}

void ProcessBucketEntityData(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7TagVal.IsCompound())
	{
		cpdV6TagData.Put(strV7TagKey, std::move(nodeV7TagVal));
		return;
	}

	//直接转换到根
	ProcessEntity(nodeV7TagVal.GetCompound(), cpdV6TagData, iV7McDataVersion);
	return;
}

void ProcessTropicalFishData(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7TagVal.IsString())
	{
		cpdV6TagData.Put(strV7TagKey, std::move(nodeV7TagVal));
		return;
	}

	auto &strTropicalFishData = nodeV7TagVal.GetString();

	enum class Process
	{
		Pattern,
		BaseColor,
		PatternColor,
	};

	const static std::unordered_map<NBT_Type::String, Process> mapProcess =
	{
		{ MU8STR("minecraft:tropical_fish/pattern"),		Process::Pattern },
		{ MU8STR("minecraft:tropical_fish/base_color"),		Process::BaseColor },
		{ MU8STR("minecraft:tropical_fish/pattern_color"),	Process::PatternColor },
	};

	auto itFind = mapProcess.find(strV7TagKey);
	if (itFind == mapProcess.end())
	{
		cpdV6TagData.Put(strV7TagKey, std::move(nodeV7TagVal));
		return;
	}

	//如果没有则插入，否则返回引用
	auto &iBucketVariantTag = cpdV6TagData.TryPutInt(MU8STR("BucketVariantTag"), 0).first->second.GetInt();

	using UINT = std::make_unsigned_t<NBT_Type::Int>;
	switch (itFind->second)
	{
	case Process::Pattern://低2byte
		iBucketVariantTag |= ((UINT)TropicalFishPatternMap(strTropicalFishData) & 0xFF'FFu) << 0;
		break;
	case Process::BaseColor://第3byte
		iBucketVariantTag |= ((UINT)DyeColorMap(strTropicalFishData) & 0xFFu) << 16;
		break;
	case Process::PatternColor://第4byte
		iBucketVariantTag |= ((UINT)DyeColorMap(strTropicalFishData) & 0xFFu) << 24;
		break;
	}

	return;
}

void ProcessItemComponentsAndMappingItemId(NBT_Type::Compound &cpdV7Item, NBT_Type::Compound &cpdV6Item, NBT_Type::String &strItemId, const NBT_Type::Int iV7McDataVersion)
{
	if (auto *pV7Tag = cpdV7Item.HasCompound(MU8STR("components")); pV7Tag != NULL)
	{
		NBT_Type::Compound cpdV6Tag;
		ProcessComponentsTag(*pV7Tag, strItemId, cpdV6Tag, iV7McDataVersion);
		cpdV6Item.PutCompound(MU8STR("tag"), std::move(cpdV6Tag));
	}

	//映射物品ID
	(void)ItemIdMap(strItemId, strItemId, iV7McDataVersion);
	return;
}

void ProcessChargedProjectile(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsList())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto &listV7 = nodeV7Tag.GetList();
	auto &listV6 = nodeV6Tag.SetList();

	for (auto &itV7Entry : listV7)
	{
		if (!itV7Entry.IsCompound())
		{
			continue;
		}

		auto &cpdV7Entry = itV7Entry.GetCompound();
		NBT_Type::Compound cpdV6Item;

		auto *pId = cpdV7Entry.HasString(MU8STR("id"));
		if (pId == NULL)
		{
			continue;
		}

		auto &strItemId = cpdV6Item.PutString(MU8STR("id"), std::move(*pId)).first->second.GetString();
		TryRenameCast<NBT_TAG::Int, NBT_TAG::Byte>(cpdV7Entry, MU8STR("count"), cpdV6Item, MU8STR("Count"), 1);

		ProcessItemComponentsAndMappingItemId(cpdV7Entry, cpdV6Item, strItemId, iV7McDataVersion);

		listV6.AddBackCompound(std::move(cpdV6Item));
	}

	return;
}

void ProcessLootTable(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsCompound())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto &cpdV7 = nodeV7Tag.GetCompound();
	auto &cpdV6 = nodeV6Tag.SetCompound();

	if (auto *pLootTable = cpdV7.HasCompound(MU8STR("loot_table")); pLootTable != NULL)
	{
		cpdV6.Merge(std::move(*pLootTable));
	}

	if (auto *pSeed = cpdV7.HasLong(MU8STR("seed")); pSeed != NULL)
	{
		cpdV6.PutLong(MU8STR("LootTableSeed"), *pSeed);
	}

	return;
}

void ProcessItems(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsList())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto &listV7 = nodeV7Tag.GetList();
	auto &listV6 = nodeV6Tag.SetList();

	NBT_Type::Byte bSlot = -1;
	for (auto &itV7Entry : listV7)
	{
		++bSlot;//槽位计数，用于默认值修复

		if (!itV7Entry.IsCompound())
		{
			continue;
		}

		auto &cpdV7Entry = itV7Entry.GetCompound();
		NBT_Type::Compound cpdV6Item;

		auto *pId = cpdV7Entry.HasString(MU8STR("id"));
		if (pId == NULL)
		{
			--bSlot;//空物品不递增计数
			continue;
		}

		auto &strItemId = cpdV6Item.PutString(MU8STR("id"), std::move(*pId)).first->second.GetString();
		TryRenameCast<NBT_TAG::Int, NBT_TAG::Byte>(cpdV7Entry, MU8STR("count"), cpdV6Item, MU8STR("Count"), 1);
		TryRenameMove<NBT_TAG::Byte>(cpdV7Entry, MU8STR("Slot"), cpdV6Item, MU8STR("Slot"), bSlot);

		ProcessItemComponentsAndMappingItemId(cpdV7Entry, cpdV6Item, strItemId, iV7McDataVersion);

		listV6.AddBackCompound(std::move(cpdV6Item));
	}

	return;
}

void ProcessItemsNested(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsList())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto &listV7 = nodeV7Tag.GetList();
	auto &listV6 = nodeV6Tag.SetList();

	NBT_Type::Byte bSlot = -1;
	for (auto &itV7Entry : listV7)
	{
		++bSlot;//槽位计数，用于默认值修复

		if (!itV7Entry.IsCompound())
		{
			continue;
		}

		auto &cpdV7Entry = itV7Entry.GetCompound();
		NBT_Type::Compound cpdV6Item;

		//查找物品组件
		auto *pV7Item = cpdV7Entry.HasCompound(MU8STR("item"));
		if (pV7Item == NULL)
		{
			--bSlot;//空物品，不要递增修复计数
			continue;
		}

		auto &cpdV7Item = *pV7Item;

		//无id视为空物品
		auto *pId = cpdV7Item.HasString(MU8STR("id"));
		if (pId == NULL)
		{
			--bSlot;//空物品，不要递增修复计数
			continue;
		}

		//依次插入Id，Count和Slot
		auto &strItemId = cpdV6Item.PutString(MU8STR("id"), std::move(*pId)).first->second.GetString();
		TryRenameCast<NBT_TAG::Int, NBT_TAG::Byte>(cpdV7Item, MU8STR("count"), cpdV6Item, MU8STR("Count"), 1);//至少要有1个
		TryRenameCast<NBT_TAG::Int, NBT_TAG::Byte>(cpdV7Entry, MU8STR("slot"), cpdV6Item, MU8STR("Slot"), bSlot);//获取外层槽位，如果不存在则使用修复值

		//递归转换tag
		ProcessItemComponentsAndMappingItemId(cpdV7Item, cpdV6Item, strItemId, iV7McDataVersion);

		listV6.AddBackCompound(std::move(cpdV6Item));
	}

	return;
}

void ProcessSingleItem(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsCompound())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto &cpdV7Item = nodeV7Tag.GetCompound();
	auto *pId = cpdV7Item.HasString(MU8STR("id"));
	if (pId == NULL)
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto &cpdV6Item = nodeV6Tag.SetCompound();
	auto &strItemId = cpdV6Item.PutString(MU8STR("id"), std::move(*pId)).first->second.GetString();
	TryRenameCast<NBT_TAG::Int, NBT_TAG::Byte>(cpdV7Item, MU8STR("count"), cpdV6Item, MU8STR("Count"), 1);

	ProcessItemComponentsAndMappingItemId(cpdV7Item, cpdV6Item, strItemId, iV7McDataVersion);

	return;
}

//套了一层item而已，解出来使用ProcessSingleItem处理
void ProcessSingleItemNested(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsList())//一个列表，有且只有一个元素，多余忽略
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto &listV7Entry = nodeV7Tag.GetList();
	if (listV7Entry.Empty())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto *pV7Entry = listV7Entry.FrontIfCompound();
	if (pV7Entry == NULL)
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}


	//低版本不存在，无用
	//auto iSlot = CopyOrElse(pV7Entry->HasInt(MU8STR("slot")), 0);//理论上必须存在且为0，不做验证，注释中的CopyOrElse已被删除，等效于判断NULL则替换为0，否则返回原始值
	auto *pV7Item = pV7Entry->Has(MU8STR("item"));
	if (pV7Item == NULL)
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	ProcessSingleItem(*pV7Item, nodeV6Tag, iV7McDataVersion);

	return;
}

void ProcessItemModifiers(NBT_Node &nodeV7Tag, NBT_Node &nodeV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	if (!nodeV7Tag.IsCompound())
	{
		nodeV6Tag = std::move(nodeV7Tag);
		return;
	}

	auto &cpdV7 = nodeV7Tag.GetCompound();
	auto &cpdV6 = nodeV6Tag.SetCompound();


	TryRenameMove<NBT_TAG::Double>(cpdV7, MU8STRV("amount"), cpdV6, MU8STRV("Amount"));

	TryRenameTransfer<NBT_TAG::String>(cpdV7, MU8STRV("type"), cpdV6, MU8STRV("AttributeName"),
		[iV7McDataVersion](NBT_Type::String &v7Val, NBT_Node &v6Val) -> bool
		{
			if (iV7McDataVersion >= MC_1_21_2_MINECRAFT_DATA_VERSION)
			{
				v6Val.SetString(AttributeNameMap(v7Val));
			}
			else
			{
				v6Val.SetString(std::move(v7Val));//老版本无需映射（1.21.2前无修改）
			}
			return true;
		}
	);

	if (iV7McDataVersion >= MC_1_21_0_MINECRAFT_DATA_VERSION)
	{
		if (auto *pId = cpdV7.HasString(MU8STRV("id")); pId != NULL)
		{
			static const NBT_Type::String strEmpty = MU8STR("");//空str占位符，全局静态减少重复构建开销，复用Entity的转换
			AttributeInfo info = AttributeInfoMap(*pId, strEmpty);

			if (info.bIsRandomUuid)
			{
				cpdV6.PutString(MU8STRV("Name"), std::move(info.name));//name被映射，uuid随机生成
				UUID uuid = NameUuidFromBytes(pId->data(), pId->size());//从原始id生成uuid，确定值
				cpdV6.PutIntArray(MU8STRV("UUID"), UUID2IntArray(uuid));//放入uuid
			}
			else
			{
				cpdV6.PutString(MU8STRV("Name"), std::move(*pId));//uuid被映射，name直接消费
				cpdV6.PutIntArray(MU8STRV("UUID"), UUID2IntArray(info.uuid));//放入映射uuid
			}
		}
	}
	else
	{
		TryRenameMove<NBT_TAG::String>(cpdV7, MU8STRV("name"), cpdV6, MU8STRV("Name"));
		TryRenameMove<NBT_TAG::IntArray>(cpdV7, MU8STRV("uuid"), cpdV6, MU8STRV("UUID"));
	}

	TryRenameTransfer<NBT_TAG::String>(cpdV7, MU8STRV("operation"), cpdV6, MU8STRV("Operation"),
		[](NBT_Type::String &v7Val, NBT_Node &v6Val) -> bool
		{
			v6Val.SetInt(AttributeOperationMap(v7Val));
			return true;
		}
	);

	TryRenameTransfer<NBT_TAG::String>(cpdV7, MU8STRV("slot"), cpdV6, MU8STRV("Slot"),
		[](NBT_Type::String &v7Val, NBT_Node &v6Val) -> bool
		{
			//1.20.4-中省略等同于any
			if (v7Val == MU8STRV("any"))
			{
				return false;//故意返回false让它不要插入，并非失败
			}

			v6Val.SetString(std::move(v7Val));
			return true;
		}
	);
}

void ProcessAttributeModifiers(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)
{
	//V6 Key = MU8STR("AttributeModifiers")
	NBT_Type::List *pModifiers = NULL;

	if (nodeV7TagVal.IsCompound())
	{
		auto &cpdV7 = nodeV7TagVal.GetCompound();
		pModifiers = cpdV7.HasList(MU8STRV("modifiers"));

		if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)
		{
			TrySetHideFlag(cpdV7, cpdV6TagData, HideFlag::MODIFIERS);//可能隐藏，尝试设置flag
		}
	}
	else if (nodeV7TagVal.IsList())//列表show默认true，无需设置hide flag
	{
		pModifiers = &nodeV7TagVal.GetList();//直接list相当于modifiers直接挂在attribute_modifiers下，并且总是no hide
	}

	if (pModifiers == NULL)
	{
		cpdV6TagData.Put(MU8STR("AttributeModifiers"), std::move(nodeV7TagVal));
		return;
	}

	NBT_Type::List listV6Modifiers{};
	for (auto &it : *pModifiers)
	{
		NBT_Node tmpV6Node{};
		ProcessItemModifiers(it, tmpV6Node, iV7McDataVersion);
		listV6Modifiers.AddBack(std::move(tmpV6Node));
	}

	if (!listV6Modifiers.Empty())
	{
		cpdV6TagData.PutList(MU8STR("AttributeModifiers"), std::move(listV6Modifiers));
	}

	return;
}

/*
两处分界，第一处在1.20.5（与转换器首个接受版本一致），第二处在1.21.5，特别的，show_in_tooltip也在1.21.5+重构
来自大肥鱼看代码的结论：
1.20.1 – 1.20.4   旧版   tag.CanDestroy / tag.CanPlaceOn
1.20.5 – 1.21.4   类型1  components.can_break:{predicates:[...], show_in_tooltip}
1.21.5 – 26.3     类型2  components.can_break: {...} 或 [...]
*/

NBT_Type::List BlockPredicateComponent2StringList(NBT_Type::Compound &cpdBlockPredicate)
{
	//1.21.5+的components与predicates直接丢弃，无法使用，仅处理blocks、state、nbt
	auto *pBlocks = cpdBlockPredicate.Has(MU8STRV("blocks"));
	if (pBlocks == NULL)//首先，必须有blocks，否则无法进行任何生成
	{
		return {};//返回空
	}

	NBT_Type::List listBlockPredicateString{};
	if (pBlocks->IsString())
	{
		listBlockPredicateString.AddBack(std::move(pBlocks->GetString()));
	}
	else if (pBlocks->IsList())
	{
		listBlockPredicateString.Reserve(pBlocks->GetList().Size());
		for (auto &it : pBlocks->GetList())
		{
			if (!it.IsString())
			{
				continue;
			}

			listBlockPredicateString.AddBack(std::move(it));
		}
	}
	else
	{
		return {};//返回空
	}

	auto *pState = cpdBlockPredicate.HasCompound(MU8STRV("state"));
	NBT_Type::String strState{};
	if (pState != NULL && !pState->Empty())//min/max 全部丢弃
	{
		strState.push_back('[');
		for (auto &[k, v] : *pState)//非空，至少1元素
		{
			if (v.IsString())
			{
				strState += k;
				strState += '=';
				strState += v.GetString();
				strState += ',';
				continue;
			}
			//else if(v.IsCompound())
			//{
			//	auto &cpdV = v.GetCompound();
			//	auto *pMin = cpdV.HasString(MU8STRV("min"));
			//	auto *pMax = cpdV.HasString(MU8STRV("max"));
			//	//因为没有方块类型信息（那得导入致死量数据），所以只要索引不是闭合的，那么就只能放弃（跳过）
			//	//同时因为没有类型信息，枚举只能是整数，还得和前面的进行排列组合，过于复杂毫无必要
			//	//最终决定完全放弃此形式的约束转换映射
			//}
			else
			{
				continue;//ignore
			}
		}

		if (strState.back() == ',')//因为开头至少插入一个'['，这里back保证安全，非ub
		{
			strState.back() = ']';
		}
		else
		{
			strState.push_back(']');//如果pState非空但是最后一个还不是逗号，说明内部全不满足约束，那么得到空[]，安全且可提示此项转换失败
		}
	}

	auto *pNbt = cpdBlockPredicate.Has(MU8STRV("nbt"));
	NBT_Type::String strSNBT{};
	if (pNbt != NULL)
	{
		if (pNbt->IsString())
		{
			strSNBT = std::move(pNbt->GetString());
		}
		else if (pNbt->IsCompound())
		{
			strSNBT = NBT_Helper::Serialize<NBT_Helper::DefaultCompoundSort<true>, false, true>(pNbt->GetCompound());
		}
		else
		{
			//ignore
		}
	}

	//准备拼接
	NBT_Type::String strTmp = std::move(strState);
	strTmp += std::move(strSNBT);
	if (strTmp.empty())
	{
		return listBlockPredicateString;
	}

	for (auto &it : listBlockPredicateString)
	{
		it.SetString() += strSNBT;
	}
	return listBlockPredicateString;
}

template<IsMU8StringArray auto NewKey, bool IsPlace>
void ProcessCanDo(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)
{
	static constexpr auto strNewKey = RAWARR2STR(NewKey);

	if (iV7McDataVersion > MC_1_21_4_MINECRAFT_DATA_VERSION)//1.21.5+
	{
		//只能是Compound
		if (nodeV7TagVal.IsCompound())
		{
			auto &cpdPredicate = nodeV7TagVal.GetCompound();
			NBT_Type::List listV6Predicates = BlockPredicateComponent2StringList(cpdPredicate);
			cpdV6TagData.Put(strNewKey, std::move(listV6Predicates));
			return;
		}
		else if (nodeV7TagVal.IsList())
		{
			NBT_Type::List listV6Predicates{};
			for (auto &it : nodeV7TagVal.GetList())
			{
				if (!it.IsCompound())//每个都必须是compound
				{
					continue;
				}
				auto &cpdPredicate = it.GetCompound();
				listV6Predicates.Merge(BlockPredicateComponent2StringList(cpdPredicate));
			}

			cpdV6TagData.Put(strNewKey, std::move(listV6Predicates));
			return;
		}
		else
		{
			cpdV6TagData.Put(strNewKey, std::move(nodeV7TagVal));
			return;
		}
	}
	else//1.20.5 – 1.21.4
	{
		//只能是Compound
		if (!nodeV7TagVal.IsCompound())
		{
			cpdV6TagData.Put(strNewKey, std::move(nodeV7TagVal));
			return;
		}

		auto &cpdV7 = nodeV7TagVal.GetCompound();

		//尝试hide flag
		TrySetHideFlag(cpdV7, cpdV6TagData, IsPlace ? HideFlag::CAN_PLACE : HideFlag::CAN_DESTROY);

		//内含List
		auto *pPredicates = cpdV7.HasList(MU8STRV("predicates"));
		if (pPredicates == NULL)
		{
			cpdV6TagData.Put(strNewKey, std::move(nodeV7TagVal));
			return;
		}

		NBT_Type::List listV6Predicates{};
		for (auto &it : *pPredicates)
		{
			if (!it.IsCompound())//每个都必须是compound
			{
				continue;
			}
			auto &cpdPredicate = it.GetCompound();
			listV6Predicates.Merge(BlockPredicateComponent2StringList(cpdPredicate));
		}

		cpdV6TagData.Put(strNewKey, std::move(listV6Predicates));
		return;
	}
}

//物品Tag处理
void ProcessComponentsTagOld(NBT_Type::Compound &cpdV7Tag, const NBT_Type::String &strItemId, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	enum class UseTagType
	{
		V6Tag,
		BlockEntityTag,
		DisplayTag,
	};

	struct MapVal_T
	{
		bool bUseItemId;
		UseTagType enUseTagType;
		MapProcessFunc_P funcProcess;
	};

	const static std::unordered_map<NBT_Type::String, MapVal_T> mapProcess =
	{
		{ MU8STR("minecraft:block_state"),				{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("BlockStateTag")> } },
		{ MU8STR("minecraft:instrument"),				{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("instrument")> } },
		{ MU8STR("minecraft:map_id"),					{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("map")> } },
		{ MU8STR("minecraft:recipes"),					{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("Recipes")> } },
		{ MU8STR("minecraft:suspicious_stew_effects"),	{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("effects")> } },
		{ MU8STR("minecraft:trim"),						{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("Trim")> } },
		{ MU8STR("minecraft:custom_model_data"),		{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("CustomModelData")> } },
		{ MU8STR("minecraft:damage"),					{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("Damage")> } },
		{ MU8STR("minecraft:debug_stick_state"),		{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("DebugProperty")> } },
		{ MU8STR("minecraft:note_block_sound"),			{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("note_block_sound")> } },
		{ MU8STR("minecraft:repair_cost"),				{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("RepairCost")> } },

		{ MU8STR("minecraft:bundle_contents"),			{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("Items"),				ProcessItems> } },
		{ MU8STR("minecraft:entity_data"),				{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("EntityTag"),			ProcessEntityTag> } },
		{ MU8STR("minecraft:firework_explosion"),		{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("Explosion"),			ProcessFireworkExplosion> } },
		{ MU8STR("minecraft:fireworks"),				{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("Fireworks"),			ProcessFireworks> } },
		{ MU8STR("minecraft:map_decorations"),			{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("Decorations"),			ProcessMapDecorations> } },
		{ MU8STR("minecraft:profile"),					{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("SkullOwner"),			ProcessSkullProfile> } },
		{ MU8STR("minecraft:axolotl/variant"),			{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("Variant"),				ProcessAxolotlVariant> } },

		{ MU8STR("minecraft:enchantments"),				{ false,	UseTagType::V6Tag,			ProcessEnchantments<MU8RAW("Enchantments")> } },
		{ MU8STR("minecraft:stored_enchantments"),		{ false,	UseTagType::V6Tag,			ProcessEnchantments<MU8RAW("StoredEnchantments")> } },
		{ MU8STR("minecraft:unbreakable"),				{ false,	UseTagType::V6Tag,			ProcessUnbreakable<MU8RAW("Unbreakable")> } },
		{ MU8STR("minecraft:can_break"),				{ false,	UseTagType::V6Tag,			ProcessCanDo<MU8RAW("CanDestroy"), false> } },
		{ MU8STR("minecraft:can_place_on"),				{ false,	UseTagType::V6Tag,			ProcessCanDo<MU8RAW("CanPlaceOn"), true> } },

		{ MU8STR("minecraft:attribute_modifiers"),		{ false,	UseTagType::V6Tag,			ProcessAttributeModifiers } },
		{ MU8STR("minecraft:custom_data"),				{ false,	UseTagType::V6Tag,			ProcessCustomData } },
		{ MU8STR("minecraft:lodestone_tracker"),		{ false,	UseTagType::V6Tag,			ProcessLodestoneTracker } },
		{ MU8STR("minecraft:potion_contents"),			{ false,	UseTagType::V6Tag,			ProcessPotionContents } },
		{ MU8STR("minecraft:writable_book_content"),	{ false,	UseTagType::V6Tag,			ProcessWritableBookContent } },
		{ MU8STR("minecraft:written_book_content"),		{ false,	UseTagType::V6Tag,			ProcessWrittenBookContent } },
		{ MU8STR("minecraft:bucket_entity_data"),		{ false,	UseTagType::V6Tag,			ProcessBucketEntityData } },
		//{ MU8STR("minecraft:tooltip_display"),			{ false,	UseTagType::V6Tag,			//TODO } },


		{ MU8STR("minecraft:tropical_fish/pattern"),	{ false,	UseTagType::V6Tag,			ProcessTropicalFishData } },
		{ MU8STR("minecraft:tropical_fish/base_color"),	{ false,	UseTagType::V6Tag,			ProcessTropicalFishData } },
		{ MU8STR("minecraft:tropical_fish/pattern_color"),{ false,	UseTagType::V6Tag,			ProcessTropicalFishData } },

		
		{ MU8STR("minecraft:map_color"),				{ false,	UseTagType::DisplayTag,		RenameOnly<MU8RAW("MapColor")> } },
		{ MU8STR("minecraft:dyed_color"),				{ false,	UseTagType::DisplayTag,		RenameAndProcess<MU8RAW("color"),	ProcessDyedColor> } },
		{ MU8STR("minecraft:lore"),						{ false,	UseTagType::DisplayTag,		RenameAndProcess<MU8RAW("Lore"),	ProcessTextComponentListTag> } },
		{ MU8STR("minecraft:custom_name"),				{ false,	UseTagType::DisplayTag,		RenameAndProcess<MU8RAW("Name"),	ProcessTextComponentTag> } },
		//{ MU8STR("minecraft:item_name"),				{ false,	UseTagType::DisplayTag,		RenameAndProcess<MU8RAW("Name"),	ProcessTextComponentTag> } },


		{ MU8STR("minecraft:block_entity_data"),		{ false,	UseTagType::BlockEntityTag,	ProcessBlockEntityData } },



		{ MU8STR("minecraft:charged_projectiles"),		{ false,	UseTagType::V6Tag,
			+[](const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutByte(MU8STR("Charged"), 1);//boolean=true
				RenameAndProcess<MU8RAW("ChargedProjectiles"), ProcessChargedProjectile>(strV7TagKey, nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
			}}
		},



		{ MU8STR("minecraft:banner_patterns"),			{ false,	UseTagType::BlockEntityTag,
			+[](const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutString(MU8STR("id"), MU8STR("minecraft:banner"));
				RenameAndProcess<MU8RAW("Patterns"), ProcessPatterns>(strV7TagKey, nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
			}}
		},
		{ MU8STR("minecraft:bees"),						{ true,		UseTagType::BlockEntityTag,
			+[](const NBT_Type::String &strItemId, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutString(MU8STR("id"), strItemId);
				RenameAndProcess<MU8RAW("Bees"), ProcessBees>(MU8STR(""), nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
			}}
		},
		{ MU8STR("minecraft:container"),				{ true,		UseTagType::BlockEntityTag,
			+[](const NBT_Type::String &strItemId, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				if (strItemId.find(MU8STR("decorated_pot")) != strItemId.npos)
				{
					RenameAndProcess<MU8RAW("item"), ProcessSingleItemNested>(MU8STR(""), nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
				}
				else
				{
					RenameAndProcess<MU8RAW("Items"), ProcessItemsNested>(MU8STR(""), nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
				}

				bool bShulker = strItemId.find(MU8STR("shulker")) != strItemId.npos;
				cpdV6TagData.PutString(MU8STR("id"), bShulker ? MU8STR("minecraft:shulker_box") : strItemId);
			}}
		},
		{ MU8STR("minecraft:container_loot"),			{ true,		UseTagType::BlockEntityTag,
			+[](const NBT_Type::String &strItemId, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutString(MU8STR("id"), strItemId);
				RenameAndProcess<MU8RAW("LootTable"), ProcessLootTable>(MU8STR(""), nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
			}}
		},
		{ MU8STR("minecraft:lock"),						{ true,		UseTagType::BlockEntityTag,
			+[](const NBT_Type::String &strItemId, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutString(MU8STR("id"), strItemId);
				cpdV6TagData.Put(MU8STR("Lock"), std::move(nodeV7TagVal));
			}}
		},
		{ MU8STR("minecraft:pot_decorations"),			{ true,		UseTagType::BlockEntityTag,
			+[](const NBT_Type::String &strItemId, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutString(MU8STR("id"), strItemId);
				RenameOnly<MU8RAW("sherds")>(MU8STR(""), nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
			}}
		},
	};

	NBT_Type::Compound cpdBlockEntityTag;
	NBT_Type::Compound cpdDisplayTag;

	for (auto &[strV7Key, strV7Val] : cpdV7Tag)
	{
		//查找是否有匹配的处理过程
		auto itFind = mapProcess.find(strV7Key);
		if (itFind == mapProcess.end())
		{
			//不匹配直接移动处理
			cpdV6Tag.Put(strV7Key, std::move(strV7Val));
			continue;
		}

		//进行处理
		auto &mapVal = itFind->second;
		switch (mapVal.enUseTagType)
		{
		default:
		case UseTagType::V6Tag:
			mapVal.funcProcess(mapVal.bUseItemId ? strItemId : strV7Key, strV7Val, cpdV6Tag, iV7McDataVersion);
			break;
		case UseTagType::BlockEntityTag:
			mapVal.funcProcess(mapVal.bUseItemId ? strItemId : strV7Key, strV7Val, cpdBlockEntityTag, iV7McDataVersion);
			break;
		case UseTagType::DisplayTag:
			mapVal.funcProcess(mapVal.bUseItemId ? strItemId : strV7Key, strV7Val, cpdDisplayTag, iV7McDataVersion);
			break;
		}
	}

	if (!cpdBlockEntityTag.Empty())
	{
		cpdV6Tag.PutCompound(MU8STR("BlockEntityTag"), std::move(cpdBlockEntityTag));
	}

	if (!cpdDisplayTag.Empty())
	{
		cpdV6Tag.PutCompound(MU8STR("display"), std::move(cpdDisplayTag));
	}

	return;
}

void ProcessComponentsTag(NBT_Type::Compound &cpdV7Tag, const NBT_Type::String &strItemId, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	//槽位声明
	using ItemIdSlot = ContextSlot<const NBT_Type::String &>;
	using BlockEntitySlot = ContextSlot<NBT_Type::Compound, CompoundCommit<MU8RAW("BlockEntityTag")>{}>;
	using DisplaySlot = ContextSlot<NBT_Type::Compound, CompoundCommit<MU8RAW("display")>{}>;

	//读写代理
	using RItemId = Read<ItemIdSlot>;
	using WBlockEntity = Write<BlockEntitySlot>;
	using WDisplay = Write<DisplaySlot>;

	//上下文能力、规则注册、映射表
	using Ctx = MappingContext<ItemIdSlot, BlockEntitySlot, DisplaySlot>;
	using CompRules = Rules<Ctx>;
	using CompMapping = TagMapping<CompRules::FuncPointer, Ctx>;

	//规则简写代理
	using R = CompRules;

	Ctx ctx{ strItemId, {}, {} };

	const static std::unordered_map<NBT_Type::String, MapVal_T> mapProcess =
	{
		{ MU8STR("minecraft:block_state"),				{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("BlockStateTag")> } },
		{ MU8STR("minecraft:instrument"),				{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("instrument")> } },
		{ MU8STR("minecraft:map_id"),					{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("map")> } },
		{ MU8STR("minecraft:recipes"),					{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("Recipes")> } },
		{ MU8STR("minecraft:suspicious_stew_effects"),	{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("effects")> } },
		{ MU8STR("minecraft:trim"),						{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("Trim")> } },
		{ MU8STR("minecraft:custom_model_data"),		{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("CustomModelData")> } },
		{ MU8STR("minecraft:damage"),					{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("Damage")> } },
		{ MU8STR("minecraft:debug_stick_state"),		{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("DebugProperty")> } },
		{ MU8STR("minecraft:note_block_sound"),			{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("note_block_sound")> } },
		{ MU8STR("minecraft:repair_cost"),				{ false,	UseTagType::V6Tag,			RenameOnly<MU8RAW("RepairCost")> } },

		{ MU8STR("minecraft:bundle_contents"),			{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("Items"),				ProcessItems> } },
		{ MU8STR("minecraft:entity_data"),				{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("EntityTag"),			ProcessEntityTag> } },
		{ MU8STR("minecraft:firework_explosion"),		{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("Explosion"),			ProcessFireworkExplosion> } },
		{ MU8STR("minecraft:fireworks"),				{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("Fireworks"),			ProcessFireworks> } },
		{ MU8STR("minecraft:map_decorations"),			{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("Decorations"),			ProcessMapDecorations> } },
		{ MU8STR("minecraft:profile"),					{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("SkullOwner"),			ProcessSkullProfile> } },
		{ MU8STR("minecraft:axolotl/variant"),			{ false,	UseTagType::V6Tag,			RenameAndProcess<MU8RAW("Variant"),				ProcessAxolotlVariant> } },

		{ MU8STR("minecraft:enchantments"),				{ false,	UseTagType::V6Tag,			ProcessEnchantments<MU8RAW("Enchantments")> } },
		{ MU8STR("minecraft:stored_enchantments"),		{ false,	UseTagType::V6Tag,			ProcessEnchantments<MU8RAW("StoredEnchantments")> } },
		{ MU8STR("minecraft:unbreakable"),				{ false,	UseTagType::V6Tag,			ProcessUnbreakable<MU8RAW("Unbreakable")> } },
		{ MU8STR("minecraft:can_break"),				{ false,	UseTagType::V6Tag,			ProcessCanDo<MU8RAW("CanDestroy"), false> } },
		{ MU8STR("minecraft:can_place_on"),				{ false,	UseTagType::V6Tag,			ProcessCanDo<MU8RAW("CanPlaceOn"), true> } },

		{ MU8STR("minecraft:attribute_modifiers"),		{ false,	UseTagType::V6Tag,			ProcessAttributeModifiers } },
		{ MU8STR("minecraft:custom_data"),				{ false,	UseTagType::V6Tag,			ProcessCustomData } },
		{ MU8STR("minecraft:lodestone_tracker"),		{ false,	UseTagType::V6Tag,			ProcessLodestoneTracker } },
		{ MU8STR("minecraft:potion_contents"),			{ false,	UseTagType::V6Tag,			ProcessPotionContents } },
		{ MU8STR("minecraft:writable_book_content"),	{ false,	UseTagType::V6Tag,			ProcessWritableBookContent } },
		{ MU8STR("minecraft:written_book_content"),		{ false,	UseTagType::V6Tag,			ProcessWrittenBookContent } },
		{ MU8STR("minecraft:bucket_entity_data"),		{ false,	UseTagType::V6Tag,			ProcessBucketEntityData } },
		//{ MU8STR("minecraft:tooltip_display"),			{ false,	UseTagType::V6Tag,			//TODO } },


		{ MU8STR("minecraft:tropical_fish/pattern"),	{ false,	UseTagType::V6Tag,			ProcessTropicalFishData } },
		{ MU8STR("minecraft:tropical_fish/base_color"),	{ false,	UseTagType::V6Tag,			ProcessTropicalFishData } },
		{ MU8STR("minecraft:tropical_fish/pattern_color"),{ false,	UseTagType::V6Tag,			ProcessTropicalFishData } },


		{ MU8STR("minecraft:map_color"),				{ false,	UseTagType::DisplayTag,		RenameOnly<MU8RAW("MapColor")> } },
		{ MU8STR("minecraft:dyed_color"),				{ false,	UseTagType::DisplayTag,		RenameAndProcess<MU8RAW("color"),	ProcessDyedColor> } },
		{ MU8STR("minecraft:lore"),						{ false,	UseTagType::DisplayTag,		RenameAndProcess<MU8RAW("Lore"),	ProcessTextComponentListTag> } },
		{ MU8STR("minecraft:custom_name"),				{ false,	UseTagType::DisplayTag,		RenameAndProcess<MU8RAW("Name"),	ProcessTextComponentTag> } },
		//{ MU8STR("minecraft:item_name"),				{ false,	UseTagType::DisplayTag,		RenameAndProcess<MU8RAW("Name"),	ProcessTextComponentTag> } },


		{ MU8STR("minecraft:block_entity_data"),		{ false,	UseTagType::BlockEntityTag,	ProcessBlockEntityData } },



		{ MU8STR("minecraft:charged_projectiles"),		{ false,	UseTagType::V6Tag,
			+[](const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutByte(MU8STR("Charged"), 1);//boolean=true
				RenameAndProcess<MU8RAW("ChargedProjectiles"), ProcessChargedProjectile>(strV7TagKey, nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
			}}
		},



		{ MU8STR("minecraft:banner_patterns"),			{ false,	UseTagType::BlockEntityTag,
			+[](const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutString(MU8STR("id"), MU8STR("minecraft:banner"));
				RenameAndProcess<MU8RAW("Patterns"), ProcessPatterns>(strV7TagKey, nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
			}}
		},
		{ MU8STR("minecraft:bees"),						{ true,		UseTagType::BlockEntityTag,
			+[](const NBT_Type::String &strItemId, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutString(MU8STR("id"), strItemId);
				RenameAndProcess<MU8RAW("Bees"), ProcessBees>(MU8STR(""), nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
			}}
		},
		{ MU8STR("minecraft:container"),				{ true,		UseTagType::BlockEntityTag,
			+[](const NBT_Type::String &strItemId, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				if (strItemId.find(MU8STR("decorated_pot")) != strItemId.npos)
				{
					RenameAndProcess<MU8RAW("item"), ProcessSingleItemNested>(MU8STR(""), nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
				}
				else
				{
					RenameAndProcess<MU8RAW("Items"), ProcessItemsNested>(MU8STR(""), nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
				}

				bool bShulker = strItemId.find(MU8STR("shulker")) != strItemId.npos;
				cpdV6TagData.PutString(MU8STR("id"), bShulker ? MU8STR("minecraft:shulker_box") : strItemId);
			}}
		},
		{ MU8STR("minecraft:container_loot"),			{ true,		UseTagType::BlockEntityTag,
			+[](const NBT_Type::String &strItemId, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutString(MU8STR("id"), strItemId);
				RenameAndProcess<MU8RAW("LootTable"), ProcessLootTable>(MU8STR(""), nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
			}}
		},
		{ MU8STR("minecraft:lock"),						{ true,		UseTagType::BlockEntityTag,
			+[](const NBT_Type::String &strItemId, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutString(MU8STR("id"), strItemId);
				cpdV6TagData.Put(MU8STR("Lock"), std::move(nodeV7TagVal));
			}}
		},
		{ MU8STR("minecraft:pot_decorations"),			{ true,		UseTagType::BlockEntityTag,
			+[](const NBT_Type::String &strItemId, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutString(MU8STR("id"), strItemId);
				RenameOnly<MU8RAW("sherds")>(MU8STR(""), nodeV7TagVal, cpdV6TagData, iV7McDataVersion);
			}}
		},
	};

	NBT_Type::Compound cpdBlockEntityTag;
	NBT_Type::Compound cpdDisplayTag;

	for (auto &[strV7Key, strV7Val] : cpdV7Tag)
	{
		//查找是否有匹配的处理过程
		auto itFind = mapProcess.find(strV7Key);
		if (itFind == mapProcess.end())
		{
			//不匹配直接移动处理
			cpdV6Tag.Put(strV7Key, std::move(strV7Val));
			continue;
		}

		//进行处理
		auto &mapVal = itFind->second;
		switch (mapVal.enUseTagType)
		{
		default:
		case UseTagType::V6Tag:
			mapVal.funcProcess(mapVal.bUseItemId ? strItemId : strV7Key, strV7Val, cpdV6Tag, iV7McDataVersion);
			break;
		case UseTagType::BlockEntityTag:
			mapVal.funcProcess(mapVal.bUseItemId ? strItemId : strV7Key, strV7Val, cpdBlockEntityTag, iV7McDataVersion);
			break;
		case UseTagType::DisplayTag:
			mapVal.funcProcess(mapVal.bUseItemId ? strItemId : strV7Key, strV7Val, cpdDisplayTag, iV7McDataVersion);
			break;
		}
	}

	if (!cpdBlockEntityTag.Empty())
	{
		cpdV6Tag.PutCompound(MU8STR("BlockEntityTag"), std::move(cpdBlockEntityTag));
	}

	if (!cpdDisplayTag.Empty())
	{
		cpdV6Tag.PutCompound(MU8STR("display"), std::move(cpdDisplayTag));
	}

	return;
}

void ProcessComponentsTag(NBT_Type::Compound &cpdV7Tag,
                          const NBT_Type::String &strItemId,
                          NBT_Type::Compound &cpdV6Tag,
                          const NBT_Type::Int iV7McDataVersion)
{
	// ---------- 上下文能力 ----------
	using ItemIdSlot = ContextSlot<const NBT_Type::String *>;
	using RItemId = Read<ItemIdSlot>;

	using BlockEntitySlot = ContextSlot < NBT_Type::Compound, CompoundCommit<MU8RAW("BlockEntityTag")>{}> ;
	using DisplaySlot = ContextSlot < NBT_Type::Compound, CompoundCommit<MU8RAW("display")>{}> ;

	using Ctx           = MappingContext<ItemIdSlot, BlockEntitySlot, DisplaySlot>;
	using CompRules     = Rules<Ctx>;
	using CompMapping   = TagMapping<CompRules::FuncPointer, Ctx>;
	using R             = CompRules;

	// ---------- 映射表 ----------
	const static CompMapping mapProcess =
	{
		// ===== 直接写入 V6 根节点 =====
		{ MU8STRV("minecraft:block_state"),				&R::RenameMove<MU8RAW("BlockStateTag")> },
		{ MU8STRV("minecraft:instrument"),				&R::RenameMove<MU8RAW("instrument")> },
		{ MU8STRV("minecraft:map_id"),					&R::RenameMove<MU8RAW("map")> },
		{ MU8STRV("minecraft:recipes"),					&R::RenameMove<MU8RAW("Recipes")> },
		{ MU8STRV("minecraft:suspicious_stew_effects"),	&R::RenameMove<MU8RAW("effects")> },
		{ MU8STRV("minecraft:trim"),					&R::RenameMove<MU8RAW("Trim")> },
		{ MU8STRV("minecraft:custom_model_data"),		&R::RenameMove<MU8RAW("CustomModelData")> },
		{ MU8STRV("minecraft:damage"),					&R::RenameMove<MU8RAW("Damage")> },
		{ MU8STRV("minecraft:debug_stick_state"),		&R::RenameMove<MU8RAW("DebugProperty")> },
		{ MU8STRV("minecraft:note_block_sound"),		&R::RenameMove<MU8RAW("note_block_sound")> },
		{ MU8STRV("minecraft:repair_cost"),				&R::RenameMove<MU8RAW("RepairCost")> },

		{ MU8STRV("minecraft:bundle_contents"),			&R::RenameTransfer<MU8RAW("Items"),			ProcessItems> },
		{ MU8STRV("minecraft:entity_data"),				&R::RenameTransfer<MU8RAW("EntityTag"),		ProcessEntityTag> },
		{ MU8STRV("minecraft:firework_explosion"),		&R::RenameTransfer<MU8RAW("Explosion"),		ProcessFireworkExplosion> },
		{ MU8STRV("minecraft:fireworks"),				&R::RenameTransfer<MU8RAW("Fireworks"),		ProcessFireworks> },
		{ MU8STRV("minecraft:map_decorations"),			&R::RenameTransfer<MU8RAW("Decorations"),	ProcessMapDecorations> },
		{ MU8STRV("minecraft:profile"),					&R::RenameTransfer<MU8RAW("SkullOwner"),	ProcessSkullProfile> },
		{ MU8STRV("minecraft:axolotl/variant"),			&R::RenameTransfer<MU8RAW("Variant"),		ProcessAxolotlVariant> },

		{ MU8STRV("minecraft:enchantments"),			&R::Legacy<ProcessEnchantments<MU8RAW("Enchantments")>> },
		{ MU8STRV("minecraft:stored_enchantments"),		&R::Legacy<ProcessEnchantments<MU8RAW("StoredEnchantments")>> },
		{ MU8STRV("minecraft:unbreakable"),				&R::Legacy<ProcessUnbreakable<MU8RAW("Unbreakable")>> },
		{ MU8STRV("minecraft:can_break"),				&R::Legacy<ProcessCanDo<MU8RAW("CanDestroy"), false>> },
		{ MU8STRV("minecraft:can_place_on"),			&R::Legacy<ProcessCanDo<MU8RAW("CanPlaceOn"), true>> },

		{ MU8STRV("minecraft:attribute_modifiers"),		&R::Legacy<ProcessAttributeModifiers> },
		{ MU8STRV("minecraft:custom_data"),				&R::Legacy<ProcessCustomData> },
		{ MU8STRV("minecraft:lodestone_tracker"),		&R::Legacy<ProcessLodestoneTracker> },
		{ MU8STRV("minecraft:potion_contents"),			&R::Legacy<ProcessPotionContents> },
		{ MU8STRV("minecraft:writable_book_content"),	&R::Legacy<ProcessWritableBookContent> },
		{ MU8STRV("minecraft:written_book_content"),	&R::Legacy<ProcessWrittenBookContent> },
		{ MU8STRV("minecraft:bucket_entity_data"),		&R::Legacy<ProcessBucketEntityData> },
		//{ MU8STRV("minecraft:tooltip_display"),		// TODO },

		{ MU8STRV("minecraft:tropical_fish/pattern"),		&R::Legacy<ProcessTropicalFishData> },
		{ MU8STRV("minecraft:tropical_fish/base_color"),	&R::Legacy<ProcessTropicalFishData> },
		{ MU8STRV("minecraft:tropical_fish/pattern_color"),	&R::Legacy<ProcessTropicalFishData> },

		{ MU8STRV("minecraft:charged_projectiles"),
			&R::Inject
			<
				+[](NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, const NBT_Type::String &strV7Key, const NBT_Type::Int iMcVer) -> void
				{
				    cpdV6Val.PutByte(MU8STR("Charged"), 1);
				    RenameAndProcess<MU8RAW("ChargedProjectiles"), ProcessChargedProjectile>(
				        strV7Key, nodeV7Val, cpdV6Val, iMcVer);
				},
				WV6Parent,
				RKeyV7
			>
		},

		// ===== DisplayTag 目标 =====
		{ MU8STRV("minecraft:map_color"),		&R::Into<Write<DisplaySlot>, &R::RenameMove<MU8RAW("MapColor")>> },
		{ MU8STRV("minecraft:dyed_color"),		&R::Into<Write<DisplaySlot>, &R::RenameTransfer<MU8RAW("color"), ProcessDyedColor>> },
		{ MU8STRV("minecraft:lore"),			&R::Into<Write<DisplaySlot>, &R::RenameTransfer<MU8RAW("Lore"),   ProcessTextComponentListTag>> },
		{ MU8STRV("minecraft:custom_name"),		&R::Into<Write<DisplaySlot>, &R::RenameTransfer<MU8RAW("Name"),   ProcessTextComponentTag>> },

		// ===== BlockEntityTag 目标（不需要 itemId） =====
		{ MU8STRV("minecraft:block_entity_data"), &R::Into<Write<BlockEntitySlot>, &R::Legacy<ProcessBlockEntityData>> },
		{ MU8STRV("minecraft:banner_patterns"), &R::Into < Write<BlockEntitySlot>,
			&R::Inject <
			+[](NBT_Node &nodeV7Val, NBT_Type::Compound &cpdBlockEntity, const NBT_Type::String &strV7Key, const NBT_Type::Int iMcVer) -> void
			{
				cpdBlockEntity.PutString(MU8STR("id"), MU8STR("minecraft:banner"));
				RenameAndProcess<MU8RAW("Patterns"), ProcessPatterns>(
					strV7Key, nodeV7Val, cpdBlockEntity, iMcVer);
			}, WV6Parent, RKeyV7 >
		>
		},

		// ===== BlockEntityTag 目标（需要 itemId） =====
		{ MU8STRV("minecraft:bees"), &R::Into < Write<BlockEntitySlot>, &R::Inject <
		+[](NBT_Node &nodeV7Val, NBT_Type::Compound &cpdBlockEntity,
			 const NBT_Type::String &strItemId, const NBT_Type::Int iMcVer) -> void
		{
			cpdBlockEntity.PutString(MU8STR("id"), strItemId);
			RenameAndProcess<MU8RAW("Bees"), ProcessBees>(
				MU8STR(""), nodeV7Val, cpdBlockEntity, iMcVer);
		}, WV6Parent, RItemId >> },

		{ MU8STRV("minecraft:container"), &R::Into < Write<BlockEntitySlot>, &R::Inject <
			+[](NBT_Node &nodeV7Val, NBT_Type::Compound &cpdBlockEntity,
				 const NBT_Type::String &strItemId, const NBT_Type::Int iMcVer) -> void
			{
				if (strItemId.find(MU8STR("decorated_pot")) != strItemId.npos)
					RenameAndProcess<MU8RAW("item"), ProcessSingleItemNested>(
						MU8STR(""), nodeV7Val, cpdBlockEntity, iMcVer);
				else
					RenameAndProcess<MU8RAW("Items"), ProcessItemsNested>(
						MU8STR(""), nodeV7Val, cpdBlockEntity, iMcVer);
		
				const bool bShulker = strItemId.find(MU8STR("shulker")) != strItemId.npos;
				cpdBlockEntity.PutString(MU8STR("id"),
					bShulker ? MU8STR("minecraft:shulker_box") : strItemId);
			}, WV6Parent, RItemId >> },
		
		{ MU8STRV("minecraft:container_loot"), &R::Into < Write<BlockEntitySlot>, &R::Inject <
			+[](NBT_Node &nodeV7Val, NBT_Type::Compound &cpdBlockEntity,
				 const NBT_Type::String &strItemId, const NBT_Type::Int iMcVer) -> void
			{
				cpdBlockEntity.PutString(MU8STR("id"), strItemId);
				RenameAndProcess<MU8RAW("LootTable"), ProcessLootTable>(
					MU8STR(""), nodeV7Val, cpdBlockEntity, iMcVer);
			}, WV6Parent, RItemId >> },
		
		{ MU8STRV("minecraft:lock"), &R::Into < Write<BlockEntitySlot>, &R::Inject <
			+[](NBT_Node &nodeV7Val, NBT_Type::Compound &cpdBlockEntity,
				 const NBT_Type::String &strItemId, const NBT_Type::Int iMcVer) -> void
			{
				cpdBlockEntity.PutString(MU8STR("id"), strItemId);
				cpdBlockEntity.Put(MU8STR("Lock"), std::move(nodeV7Val));
			}, WV6Parent, RItemId >> },
		
		{ MU8STRV("minecraft:pot_decorations"), &R::Into < Write<BlockEntitySlot>, &R::Inject <
			+[](NBT_Node &nodeV7Val, NBT_Type::Compound &cpdBlockEntity,
				 const NBT_Type::String &strItemId, const NBT_Type::Int iMcVer) -> void
			{
				cpdBlockEntity.PutString(MU8STR("id"), strItemId);
				RenameOnly<MU8RAW("sherds")>(MU8STR(""), nodeV7Val, cpdBlockEntity, iMcVer);
			}, WV6Parent, RItemId >> },
	};

	Ctx ctx{};
	ctx.Value<ItemIdSlot>() = &strItemId;

	mapProcess.DoMapping(cpdV7Tag, cpdV6Tag, ctx, iV7McDataVersion);
}
