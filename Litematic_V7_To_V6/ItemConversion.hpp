#pragma once

#include "BaseConversion.hpp"
#include "ItemMappings.hpp"

template<HideFlag flag>
bool ProcessEnchantments(NBT_Type::Compound &cpdV7Tag, NBT_Type::List &listV6Tag, NBT_Type::Int& iHideFlags, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	NBT_Type::Compound *pEnchantments = NULL;

	if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)//1.21.4及之前，附魔在二级Compound："levels"中
	{
		TrySetHideFlags(cpdV7Tag, iHideFlags, flag);//尝试设置HideFlag

		auto *pLevels = cpdV7Tag.HasCompound(MU8STR("levels"));//只会在这
		if (pLevels == NULL)
		{
			return false;
		}

		pEnchantments = pLevels;
	}
	else//1.21.4之后，附魔在当前一级Compound中
	{
		pEnchantments = &cpdV7Tag;
	}

	for (auto &[strV7Key, nodeV7Val] : *pEnchantments)//*pEnchantments集合相当于列表，每个key是附魔，val是值
	{
		NBT_Type::Compound cpdV6Entry;

		//插入名称
		cpdV6Entry.PutString(MU8STR("id"), EnchantmentsIdMapping(strV7Key));

		//插入等级
		//新版本为Int，检查范围
		auto iLevel = nodeV7Val.IsInt() ? nodeV7Val.GetInt() : 1;
		iLevel = iLevel > NBT_Type::Short_Max ? NBT_Type::Short_Max : iLevel;
		iLevel = iLevel < NBT_Type::Short_Min ? NBT_Type::Short_Min : iLevel;
		//转换为老版本Short
		cpdV6Entry.PutShort(MU8STR("lvl"), (NBT_Type::Short)iLevel);

		//集合放入旧版列表
		listV6Tag.AddBackCompound(std::move(cpdV6Entry));
	}

	return true;
}

void ProcessEntityTag(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	ProcessEntity(cpdV7Tag, cpdV6Tag, iV7McDataVersion);//这个函数需要保持纯粹度，不可接入Process体系
}

void ProcessFireworkExplosion(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	(void)TryRenameTransfer<NBT_TAG::String, NBT_TAG::Byte>(
		cpdV7Tag, MU8STR("shape"),
		cpdV6Tag, MU8STR("Type"),
		TransferMapper<FireworkShapeMap>
	);

	auto IntListToIntArray =
	[](auto &list, auto &iarr)
	{
		for (auto &it : list)
		{
			auto *pInt = it.GetIfInt();
			if (pInt == NULL)
			{
				iarr.push_back({ 0 });//fallback
				continue;
			}

			iarr.push_back(*pInt);
		}

		return true;
	};

	(void)TryRenameTransfer<NBT_TAG::List, NBT_TAG::IntArray>(cpdV7Tag, MU8STR("colors"), cpdV6Tag, MU8STR("Colors"), IntListToIntArray);
	(void)TryRenameTransfer<NBT_TAG::List, NBT_TAG::IntArray>(cpdV7Tag, MU8STR("fade_colors"), cpdV6Tag, MU8STR("FadeColors"), IntListToIntArray);
	(void)TryRenameMove<NBT_TAG::Byte>(cpdV7Tag, MU8STR("has_trail"), cpdV6Tag, MU8STR("Trail"));
	(void)TryRenameMove<NBT_TAG::Byte>(cpdV7Tag, MU8STR("has_twinkle"), cpdV6Tag, MU8STR("Flicker"));

	return;
}

void ProcessFireworks(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	(void)TryRenameMove<NBT_TAG::Byte>(cpdV7Tag, MU8STR("flight_duration"), cpdV6Tag, MU8STR("Flight"), 0);

	(void)TryRenameTransfer<NBT_TAG::List, NBT_TAG::List>(
		cpdV7Tag, MU8STR("explosions"),
		cpdV6Tag, MU8STR("Explosions"),
		[&iV7McDataVersion](auto &listExpV7, auto &listExpV6)
		{
			TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
				listExpV7,
				listExpV6,
				[&iV7McDataVersion](auto &cpdV7Entry, auto &cpdV6Entry, size_t i)
				{
					return Invoker::Process<ProcessFireworkExplosion>(cpdV7Entry, cpdV6Entry, iV7McDataVersion) == ProcessResult::Done;
				}
			);

			return true;
		}
	);

	return;
}

void ProcessMapDecorations(NBT_Type::Compound &cpdV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	for (auto &[strV7Key, nodeV7Val] : cpdV7Tag)
	{
		if (!nodeV7Val.IsCompound())
		{
			continue;
		}

		auto &cpdV7Entry = nodeV7Val.GetCompound();
		auto &cpdV6Entry = listV6Tag.AddBackCompound({}).GetCompound();

		cpdV6Entry.PutString(MU8STR("id"), strV7Key);
		(void)TryRenameMove<NBT_TAG::Double>(cpdV7Entry, MU8STR("x"), cpdV6Entry, MU8STR("x"), 0.0);
		(void)TryRenameMove<NBT_TAG::Double>(cpdV7Entry, MU8STR("z"), cpdV6Entry, MU8STR("z"), 0.0);
		(void)TryRenameCast<NBT_TAG::Float, NBT_TAG::Double>(cpdV7Entry, MU8STR("rotation"), cpdV6Entry, MU8STR("rot"), 0.0);
		(void)TryRenameTransfer<NBT_TAG::String, NBT_TAG::Byte>(
			cpdV7Entry,MU8STR("type"),
			cpdV6Entry,MU8STR("type"),
			TransferMapper<DecorationTypeMap>,
			NBT_Type::Byte{ 0 }//fallback
		);
	}

	return;
}

void ProcessUnbreakable(NBT_Type::Compound &cpdV7Tag, NBT_Type::Byte &byteV6Tag, NBT_Type::Int &iHideFlags, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)// else -> empty compound
	{
		TrySetHideFlags(cpdV7Tag, iHideFlags, HideFlag::UNBREAKABLE);
	}
	
	//只要挂载了这个标签，也就是这个函数被调用则生效Unbreakable，
	//所以直接设置nodeV6Tag为boolean=true（也就是byte=1）
	byteV6Tag = 1;
}

void ProcessLodestoneTracker(NBT_Type::Compound &cpdV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	//与CustomData一致，数据存储在外面，但是名称有变化
	(void)TryRenameMove<NBT_TAG::Byte>(cpdV7TagVal, MU8STR("tracked"), cpdV6TagData, MU8STR("LodestoneTracked"));

	if (auto *pTarget = cpdV7TagVal.HasCompound(MU8STR("target")); pTarget != NULL)
	{
		(void)TryRenameMove<NBT_TAG::String>(*pTarget, MU8STR("dimension"), cpdV6TagData, MU8STR("LodestoneDimension"));
		(void)TryRenameTransfer<NBT_TAG::IntArray, NBT_TAG::Compound>(
			*pTarget, MU8STR("pos"),
			cpdV6TagData, MU8STR("LodestonePos"),
			[&](auto &iarrPos, auto &cpdPos)
			{
				return Invoker::Process<ProcessBlockPos>(iarrPos, cpdPos, iV7McDataVersion) == ProcessResult::Done;
			}
		);
	}

	return;
}

void CustomPotionEffects(const NBT_Type::Int iId, NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag)
{
	cpdV6Tag.PutInt(MU8STRV("Id"), iId);//低版本每一层都复用相同id

	(void)TryRenameMove<NBT_TAG::Byte>(cpdV7Tag, MU8STRV("amplifier"), cpdV6Tag, MU8STRV("Amplifier"));
	(void)TryRenameMove<NBT_TAG::Int>(cpdV7Tag, MU8STRV("duration"), cpdV6Tag, MU8STRV("Duration"));
	(void)TryRenameMove<NBT_TAG::Byte>(cpdV7Tag, MU8STRV("ambient"), cpdV6Tag, MU8STRV("Ambient"));//T/F
	(void)TryRenameMove<NBT_TAG::Byte>(cpdV7Tag, MU8STRV("show_particles"), cpdV6Tag, MU8STRV("ShowParticles"));//T/F
	(void)TryRenameMove<NBT_TAG::Byte>(cpdV7Tag, MU8STRV("show_icon"), cpdV6Tag, MU8STRV("ShowIcon"));//T/F

	(void)TryRenameTransfer<NBT_TAG::Compound,NBT_TAG::Compound>(//递归自身
		cpdV7Tag, MU8STRV("hidden_effect"),
		cpdV6Tag, MU8STRV("HiddenEffect"),
		[iId](auto &cpdV7Inner, auto &cpdV6Inner)
		{
			CustomPotionEffects(iId, cpdV7Inner, cpdV6Inner);
			return true;
		}
	);
}

void ProcessPotionContents(NBT_Type::Compound &cpdV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	(void)TryRenameMove<NBT_TAG::String>(cpdV7TagVal, MU8STR("potion"), cpdV6TagData, MU8STR("Potion"));
	(void)TryRenameMove<NBT_TAG::Int>(cpdV7TagVal, MU8STR("custom_color"), cpdV6TagData, MU8STR("CustomPotionColor"));
	(void)TryRenameTransfer<NBT_TAG::List, NBT_TAG::List>(
		cpdV7TagVal, MU8STR("custom_effects"),
		cpdV6TagData, MU8STR("CustomPotionEffects"),
		[&](auto &listV7, auto &listV6)
		{
			TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(//没有list长度相等要求（不是长度相关），错误的直接丢弃即可
				listV7,
				listV6,
				[&](auto &cpdV7Entry, auto &cpdV6Entry, size_t i)
				{
					NBT_Type::Int iId{ 0 };//default
					if (auto *pId = cpdV7Entry.HasString(MU8STRV("id")); pId != NULL)
					{
						iId = EffectIdMap(*pId);
					}

					//转换
					CustomPotionEffects(iId, cpdV7Entry, cpdV6Entry);

					return true;
				}
			);

			return true;
		}
	);

	return;
}

bool ProcessWritableBookContent(NBT_Type::Compound &cpdV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	auto *pPages = cpdV7TagVal.HasList(MU8STR("pages"));
	if (pPages == NULL)
	{
		return false;
	}

	NBT_Type::Compound cpdFilteredPages;
	NBT_Type::List listPages;

	TryTransferList(
		*pPages,
		listPages,
		[&](auto &nodePage, auto &nodeOut, size_t i)
		{
			if (nodePage.IsCompound())
			{
				//获取filtered与raw，filtered设置为页面号插入cpdFilteredPages，raw直接插入listPages尾部
				auto &cpdPage = nodePage.GetCompound();

				auto *pRaw = cpdPage.HasString(MU8STR("raw"));
				if (pRaw == NULL)//页面不可用
				{
					nodeOut.SetString({});
					return true;//未知页面保持页码
				}
				nodeOut.SetString(std::move(*pRaw));

				if (auto *pFiltered = cpdPage.HasString(MU8STR("filtered")); pFiltered != NULL)
				{
					auto strPageNum = MUTF8_Tool<uint8_t, char16_t, char>::U8ToMU8(std::to_string(i));
					cpdFilteredPages.PutString(strPageNum, std::move(*pFiltered));//页面号作为Key
				}

				return true;
			}
			else if (nodePage.IsString())
			{
				nodeOut = std::move(nodePage);//不解包为string然后再次封装成nbt_node，直接插入以减少开销
				return true;
			}
			else
			{
				nodeOut.SetString({});
				return true;//未知页面保持页码
			}
		}
	);

	if (!cpdFilteredPages.Empty())
	{
		cpdV6TagData.PutCompound(MU8STR("filtered_pages"), std::move(cpdFilteredPages));
	}
	if (!listPages.Empty())
	{
		cpdV6TagData.PutList(MU8STR("pages"), std::move(listPages));
	}

	return true;
}

void ProcessWrittenBookContent(NBT_Type::Compound &cpdV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	//处理书的信息
	auto &cpdBook = cpdV7TagVal;
	(void)TryMove<NBT_TAG::String>(cpdBook, cpdV6TagData, MU8STR("author"));

	if (auto *pTitle = cpdBook.Has(MU8STR("title")); pTitle != NULL)
	{
		if (pTitle->IsCompound())
		{
			auto &cpdTitle = pTitle->GetCompound();
			(void)TryRenameMove<NBT_TAG::String>(cpdTitle, MU8STR("raw"), cpdV6TagData, MU8STR("title"), MU8STR(""));//必选段
			(void)TryRenameMove<NBT_TAG::String>(cpdTitle, MU8STR("filtered"), cpdV6TagData, MU8STR("filtered_title"));//可选段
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

	(void)TryMove<NBT_TAG::Byte>(cpdBook, cpdV6TagData, MU8STR("resolved"));
	(void)TryMove<NBT_TAG::Int>(cpdBook, cpdV6TagData, MU8STR("generation"));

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
		if (Invoker::Process<ProcessWritableBookContent>(cpdV7TagVal, strV7TagKey, cpdV6TagData, iV7McDataVersion) == ProcessResult::Fail)
		{
			cpdV6TagData.Put(strV7TagKey, std::move(cpdV7TagVal));
		}
		return;
	}
	
	//组件格式，解析转换
	NBT_Type::List listV6Pages{};
	NBT_Type::Compound cpdV6Filtered{};
	NBT_Type::Int iPageIndex = -1;
	for (auto &page : *pPages)//此循环较为复杂，不做修改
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

	return;
}

void ProcessDyedColor(NBT_Node &nodeV7Tag, NBT_Type::Int &iV6Tag, NBT_Type::Int &iHideFlags, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	NBT_Node *pRGB = NULL;

	if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)
	{
		if (!nodeV7Tag.IsCompound())//1.21.4前必须是compound
		{
			iV6Tag = (16777215);//default
			return;
		}

		auto &cpdDyedColor = nodeV7Tag.GetCompound();

		pRGB = cpdDyedColor.Has(MU8STR("rgb"));//找到rgb字段
		TrySetHideFlags(cpdDyedColor, iHideFlags, HideFlag::DYED_COLOR);//可能隐藏，尝试设置flag
	}
	else
	{
		pRGB = &nodeV7Tag;//1.21.5起直接在根部
	}
	
	if (pRGB == NULL)
	{
		iV6Tag = (16777215);//default
		return;
	}

	//要么是Int，要么是列表，否则失败
	if (pRGB->IsInt())
	{
		iV6Tag = pRGB->GetInt();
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
			iV6Tag = 0xFF'FF'FF'FF;//default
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

		iV6Tag = iRGB;
	}
	else
	{
		iV6Tag = 16777215;//default
		return;
	}

	return;
}

//lore专用
bool ProcessTextComponentListTag(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	//1.21.4及以前无需修改（实际上1.21.4之前，虽然还是json字符串，但是内部部分key已经部分根据1.20.5+的nbt规则修改了，如果需要
	//严格映射，必须写json反解析器到nbt，然后重新递归传入ProcessTextComponent之类的例程，我*你*的mojang，劳资不搞了，此处直接忽略！
	if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)
	{
		return false;//走fallback原样返回
	}

	//1.21.4后修改
	TryTransferList<NBT_TAG::ENUM_END, NBT_TAG::String>(
		listV7Tag,
		listV6Tag,
		[&](auto &nodeText, auto &strText, size_t i)//node in，不会类型查找失败，fallback总是内部
		{
			if (!ProcessTextComponent(nodeText, strText, iV7McDataVersion))//目标只能是字符串，不论是str、cpd、list都直接序列化为字符串
			{
				strText = NBT_Type::String{};//语义改动，字符串列表不能回退入其它类型，否则会被包装，只能为空string（单一类型列表）才能保持原始类型。
			}

			return true;//success always
		}
	);

	return true;
}

void ProcessBlockEntityData(NBT_Type::Compound &cpdV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	ProcessTileEntity(cpdV7TagVal, cpdV6TagData, iV7McDataVersion);//直接转发转换到根
	return;
}

void ProcessAxolotlVariant(NBT_Type::String &strV7Tag, NBT_Type::Int &iV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	iV6Tag = AxolotlVariantMap(strV7Tag);
	return;
}

ProcessResult ProcessCustomModelData(NBT_Node &nodeV7Tag, NBT_Type::Int &iV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	if (nodeV7Tag.IsInt())//高版本也可以是Int，如果不是低版本无法识别，丢弃即可
	{
		iV6Tag = nodeV7Tag.GetInt();
		return ProcessResult::Done;
	}
	else
	{
		return ProcessResult::Drop;
	}
}

void ProcessEffects(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
		listV7Tag,
		listV6Tag,
		[&](auto &cpdV7Entry, auto &cpdV6Entry, size_t i)
		{
			(void)TryRenameTransfer<NBT_TAG::String, NBT_TAG::Int>(
				cpdV7Entry, MU8STRV("id"),
				cpdV6Entry, MU8STRV("EffectId"),
				TransferMapper<EffectIdMap>
			);

			(void)TryRenameMove<NBT_TAG::Int>(
				cpdV7Entry, MU8STRV("duration"),
				cpdV6Entry, MU8STRV("EffectDuration"),
				NBT_Type::Int{ 160 }//default
			);

			return true;
		}
	);

	return;
}

void ProcessBucketEntityData(NBT_Type::Compound &cpdV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	ProcessEntity(cpdV7TagVal, cpdV6TagData, iV7McDataVersion);//直接转换到根
	return;
}

template<HideFlag flag>
void ProcessHideFlagsSet(NBT_Type::Compound &cpdV7TagVal, NBT_Type::Int &iHideFlags, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)//设置flag（1.21.5起修改）
	{
		iHideFlags |= (std::underlying_type_t<HideFlag>)flag;
	}
	//别跟我说大于这个版本还能有这个东西，正常情况下都不应该被调用，字段更高版本不存在，不写 assert 了，this is 软错误 ignore 即可
	return;//无字段，仅用于设置hideflag
}

void ProcessTooltipDisplay(NBT_Type::Compound &cpdV7TagVal, NBT_Type::Int &iHideFlags, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)
	{
		//???WTF???
		return;//ignore
	}

	if (auto *pHideAll = cpdV7TagVal.HasByte(MU8STRV("hide_tooltip")); pHideAll != NULL)
	{
		if (*pHideAll != 0)//bool
		{
			iHideFlags = 255;//set all bits
			return;
		}
	}

	auto *pHiddenComponents = cpdV7TagVal.HasList(MU8STRV("hidden_components"));
	if (pHiddenComponents == NULL)
	{
		return;
	}

	for (auto &itHidden : *pHiddenComponents)
	{
		if (!itHidden.IsString())
		{
			continue;//ignore skip
		}

		//mapped hidden str to hide flags
		iHideFlags |= (std::underlying_type_t<HideFlag>)HideFlagsMapping(itHidden.GetString());
	}

	return;
}

bool ProcessTropicalFishData(NBT_Type::String &strV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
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
		return false;
	}

	//如果没有则插入，否则返回引用
	auto &iBucketVariantTag = cpdV6TagData.TryPutInt(MU8STR("BucketVariantTag"), 0).first->second.GetInt();

	using UINT = std::make_unsigned_t<NBT_Type::Int>;
	switch (itFind->second)
	{
	case Process::Pattern://低2byte
		iBucketVariantTag |= ((UINT)TropicalFishPatternMap(strV7TagVal) & 0xFF'FFu) << 0;
		break;
	case Process::BaseColor://第3byte
		iBucketVariantTag |= ((UINT)DyeColorMap(strV7TagVal) & 0xFFu) << 16;
		break;
	case Process::PatternColor://第4byte
		iBucketVariantTag |= ((UINT)DyeColorMap(strV7TagVal) & 0xFFu) << 24;
		break;
	}

	return true;
}

void ProcessItemComponentsAndMappingItemId(NBT_Type::Compound &cpdV7Item, NBT_Type::Compound &cpdV6Item, NBT_Type::String &strItemId, const NBT_Type::Int iV7McDataVersion)
{
	(void)TryRenameTransfer<NBT_TAG::Compound, NBT_TAG::Compound>(
		cpdV7Item, MU8STR("components"),
		cpdV6Item, MU8STR("tag"),
		[&](auto &cpdV7Tag, auto &cpdV6Tag)
		{
			ProcessComponentsTag(cpdV7Tag, cpdV6Tag, strItemId, iV7McDataVersion);
			return true;
		}
	);

	//映射物品ID
	(void)ItemIdMap(strItemId, strItemId, iV7McDataVersion);
	return;
}

void ProcessChargedProjectile(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
		listV7Tag,
		listV6Tag,
		[&](auto &cpdV7Entry, auto &cpdV6Item, size_t i)
		{
			auto *pItemId = TryMove<NBT_TAG::String>(cpdV7Entry, cpdV6Item, MU8STR("id"));
			if (pItemId == NULL)
			{
				return false;
			}

			(void)TryRenameCast<NBT_TAG::Int, NBT_TAG::Byte>(cpdV7Entry, MU8STR("count"), cpdV6Item, MU8STR("Count"), 1);

			ProcessItemComponentsAndMappingItemId(cpdV7Entry, cpdV6Item, pItemId->GetString(), iV7McDataVersion);

			return true;
		}
	);

	return;
}

void ProcessLootTable(NBT_Type::Compound &cpdV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	(void)TryRenameMove<NBT_TAG::String>(cpdV7TagVal, MU8STR("loot_table"), cpdV6TagData, MU8STR("LootTable"));
	(void)TryRenameMove<NBT_TAG::Long>(cpdV7TagVal, MU8STR("seed"), cpdV6TagData, MU8STR("LootTableSeed"));

	return;
}

void ProcessTrim(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, NBT_Type::Int &iHideFlags, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)
	{
		TrySetHideFlags(cpdV7Tag, iHideFlags, HideFlag::UPGRADES);//可能隐藏，尝试设置flag
	}

	cpdV6Tag = std::move(cpdV7Tag);//直接转移即可，只是为了设置一下flag，多余的show_in_tooltip如果存在也会被忽略，无影响
}

void ProcessItems(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	NBT_Type::Byte bSlot = -1;//槽位计数，用于默认值修复
	TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
		listV7Tag,
		listV6Tag,
		[&](auto &cpdV7Entry, auto &cpdV6Item, size_t i)
		{
			auto *pItemId = TryMove<NBT_TAG::String>(cpdV7Entry, cpdV6Item, MU8STR("id"));
			if (pItemId == NULL)
			{
				return false;
			}

			(void)TryRenameCast<NBT_TAG::Int, NBT_TAG::Byte>(cpdV7Entry, MU8STR("count"), cpdV6Item, MU8STR("Count"), 1);
			(void)TryRenameMove<NBT_TAG::Byte>(cpdV7Entry, MU8STR("Slot"), cpdV6Item, MU8STR("Slot"), ++bSlot);

			ProcessItemComponentsAndMappingItemId(cpdV7Entry, cpdV6Item, pItemId->GetString(), iV7McDataVersion);

			return true;
		}
	);

	return;
}

void ProcessItemsNested(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	NBT_Type::Byte bSlot = -1;//槽位计数，用于默认值修复
	TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
		listV7Tag,
		listV6Tag,
		[&](auto &cpdV7Entry, auto &cpdV6Item, size_t i)
		{
			//查找物品组件
			auto *pV7Item = cpdV7Entry.HasCompound(MU8STR("item"));
			if (pV7Item == NULL)
			{
				return false;
			}

			auto &cpdV7Item = *pV7Item;

			//无id视为空物品
			auto *pItemId = TryMove<NBT_TAG::String>(cpdV7Item, cpdV6Item, MU8STR("id"));
			if (pItemId == NULL)
			{
				return false;
			}

			//依次插入Count和Slot
			(void)TryRenameCast<NBT_TAG::Int, NBT_TAG::Byte>(cpdV7Item, MU8STR("count"), cpdV6Item, MU8STR("Count"), 1);//至少要有1个
			(void)TryRenameCast<NBT_TAG::Int, NBT_TAG::Byte>(cpdV7Entry, MU8STR("slot"), cpdV6Item, MU8STR("Slot"), ++bSlot);//获取外层槽位，如果不存在则使用修复值

			//递归转换tag
			ProcessItemComponentsAndMappingItemId(cpdV7Item, cpdV6Item, pItemId->GetString(), iV7McDataVersion);
			return true;
		}
	);

	return;
}

bool ProcessSingleItem(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	auto *pItemId = TryMove<NBT_TAG::String>(cpdV7Tag, cpdV6Tag, MU8STR("id"));
	if (pItemId == NULL)
	{
		return false;
	}

	(void)TryRenameCast<NBT_TAG::Int, NBT_TAG::Byte>(cpdV7Tag, MU8STR("count"), cpdV6Tag, MU8STR("Count"), 1);

	ProcessItemComponentsAndMappingItemId(cpdV7Tag, cpdV6Tag, pItemId->GetString(), iV7McDataVersion);

	return true;
}

//套了一层item而已，解出来使用ProcessSingleItem处理
bool ProcessSingleItemNested(NBT_Type::List &listV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	if (listV7Tag.Empty())
	{
		return false;
	}

	auto *pV7Entry = listV7Tag.FrontIfCompound();
	if (pV7Entry == NULL)
	{
		return false;
	}

	//低版本不存在，无用
	//auto iSlot = CopyOrElse(pV7Entry->HasInt(MU8STR("slot")), 0);//理论上必须存在且为0，不做验证，注释中的CopyOrElse已被删除，等效于判断NULL则替换为0，否则返回原始值
	auto *pV7Item = pV7Entry->HasCompound(MU8STR("item"));
	if (pV7Item == NULL)
	{
		return false;
	}

	Invoker::ProcessOrMove<ProcessSingleItem>(*pV7Item, cpdV6Tag, iV7McDataVersion);
	return true;
}

[[nodiscard]]
NBT_Node *ProcessItemModifiers(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion)
{
	(void)TryRenameMove<NBT_TAG::Double>(cpdV7Tag, MU8STRV("amount"), cpdV6Tag, MU8STRV("Amount"));

	(void)TryRenameTransfer<NBT_TAG::String, NBT_TAG::String>(
		cpdV7Tag, MU8STRV("type"),
		cpdV6Tag, MU8STRV("AttributeName"),
		TransferMapper<AttributeNameMap<NBT_Type::String>, true>//老版本也需映射（1.21.2前有修改minecraft:generic.jump_strength，剩下查找失败自动透传）
	);

	if (iV7McDataVersion >= MC_1_21_0_MINECRAFT_DATA_VERSION)
	{
		if (auto *pId = cpdV7Tag.HasString(MU8STRV("id")); pId != NULL)
		{
			static const NBT_Type::String strEmpty = MU8STR("");//空str占位符，全局静态减少重复构建开销，复用Entity的转换
			AttributeInfo info = AttributeInfoMap(*pId, strEmpty);

			if (info.bIsRandomUuid)
			{
				cpdV6Tag.PutString(MU8STRV("Name"), std::move(info.name));//name被映射，uuid随机生成
				UUID uuid = NameUuidFromBytes(pId->data(), pId->size());//从原始id生成uuid，确定值
				cpdV6Tag.PutIntArray(MU8STRV("UUID"), UUID2IntArray(uuid));//放入uuid
			}
			else
			{
				cpdV6Tag.PutString(MU8STRV("Name"), std::move(*pId));//uuid被映射，name直接消费
				cpdV6Tag.PutIntArray(MU8STRV("UUID"), UUID2IntArray(info.uuid));//放入映射uuid
			}
		}
	}
	else
	{
		(void)TryRenameMove<NBT_TAG::String>(cpdV7Tag, MU8STRV("name"), cpdV6Tag, MU8STRV("Name"));
		(void)TryRenameMove<NBT_TAG::IntArray>(cpdV7Tag, MU8STRV("uuid"), cpdV6Tag, MU8STRV("UUID"));
	}

	(void)TryRenameTransfer<NBT_TAG::String, NBT_TAG::Int>(
		cpdV7Tag, MU8STRV("operation"),
		cpdV6Tag, MU8STRV("Operation"),
		TransferMapper<AttributeOperationMap>
	);

	return TryRenameMove<NBT_TAG::String>(cpdV7Tag, MU8STRV("slot"), cpdV6Tag, MU8STRV("Slot"));
}

//MU8RAW("AttributeModifiers")
ProcessResult ProcessAttributeModifiers(NBT_Node &nodeV7Tag, NBT_Type::List &listV6Tag, NBT_Type::Int &iHideFlags, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	NBT_Type::List *pModifiers = NULL;

	if (nodeV7Tag.IsCompound())
	{
		auto &cpdV7 = nodeV7Tag.GetCompound();
		pModifiers = cpdV7.HasList(MU8STRV("modifiers"));

		if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)
		{
			TrySetHideFlags(cpdV7, iHideFlags, HideFlag::MODIFIERS);//可能隐藏，尝试设置flag
		}
	}
	else if (nodeV7Tag.IsList())//列表show默认true，无需设置hide flag
	{
		pModifiers = &nodeV7Tag.GetList();//直接list相当于modifiers直接挂在attribute_modifiers下，并且总是no hide
	}

	if (pModifiers == NULL)
	{
		return ProcessResult::Fail;
	}

	TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
		*pModifiers,
		listV6Tag,
		[&](auto &cpdV7, auto &cpdV6, size_t i)
		{
			auto *pstrSlot = ProcessItemModifiers(cpdV7, cpdV6, iV7McDataVersion);
			if (pstrSlot == NULL)
			{
				return true;//没有，直接caru
			}

			auto &strSlot = pstrSlot->GetString();
			if (strSlot == MU8STRV("any"))
			{
				cpdV6.Remove(MU8STRV("Slot"));//删除等效于any
				return true;//删除，过
			}
			else if (strSlot == MU8STRV("hand"))//转换为两个
			{
				strSlot = MU8STR("mainhand");
				listV6Tag.AddBackCompound(cpdV6);//拷贝插入第一个
				strSlot = MU8STR("offhand");
				listV6Tag.AddBackCompound(std::move(cpdV6));//移动插入第二个

				return false;//直接插入目标列表，要求框架丢弃即可
			}
			else if (strSlot == MU8STRV("armor"))//转换为4个
			{
				strSlot = MU8STR("feet");
				listV6Tag.AddBackCompound(cpdV6);//拷贝插入第一个
				strSlot = MU8STR("legs");
				listV6Tag.AddBackCompound(cpdV6);//拷贝插入第二个
				strSlot = MU8STR("chest");
				listV6Tag.AddBackCompound(cpdV6);//拷贝插入第三个
				strSlot = MU8STR("head");
				listV6Tag.AddBackCompound(std::move(cpdV6));//移动插入第四个

				return false;//直接插入目标列表，要求框架丢弃即可
			}
			else//其它，直接插入，非法值保留让mc自行回退
			{
				return true;
			}
		}
	);

	return listV6Tag.Empty() ? ProcessResult::Drop : ProcessResult::Done;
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


	//附加到每个后面
	for (auto &it : listBlockPredicateString)
	{
		it.GetString() += strTmp;
	}

	return listBlockPredicateString;
}

template<bool IsPlace>
ProcessResult ProcessCanDo(NBT_Node &nodeV7Tag, NBT_Type::List &listV6Tag, NBT_Type::Int &iHideFlags, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	if (iV7McDataVersion > MC_1_21_4_MINECRAFT_DATA_VERSION)//1.21.5+
	{
		//可以是Compound
		if (nodeV7Tag.IsCompound())
		{
			auto &cpdPredicate = nodeV7Tag.GetCompound();
			listV6Tag = BlockPredicateComponent2StringList(cpdPredicate);
			return ProcessResult::Done;
		}
		else if (nodeV7Tag.IsList())//或者list
		{
			for (auto &it : nodeV7Tag.GetList())
			{
				if (!it.IsCompound())//每个都必须是compound
				{
					continue;
				}
				auto &cpdPredicate = it.GetCompound();
				listV6Tag.Merge(BlockPredicateComponent2StringList(cpdPredicate));
			}
			return ProcessResult::Done;
		}
		else
		{
			return ProcessResult::Fail;
		}
	}
	else//1.20.5 – 1.21.4
	{
		//只能是Compound
		if (!nodeV7Tag.IsCompound())
		{
			return ProcessResult::Fail;
		}

		auto &cpdV7 = nodeV7Tag.GetCompound();

		//尝试hide flag
		TrySetHideFlags(cpdV7, iHideFlags, IsPlace ? HideFlag::CAN_PLACE : HideFlag::CAN_DESTROY);

		//内含List
		auto *pPredicates = cpdV7.HasList(MU8STRV("predicates"));
		if (pPredicates == NULL)
		{
			return ProcessResult::Drop;//空，丢弃忽略即可
		}

		for (auto &it : *pPredicates)
		{
			if (!it.IsCompound())//每个都必须是compound
			{
				continue;
			}
			auto &cpdPredicate = it.GetCompound();
			listV6Tag.Merge(BlockPredicateComponent2StringList(cpdPredicate));
		}

		return ProcessResult::Done;
	}
}

ProcessResult ProcessSherds(NBT_Node &nodeV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	if (iV7McDataVersion < MC_26_3_MINECRAFT_DATA_VERSION)
	{
		if (!nodeV7Tag.IsList())
		{
			return ProcessResult::Drop;
		}
		
		listV6Tag = std::move(nodeV7Tag.GetList());
		return ProcessResult::Done;
	}

	if (!nodeV7Tag.IsCompound())
	{
		return ProcessResult::Drop;
	}

	auto &cpdV7Tag = nodeV7Tag.GetCompound();

	auto GetSherdId =
	[&cpdV7Tag](NBT_Type::String::View strvSide) -> NBT_Type::String::View
	{
		auto *pSide = cpdV7Tag.HasCompound(strvSide);
		if (pSide == NULL)
		{
			return MU8STRV("minecraft:brick");//切记返回View而非str
		}

		auto *pId = pSide->HasString(MU8STRV("id"));
		if (pId == NULL)
		{
			return MU8STRV("minecraft:brick");//切记返回View而非str
		}

		return NBT_Type::String::View{ *pId };//不会悬垂，此处从HasString得到的引用，pSide属于cpdV7Tag属于外部持久作用域，绑定为view没问题
	};

	listV6Tag.AddBackString(GetSherdId(MU8STRV("back")));
	listV6Tag.AddBackString(GetSherdId(MU8STRV("left")));
	listV6Tag.AddBackString(GetSherdId(MU8STRV("right")));
	listV6Tag.AddBackString(GetSherdId(MU8STRV("front")));

	return ProcessResult::Done;
}

void ProcessBaseColor(NBT_Type::String &strV7Tag, NBT_Type::Int &iV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	iV6Tag = DyeColorMap(strV7Tag);
	return;
}


void MergeMissing(NBT_Type::Compound &cpdDst, NBT_Type::Compound &&cpdSrc)
{
	//仅针对主键不存在的部分合并，如果已存在尝试遍历递归合并，否则跳过，只合并Compound
	struct Ctx
	{
		NBT_Type::Compound *pcpdDst;
		NBT_Type::Compound *pcpdSrc;
	};

	std::vector<Ctx> stack{};
	stack.emplace_back(&cpdDst, &cpdSrc);

	while (!stack.empty())
	{
		Ctx ctx = std::move(stack.back());
		stack.pop_back();

		for (auto &[key, val] : *ctx.pcpdSrc)
		{
			auto *pDst = ctx.pcpdDst->Has(key);
			if (pDst == NULL)
			{
				ctx.pcpdDst->Put(key, std::move(val));//不存在，并入
				continue;
			}

			if (val.IsCompound() && pDst->IsCompound())//存在并且双方都是compound，统一入栈
			{
				stack.emplace_back(&pDst->GetCompound(), &val.GetCompound());
			}
		}
	}
}


//物品Tag处理
void ProcessComponentsTag(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::String &strItemId, const NBT_Type::Int iV7McDataVersion)
{
	//槽位声明
	using ItemIdSlot = ContextSlot<const NBT_Type::String &>;
	using BlockEntitySlot = ContextSlot<NBT_Type::Compound, CompoundCommit<MU8RAW("BlockEntityTag")>>;
	using DisplaySlot = ContextSlot<NBT_Type::Compound, CompoundCommit<MU8RAW("display")>>;
	using HideFlagsSlot = ContextSlot<NBT_Type::Int, NoZeroIntCommit<MU8RAW("HideFlags")>>;

	//读写代理
	using RItemId = Read<ItemIdSlot>;
	using WBlockEntity = Write<BlockEntitySlot>;
	using WDisplay = Write<DisplaySlot>;
	using WHideFlags = Write<HideFlagsSlot>;

	//上下文能力、规则注册、映射表
	using CompCtx = MappingContext<ItemIdSlot, BlockEntitySlot, DisplaySlot, HideFlagsSlot>;
	using CompRules = Rules<CompCtx>;
	using CompMapping = TagMapping<CompRules>;

	//规则简写代理
	using R = CompRules;

	const static CompMapping mapProcess =
	{
		{ MU8STR("minecraft:block_state"),				R::RenameMove<MU8RAW("BlockStateTag")> },
		{ MU8STR("minecraft:instrument"),				R::RenameMove<MU8RAW("instrument")> },
		{ MU8STR("minecraft:map_id"),					R::RenameMove<MU8RAW("map")> },
		{ MU8STR("minecraft:recipes"),					R::RenameMove<MU8RAW("Recipes")> },

		{ MU8STR("minecraft:damage"),					R::RenameMove<MU8RAW("Damage")> },
		{ MU8STR("minecraft:debug_stick_state"),		R::RenameMove<MU8RAW("DebugProperty")> },
		{ MU8STR("minecraft:repair_cost"),				R::RenameMove<MU8RAW("RepairCost")> },

		{ MU8STR("minecraft:bundle_contents"),			R::RenameTransfer<MU8RAW("Items"),				ProcessItems> },
		{ MU8STR("minecraft:entity_data"),				R::RenameTransfer<MU8RAW("EntityTag"),			ProcessEntityTag> },
		{ MU8STR("minecraft:firework_explosion"),		R::RenameTransfer<MU8RAW("Explosion"),			ProcessFireworkExplosion> },
		{ MU8STR("minecraft:fireworks"),				R::RenameTransfer<MU8RAW("Fireworks"),			ProcessFireworks> },
		{ MU8STR("minecraft:map_decorations"),			R::RenameTransfer<MU8RAW("Decorations"),		ProcessMapDecorations> },
		{ MU8STR("minecraft:profile"),					R::RenameTransfer<MU8RAW("SkullOwner"),			ProcessSkullProfile> },
		{ MU8STR("minecraft:axolotl/variant"),			R::RenameTransfer<MU8RAW("Variant"),			ProcessAxolotlVariant> },
		{ MU8STR("minecraft:custom_model_data"),		R::RenameTransfer<MU8RAW("CustomModelData"),	ProcessCustomModelData> },
		{ MU8STR("minecraft:suspicious_stew_effects"),	R::RenameTransfer<MU8RAW("Effects"),			ProcessEffects> },

		{ MU8STR("minecraft:trim"),						R::RenameTransfer<MU8RAW("Trim"),				ProcessTrim, WHideFlags> },
		{ MU8STR("minecraft:enchantments"),				R::RenameTransfer<MU8RAW("Enchantments"),		ProcessEnchantments<HideFlag::ENCHANTMENTS>, WHideFlags> },
		{ MU8STR("minecraft:stored_enchantments"),		R::RenameTransfer<MU8RAW("StoredEnchantments"),	ProcessEnchantments<HideFlag::ADDITIONAL>, WHideFlags> },
		{ MU8STR("minecraft:unbreakable"),				R::RenameTransfer<MU8RAW("Unbreakable"),		ProcessUnbreakable, WHideFlags> },
		{ MU8STR("minecraft:can_break"),				R::RenameTransfer<MU8RAW("CanDestroy"),			ProcessCanDo<false>, WHideFlags> },
		{ MU8STR("minecraft:can_place_on"),				R::RenameTransfer<MU8RAW("CanPlaceOn"),			ProcessCanDo<true>, WHideFlags> },
		{ MU8STR("minecraft:attribute_modifiers"),		R::RenameTransfer<MU8RAW("AttributeModifiers"), ProcessAttributeModifiers, WHideFlags> },
		

		{ MU8STR("minecraft:lodestone_tracker"),		R::Inject<ProcessLodestoneTracker, RV7Key, WV6Parent> },
		{ MU8STR("minecraft:potion_contents"),			R::Inject<ProcessPotionContents, RV7Key, WV6Parent> },
		{ MU8STR("minecraft:writable_book_content"),	R::Inject<ProcessWritableBookContent, RV7Key, WV6Parent> },
		{ MU8STR("minecraft:written_book_content"),		R::Inject<ProcessWrittenBookContent, RV7Key, WV6Parent> },
		{ MU8STR("minecraft:bucket_entity_data"),		R::Inject<ProcessBucketEntityData, RV7Key, WV6Parent> },
		{ MU8STR("minecraft:hide_additional_tooltip"),	R::Inject<ProcessHideFlagsSet<HideFlag::ADDITIONAL>, WHideFlags> },
		{ MU8STR("minecraft:hide_tooltip"),				R::Inject<ProcessHideFlagsSet<HideFlag::ALL>, WHideFlags> },//set all bits
		{ MU8STR("minecraft:tooltip_display"),			R::Inject<ProcessTooltipDisplay, WHideFlags> },


		{ MU8STR("minecraft:tropical_fish/pattern"),		R::Inject<ProcessTropicalFishData, RV7Key, WV6Parent> },
		{ MU8STR("minecraft:tropical_fish/base_color"),		R::Inject<ProcessTropicalFishData, RV7Key, WV6Parent> },
		{ MU8STR("minecraft:tropical_fish/pattern_color"),	R::Inject<ProcessTropicalFishData, RV7Key, WV6Parent> },


		{ MU8STR("minecraft:map_color"),				R::RenameMove<Into<WDisplay>, MU8RAW("MapColor")> },

		{ MU8STR("minecraft:dyed_color"),				R::RenameTransfer<Into<WDisplay>, MU8RAW("color"),	ProcessDyedColor, WHideFlags> },
		{ MU8STR("minecraft:lore"),						R::RenameTransfer<Into<WDisplay>, MU8RAW("Lore"),	ProcessTextComponentListTag> },
		{ MU8STR("minecraft:custom_name"),				R::RenameTransfer<Into<WDisplay>, MU8RAW("Name"),	ProcessTextComponentTag> },
		//{ MU8STR("minecraft:item_name"),				R::RenameTransfer<Into<WDisplay>, MU8RAW("Name"),	ProcessTextComponentTag> },//优先级低于custom_name，并且是数据包or命令orMod方式获得，如果作为custom_name的回退很麻烦（其实也不麻烦，新增Slot，最终合并写入即可），但是，懒得做，反正就丢了吧嘻嘻


		{ MU8STR("minecraft:pot_decorations"),			R::RenameTransfer<Into<WBlockEntity>,	MU8RAW("sherds"),	ProcessSherds> },
		{ MU8STR("minecraft:base_color"),				R::RenameTransfer<Into<WBlockEntity>,	MU8RAW("Base"),		ProcessBaseColor> },
		{ MU8STR("minecraft:banner_patterns"),			R::RenameTransfer<Into<WBlockEntity>,	MU8RAW("Patterns"),	ProcessPatterns> },
		{ MU8STR("minecraft:bees"),						R::RenameTransfer<Into<WBlockEntity>,	MU8RAW("Bees"),		ProcessBees> },

		{ MU8STR("minecraft:block_entity_data"),		R::Inject<Into<WBlockEntity>, ProcessBlockEntityData, RV7Key, WV6Parent> },
		{ MU8STR("minecraft:container_loot"),			R::Inject<Into<WBlockEntity>, ProcessLootTable, RV7Key, WV6Parent> },


		{ MU8STR("minecraft:charged_projectiles"),		R::Sequence<
			[](const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, CompCtx &ctx, const NBT_Type::Int iV7McDataVersion) -> void
			{
				cpdV6TagData.PutByte(MU8STR("Charged"), 1);//boolean=true
			},
			R::RenameTransfer<MU8RAW("ChargedProjectiles"), ProcessChargedProjectile>
			>
		},

		{ MU8STR("minecraft:note_block_sound"),			R::Inject<Into<WBlockEntity>,
			[](NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion, ProcessTag) -> void
			{
				cpdV6TagData.Put(MU8STR("note_block_sound"), std::move(nodeV7TagVal));
			}, WV6Parent>
		},

		{ MU8STR("minecraft:container"),				R::Inject<Into<WBlockEntity>,
			[](NBT_Node &nodeV7TagVal, const R::Runner &run, const NBT_Type::String &strItemId, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion, ProcessTag) -> void
			{
				if (strItemId.find(MU8STR("decorated_pot")) != strItemId.npos)
				{
					run.Call<R::RenameTransfer<MU8RAW("item"), ProcessSingleItemNested>>();
				}
				else
				{
					run.Call<R::RenameTransfer<MU8RAW("Items"), ProcessItemsNested>>();
				}
			}, RRunner, RItemId, WV6Parent>
		},

		{ MU8STR("minecraft:lock"),						R::Inject<Into<WBlockEntity>,
			[](NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion, ProcessTag) -> void
			{
				cpdV6TagData.Put(MU8STR("Lock"), std::move(nodeV7TagVal));
			}, WV6Parent>
		},

	};

	//首先摘除这东西
	NBT_Node nodeCustomData{ NBT_Type::End{} };
	if (auto *p = cpdV7Tag.HasCompound(MU8STRV("minecraft:custom_data")); p != NULL)
	{
		nodeCustomData = std::move(*p);
		cpdV7Tag.Remove(MU8STR("minecraft:custom_data"));
	}

	//映射
	CompCtx ctx{ strItemId, {}, {}, { 0 } };//绑定值
	mapProcess.DoMapping(cpdV7Tag, cpdV6Tag, ctx, iV7McDataVersion);

	//最终合并
	if (nodeCustomData.IsCompound())
	{
		MergeMissing(cpdV6Tag, std::move(nodeCustomData.GetCompound()));//递归合并不存在的部分
	}

	return;
}
