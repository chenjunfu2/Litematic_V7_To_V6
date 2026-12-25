#pragma once

#include "BaseConversion.hpp"
#include "EntityMappings.hpp"

#include <algorithm>

template<auto PosPerfix, uint8_t u8PosTypeIndex>
requires(IsMU8StringArray<decltype(PosPerfix)>)
consteval NBT_Type::String::View MakePosStr(void)
{
	if (u8PosTypeIndex >= 3)
	{
		throw std::out_of_range("u8PosTypeIndex out of range");
	}

	return MUTF8_Tool_Internal::ToStringView
	<
		[]() consteval -> auto
		{
			constexpr size_t szNewSize = PosPerfix.size() + 1;//PosPerfix 无0结尾字符串，加1预留
			std::array<MUTF8_Char_Type, szNewSize> strRet{};//0初始化
			std::ranges::copy(PosPerfix, &strRet[0]);//拷贝前面的部分
			strRet[szNewSize - 1] = MU8RAW("XYZ")[u8PosTypeIndex];//添加末尾值
			return strRet;
		}(),
		NBT_Type::String::View
	>();
}


template<auto PosPerfix>
requires(IsMU8StringArray<decltype(PosPerfix)>)
void ProcessBlockPosExternal(NBT_Type::IntArray &iarrV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagRoot, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	if (iarrV7TagVal.size() != 3)
	{
		return;//ignore no fallback
	}

	cpdV6TagRoot.PutInt(MakePosStr<PosPerfix, 0>(), iarrV7TagVal[0]);
	cpdV6TagRoot.PutInt(MakePosStr<PosPerfix, 1>(), iarrV7TagVal[1]);
	cpdV6TagRoot.PutInt(MakePosStr<PosPerfix, 2>(), iarrV7TagVal[2]);

	return;
}

template<size_t SlotSize>
void ProcessEntityItems(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
		listV7Tag,
		listV6Tag,
		[&](auto &cpdV7Entry, auto &cpdV6Entry, size_t i)
		{
			(void)Invoker::Process<ProcessSingleItem>(cpdV7Entry, cpdV6Entry, iV7McDataVersion);//此处失败外部cpdV6Entry是默认初始化的，直接true插入即可
			return true;
		},
		NBT_Type::Compound{}
	);

	size_t szSlotSize = SlotSize;
	if (listV6Tag.Size() < szSlotSize)
	{
		szSlotSize -= listV6Tag.Size();
		while (szSlotSize-- > 0)
		{
			listV6Tag.AddBackCompound({});
		}
	}

	return;
}

void ProcessEntityItem(NBT_Node &nodeV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagRoot, const NBT_Type::String &strEntityId, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	NBT_Type::Compound cpdV6;
	auto processRet = Invoker::ProcessWithOut<ProcessSingleItem>(nodeV7TagVal, cpdV6, iV7McDataVersion);

	if (strEntityId == MU8STRV("minecraft:arrow"))//箭特殊处理
	{
		if (processRet == ProcessResult::Done)//提取其中的字段，并入cpdV6TagRoot
		{
			auto *pTag = cpdV6.HasCompound(MU8STRV("tag"));
			if (pTag == NULL)
			{
				return;
			}

			(void)TryMove<NBT_TAG::String>(*pTag, cpdV6TagRoot, MU8STRV("Potion"));
			(void)TryRenameMove<NBT_TAG::Int>(*pTag, MU8STRV("CustomPotionColor"), cpdV6TagRoot, MU8STRV("Color"));// 物品 tag 里是 CustomPotionColor，Arrow 根上是 Color
			(void)TryMove<NBT_TAG::List>(*pTag, cpdV6TagRoot, MU8STRV("CustomPotionEffects"));
		}

		return;
	}
	else if (strEntityId == MU8STRV("minecraft:trident"))//三叉戟特殊处理
	{
		if (processRet == ProcessResult::Done)
		{
			cpdV6TagRoot.PutCompound(MU8STRV("Trident"), std::move(cpdV6));
		}

		return;
	}
	else//按默认内置item字段处理，不识别的mc自动丢弃，无问题
	{
		if (processRet == ProcessResult::Done)
		{
			cpdV6TagRoot.PutCompound(MU8STRV("item"), std::move(cpdV6));
		}
		//ignore = drop
		
		return;
	}
}

void ProcessFuse(NBT_Node &nodeV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagRoot, const NBT_Type::String &strEntityId, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	if (strEntityId == MU8STRV("minecraft:tnt"))
	{
		if (nodeV7TagVal.IsShort())
		{
			cpdV6TagRoot.Put(MU8STRV("Fuse"), std::move(nodeV7TagVal));
			return;//succ
		}
	}
	else if (strEntityId == MU8STRV("minecraft:tnt_minecart"))
	{
		if (nodeV7TagVal.IsInt())
		{
			cpdV6TagRoot.Put(MU8STRV("TNTFuse"), std::move(nodeV7TagVal));
			return;//succ
		}
	}
	
	//fallback
	cpdV6TagRoot.Put(strV7TagKey, std::move(nodeV7TagVal));
}

void ProcessBodyArmorItem(NBT_Type::Compound &cpdV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagRoot, const NBT_Type::String &strEntityId, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	NBT_Type::Compound cpdV6Val;
	if (Invoker::ProcessWithOut<ProcessSingleItem>(cpdV7TagVal, cpdV6Val, iV7McDataVersion) != ProcessResult::Done)
	{
		return;//do nothing same as ProcessResult::Drop
	}

	//根据实体id转入对应位置
	//和ProcessEntityEquipment，这里不插入列表，实际上1.20.1也只按照这个字段读取，只是写出的时候额外写了一份列表，丢弃列表部分不影响正确读取
	if (strEntityId == MU8STRV("minecraft:horse"))//注释来自投影：Why is this duplicated in 1.20.4?  the world may never know...
	{
		cpdV6TagRoot.PutCompound(MU8STR("ArmorItem"), std::move(cpdV6Val));
	}
	else if (strEntityId == MU8STRV("minecraft:llama") ||
		strEntityId == MU8STRV("minecraft:trader_llama"))
	{
		cpdV6TagRoot.PutCompound(MU8STR("DecorItem"), std::move(cpdV6Val));
	}
	else
	{
		return;//do nothing same as ProcessResult::Drop
	}
}

void ProcessEntityEquipment(NBT_Type::Compound &cpdV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagRoot, const NBT_Type::String &strEntityId, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	NBT_Type::List listHandItems{ NBT_Type::Compound{}, NBT_Type::Compound{} };
	NBT_Type::List listArmorItems{ NBT_Type::Compound{}, NBT_Type::Compound{}, NBT_Type::Compound{}, NBT_Type::Compound{} };

	auto ConvertSlot = [&iV7McDataVersion](NBT_Node &nodeV7Val, NBT_Node &nodeV6Val)
	{
		(void)Invoker::ProcessWithOut<ProcessSingleItem>(nodeV7Val, nodeV6Val, iV7McDataVersion);//fail -> ignore，保证类型一致，不要得到混合列表
	};

	for (auto &[strV7Key, nodeV7Val] : cpdV7TagVal)
	{
		switch (GetHandArmorSlot(strV7Key))
		{
		case HandArmorSlot::mainhand:
			ConvertSlot(nodeV7Val, listHandItems[0]);
			break;
		case HandArmorSlot::offhand:
			ConvertSlot(nodeV7Val, listHandItems[1]);
			break;
		case HandArmorSlot::feet:
			ConvertSlot(nodeV7Val, listArmorItems[0]);
			break;
		case HandArmorSlot::legs:
			ConvertSlot(nodeV7Val, listArmorItems[1]);
			break;
		case HandArmorSlot::chest:
			ConvertSlot(nodeV7Val, listArmorItems[2]);
			break;
		case HandArmorSlot::head:
			ConvertSlot(nodeV7Val, listArmorItems[3]);
			break;
		case HandArmorSlot::body:
			{
				NBT_Node nodeV6Body;
				ConvertSlot(nodeV7Val, nodeV6Body);

				if (strEntityId == MU8STRV("minecraft:horse"))//注释来自投影：Why is this duplicated in 1.20.4?  the world may never know...
				{
					listArmorItems[2] = nodeV6Body;//拷贝一份
					cpdV6TagRoot.Put(MU8STR("ArmorItem"), std::move(nodeV6Body));
				}
				else if (strEntityId == MU8STRV("minecraft:llama") ||
					strEntityId == MU8STRV("minecraft:trader_llama"))
				{
					cpdV6TagRoot.Put(MU8STR("DecorItem"), std::move(nodeV6Body));
				}
				else
				{
					listArmorItems[2] = std::move(nodeV6Body);
				}
			}
			break;
		case HandArmorSlot::saddle:
			{
				NBT_Node nodeV6Saddle;
				ConvertSlot(nodeV7Val, nodeV6Saddle);

				if (strEntityId == MU8STRV("minecraft:pig") ||
					strEntityId == MU8STRV("minecraft:strider"))
				{
					cpdV6TagRoot.PutByte(MU8STRV("Saddle"), !nodeV6Saddle.GetCompound().Empty());
				}
				else
				{
					static const std::unordered_set<NBT_Type::String> setSaddleItemEntityId =
					{
						MU8STRV("minecraft:horse"),
						MU8STRV("minecraft:donkey"),
						MU8STRV("minecraft:mule"),
						MU8STRV("minecraft:llama"),
						MU8STRV("minecraft:trader_llama"),
						MU8STRV("minecraft:skeleton_horse"),
						MU8STRV("minecraft:zombie_horse"),
						MU8STRV("minecraft:camel"),
					};

					if (setSaddleItemEntityId.contains(strEntityId))
					{
						cpdV6TagRoot.Put(MU8STR("SaddleItem"), std::move(nodeV6Saddle));
					}
					else
					{
						//drop
					}
				}
			}
			break;
		case HandArmorSlot::unknown:
			continue;
			break;
		default:
			continue;
			break;
		}
	}

	cpdV6TagRoot.PutList(MU8STR("HandItems"), std::move(listHandItems));
	cpdV6TagRoot.PutList(MU8STR("ArmorItems"), std::move(listArmorItems));

	return;
}

void ProcessEntityDropChances(NBT_Type::Compound &cpdV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagRoot, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	constexpr NBT_Type::Float fDefaultDrop = { 0.085f };

	NBT_Type::List listHandDrops{ fDefaultDrop, fDefaultDrop };
	NBT_Type::List listArmorDrops{ fDefaultDrop, fDefaultDrop, fDefaultDrop, fDefaultDrop };

	auto *AsFloat =
	+[](NBT_Node &node) -> NBT_Type::Float
	{
		auto *pf = node.GetIfFloat();
		return pf != NULL ? *pf : fDefaultDrop;
	};

	for (auto &[strV7Key, nodeV7Val] : cpdV7TagVal)
	{
		switch (GetHandArmorSlot(strV7Key))
		{
		case HandArmorSlot::mainhand:
			listHandDrops[0] = AsFloat(nodeV7Val);
			break;
		case HandArmorSlot::offhand:
			listHandDrops[1] = AsFloat(nodeV7Val);
			break;
		case HandArmorSlot::feet:
			listArmorDrops[0] = AsFloat(nodeV7Val);
			break;
		case HandArmorSlot::legs:
			listArmorDrops[1] = AsFloat(nodeV7Val);
			break;
		case HandArmorSlot::chest:
			listArmorDrops[2] = AsFloat(nodeV7Val);
			break;
		case HandArmorSlot::head:
			listArmorDrops[3] = AsFloat(nodeV7Val);
			break;
			//case HandArmorSlot::body: //drop
			//	break;
			//case HandArmorSlot::saddle: //drop
			//	break;
		case HandArmorSlot::unknown:
			continue;
			break;
		default:
			continue;
			break;
		}
	}

	cpdV6TagRoot.PutList(MU8STR("HandDropChances"), std::move(listHandDrops));
	cpdV6TagRoot.PutList(MU8STR("ArmorDropChances"), std::move(listArmorDrops));

	return;
}

bool ProcessBoatMappingsImpl(
	const NBT_Type::String &strEntityId,
	NBT_Type::String &strMappedId,
	NBT_Type::String &strBoatType,
	NBT_Type::String::View strvBoatSuffix,
	NBT_Type::String::View strvChestBoatSuffix)
{
	static constexpr auto strvMcPrefix = MU8STRV("minecraft:");
	static constexpr auto strvBoat = MU8STRV("minecraft:boat");
	static constexpr auto strvChestBoat = MU8STRV("minecraft:chest_boat");

	if (!strEntityId.ends_with(strvBoatSuffix) || !strEntityId.starts_with(strvMcPrefix))
	{
		return false;
	}

	auto strvBoatType = NBT_Type::String::View{ strEntityId };
	strvBoatType.remove_prefix(strvMcPrefix.size());

	if (strEntityId.ends_with(strvChestBoatSuffix))
	{
		strvBoatType.remove_suffix(strvChestBoatSuffix.size());
		strBoatType = strvBoatType;
		strMappedId = strvChestBoat;
	}
	else
	{
		strvBoatType.remove_suffix(strvBoatSuffix.size());
		strBoatType = strvBoatType;
		strMappedId = strvBoat;
	}

	return true;
}

bool ProcessBoatMappings(const NBT_Type::String &strEntityId, NBT_Type::String &strMappedId, NBT_Type::String &strBoatType)
{
	return 
		ProcessBoatMappingsImpl(strEntityId, strMappedId, strBoatType, MU8STRV("_boat"), MU8STRV("_chest_boat")) ||
		ProcessBoatMappingsImpl(strEntityId, strMappedId, strBoatType, MU8STRV("_raft"), MU8STRV("_chest_raft"));//短路：成功即刻返回
}

//特殊，需要保住原始id不能被搞坏，并且在后面用到
void ProcessIdMappings(NBT_Type::String &strIdVal, NBT_Type::Compound &cpdV6TagRoot, const NBT_Type::Int iV7McDataVersion)
{
	//处理船、筏映射
	if (iV7McDataVersion >= MC_1_21_2_MINECRAFT_DATA_VERSION)
	{
		do
		{
			NBT_Type::String strBoatType;
			if (!ProcessBoatMappings(strIdVal, strIdVal, strBoatType))
			{
				break;
			}

			//至少有一个映射成功
			//插入"Type":strvBoatType
			cpdV6TagRoot.PutString(MU8STR("Type"), std::move(strBoatType));

			return;//完成返回
		} while (false);
	}

	//药水id映射
	if (iV7McDataVersion >= MC_1_21_5_MINECRAFT_DATA_VERSION)
	{
		do
		{
			if (strIdVal != MU8STRV("minecraft:splash_potion") && strIdVal != MU8STRV("minecraft:lingering_potion"))
			{
				break;//其它映射
			}

			//映射id
			NBT_Type::String strItemId = std::move(strIdVal);
			strIdVal = MU8STR("minecraft:potion");
			
			//至少匹配一个
			//查找Item，确认id
			auto *pItem = cpdV6TagRoot.HasCompound(MU8STRV("Item"));
			if (pItem == NULL)//没信息，不管
			{
				return;
			}

			//设置物品id
			auto *pId = pItem->HasString(MU8STRV("id"));
			if (pId == NULL)
			{
				pItem->PutString(MU8STRV("id"), std::move(strItemId));
			}
			else
			{
				*pId = std::move(strItemId);
			}

			return;//完成返回
		} while (false);
	}

	//处理其它映射
	EntityIdMap(strIdVal, strIdVal, iV7McDataVersion);
	return;
}

NBT_Type::String MapEntityTypeIdForDisplay(NBT_Type::String &strId, const NBT_Type::Int iV7McDataVersion)
{
	if (iV7McDataVersion >= MC_1_21_2_MINECRAFT_DATA_VERSION)
	{
		do
		{
			NBT_Type::String strBoatType;//drop
			if (!ProcessBoatMappings(strId, strId, strBoatType))
			{
				break;
			}

			return std::move(strId);
		} while (false);
	}

	//药水id映射
	if (iV7McDataVersion >= MC_1_21_5_MINECRAFT_DATA_VERSION)
	{
		do
		{
			if (strId != MU8STRV("minecraft:splash_potion") && strId != MU8STRV("minecraft:lingering_potion"))
			{
				break;//其它映射
			}

			return MU8STR("minecraft:potion");//转化为普通药水实体id
		} while (false);
	}

	(void)EntityIdMap(strId, strId, iV7McDataVersion);
	return std::move(strId);
}

void ProcessEntityModifiers(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::String &strEntityId, const NBT_Type::Int iV7McDataVersion)
{
	if (iV7McDataVersion >= MC_1_21_0_MINECRAFT_DATA_VERSION)
	{
		if (auto *pId = cpdV7Tag.HasString(MU8STRV("id")); pId != NULL)
		{
			AttributeInfo info = AttributeInfoMap(*pId, strEntityId);//顺手的事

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
	else//实体侧Ojang忘记改名了，就物品侧改了，原始映射即可
	{
		(void)TryRenameMove<NBT_TAG::String>(cpdV7Tag, MU8STRV("Name"), cpdV6Tag, MU8STRV("Name"));
		(void)TryRenameMove<NBT_TAG::IntArray>(cpdV7Tag, MU8STRV("UUID"), cpdV6Tag, MU8STRV("UUID"));
	}

	(void)TryRenameMove<NBT_TAG::Double>(cpdV7Tag, MU8STRV("amount"), cpdV6Tag, MU8STRV("Amount"));

	(void)TryRenameTransfer<NBT_TAG::String, NBT_TAG::Int>(
		cpdV7Tag, MU8STRV("operation"),
		cpdV6Tag, MU8STRV("Operation"),
		TransferMapper<AttributeOperationMap>
	);

	return;
}

void ProcessAttributes(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::String &strEntityId, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
		listV7Tag,
		listV6Tag,
		[&](auto &cpdV7Entry, auto &cpdV6Entry, size_t i)
		{
			if (iV7McDataVersion < MC_1_21_0_MINECRAFT_DATA_VERSION)//1.21-（不包含1.21），仅映射Name即可
			{
				//迁移全部
				cpdV6Entry = std::move(cpdV7Entry);

				//仅映射Name（如果有）
				auto *pName = cpdV6Entry.HasString(MU8STRV("Name"));
				if (pName != NULL)
				{
					*pName = AttributeNameMap(std::move(*pName));//总是映射，没有则自动透传
				}

				return true;//continue
			}
			//else 1.21+ ->

			(void)TryRenameTransfer<NBT_TAG::String, NBT_TAG::String>(
				cpdV7Entry, MU8STRV("id"),
				cpdV6Entry, MU8STRV("Name"),
				TransferMapper<AttributeNameMap<NBT_Type::String>, true>//总是映射，没有则自动透传
			);

			(void)TryRenameMove<NBT_TAG::Double>(cpdV7Entry, MU8STR("base"), cpdV6Entry, MU8STR("Base"), 0.0);

			(void)TryRenameTransfer<NBT_TAG::List, NBT_TAG::List>(
				cpdV7Entry, MU8STRV("modifiers"),
				cpdV6Entry, MU8STR("Modifiers"),
				[&strEntityId, iV7McDataVersion](auto &listV7, auto &listV6) -> bool
				{
					TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
						listV7,
						listV6,
						[&](auto &cpdV7Entry, auto &cpdV6Entry, size_t i)
						{
							ProcessEntityModifiers(cpdV7Entry, cpdV6Entry, strEntityId, iV7McDataVersion);
							return true;
						},
						KeepElement{}//fallback
					);

					return !listV6.Empty();//非空返回true被插入，否则丢弃
				}
			);

			return true;
		}
	);
	return;
}

void ProcessEntitySlotItems(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::String &strEntityId, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	static const std::unordered_set<NBT_Type::String> setChestedHorseId =
	{
		MU8STRV("minecraft:donkey"),
		MU8STRV("minecraft:mule"),
		MU8STRV("minecraft:llama"),
		MU8STRV("minecraft:trader_llama"),
	};

	bool bIsChestedHorse = setChestedHorseId.contains(strEntityId);
	if (bIsChestedHorse)
	{
		Invoker::ProcessSuccOnly<ProcessItems<NBT_Type::Byte{ 2 }>>(listV7Tag, listV6Tag, iV7McDataVersion);
	}
	else
	{
		Invoker::ProcessSuccOnly<ProcessItems<NBT_Type::Byte{ 0 }>>(listV7Tag, listV6Tag, iV7McDataVersion);
	}
}

bool ProcessFireworksItem(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	return Invoker::ProcessWithOut<ProcessSingleItem>(cpdV7Tag, cpdV6Tag, iV7McDataVersion) == ProcessResult::Done;
}


void ProcessOffers(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	auto TransferSingleItem =
	[&](auto &tV7, auto &tV6) -> bool
	{
		return Invoker::ProcessWithOut<ProcessSingleItem>(tV7, tV6, iV7McDataVersion) == ProcessResult::Done;
	};

	static const auto cpdEmptyItem = 
	NBT_Type::Compound
	{
		{ MU8STRV("id"), MU8STR("minecraft:air") },
		{ MU8STRV("Count"), NBT_Type::Byte{ 0 } },
	};

	(void)TryTransfer<NBT_TAG::List, NBT_TAG::List>(cpdV7Tag, cpdV6Tag, MU8STRV("Recipes"),
		[&](auto &listV7, auto &listV6)
		{
			TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
				listV7,
				listV6,
				[&](auto &cpdV7Entry, auto &cpdV6Entry, size_t i)
				{
					(void)TryTransfer<NBT_TAG::Compound, NBT_TAG::Compound>(cpdV7Entry, cpdV6Entry, MU8STRV("buy"), TransferSingleItem, cpdEmptyItem);
					(void)TryTransfer<NBT_TAG::Compound, NBT_TAG::Compound>(cpdV7Entry, cpdV6Entry, MU8STRV("buyB"), TransferSingleItem, cpdEmptyItem);
					(void)TryTransfer<NBT_TAG::Compound, NBT_TAG::Compound>(cpdV7Entry, cpdV6Entry, MU8STRV("sell"), TransferSingleItem, cpdEmptyItem);

					(void)TryMove<NBT_TAG::Int>(cpdV7Entry, cpdV6Entry, MU8STRV("uses"), NBT_Type::Int{ 0 });
					(void)TryMove<NBT_TAG::Int>(cpdV7Entry, cpdV6Entry, MU8STRV("maxUses"), NBT_Type::Int{ 4 });
					(void)TryMove<NBT_TAG::Byte>(cpdV7Entry, cpdV6Entry, MU8STRV("rewardExp"), NBT_Type::Byte{ 1 });
					(void)TryMove<NBT_TAG::Int>(cpdV7Entry, cpdV6Entry, MU8STRV("specialPrice"), NBT_Type::Int{ 0 });
					(void)TryMove<NBT_TAG::Int>(cpdV7Entry, cpdV6Entry, MU8STRV("demand"), NBT_Type::Int{ 0 });
					(void)TryMove<NBT_TAG::Float>(cpdV7Entry, cpdV6Entry, MU8STRV("priceMultiplier"), NBT_Type::Float{ 0.0f });
					(void)TryMove<NBT_TAG::Int>(cpdV7Entry, cpdV6Entry, MU8STRV("xp"), NBT_Type::Int{ 1 });

					return true;
				}
			);
			return true;
		}
	);
}

bool ProcessLeash(NBT_Node &nodeV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	if (nodeV7Tag.IsCompound())
	{
		return TryMove<NBT_TAG::IntArray>(nodeV7Tag.GetCompound(), cpdV6Tag, MU8STRV("UUID")) != NULL;
	}
	else if (nodeV7Tag.IsIntArray())
	{
		return Invoker::ProcessWithOut<ProcessBlockPos>(nodeV7Tag.GetIntArray(), cpdV6Tag, iV7McDataVersion) == ProcessResult::Done;
	}
	else
	{
		return false;
	}
}

void ProcessPassengers(NBT_Type::List &listV7EntityData, NBT_Type::List &listV6EntityData, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
		listV7EntityData,
		listV6EntityData,
		[&](auto &cpdV7Entry, auto &cpdV6Entry, size_t i)
		{
			ProcessEntity(cpdV7Entry, cpdV6Entry, iV7McDataVersion);//递归到实体根
			return true;
		}
	);
}

void ProcessSpawnData(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	//仅转换实体部分，剩下全迁移
	cpdV6Tag = std::move(cpdV7Tag);
	auto *pEntity = cpdV6Tag.HasCompound(MU8STRV("entity"));
	if (pEntity == NULL)
	{
		return;
	}

	NBT_Type::Compound cpdV6;
	ProcessEntity(*pEntity, cpdV6, iV7McDataVersion);
	//覆盖
	*pEntity = std::move(cpdV6);

	return;
}

void ProcessSpawnPotentials(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	//仅转换实体部分，剩下全迁移
	TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
		listV7Tag,
		listV6Tag,
		[&](auto &cpdV7Entry, auto &cpdV6Entry, size_t i)
		{
			//首先迁移
			cpdV6Entry = std::move(cpdV7Entry);

			//然后修改v6中的data.entity
			auto *pData = cpdV6Entry.HasCompound(MU8STRV("data"));
			if (pData == NULL)
			{
				return true;//没有直接过（保存）
			}

			auto *pEntity = pData->HasCompound(MU8STRV("entity"));
			if (pEntity == NULL)
			{
				return true;//没有直接过（保存）
			}

			//开转
			NBT_Type::Compound cpdV6Entity;//必须保证输出不等于输入
			ProcessEntity(*pEntity, cpdV6Entity, iV7McDataVersion);

			//完成后覆盖
			*pEntity = std::move(cpdV6Entity);

			return true;
		}
	);
}

bool ProcessBlockState(NBT_Node &nodeV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	return ProcessBlock(nodeV7Tag, cpdV6Tag, iV7McDataVersion);
}

bool ProcessDisplayBlockState(NBT_Node &nodeV7Tag, NBT_Type::Compound &cpdV6Tag, NBT_Type::Compound &cpdV6MergeData, const NBT_Type::String &strEntityId, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	//读到这个就说明DisplayState可选字段存在，低版本需要补CustomDisplayTile为true，同时需要根据实体ID补可能的默认DisplayOffset值。
	//这里选MergeDataSlot走RenameTransfer而非Inject的目的就是为了最终的Merge会跳过已存在字段，Inject不能保证目标字段是否已经写入V6Root，也无法保证处理顺序，只能这样。
	//直接把补的内容插入cpdV6MergeData即可，如果DisplayOffset已经存在，最后的commit阶段会自动跳过，否则插入默认值，符合预期
	
	//首先原样转换一下，如果失败了就不需要补东西了，滚木方块补什么（x）
	if (!ProcessBlock(nodeV7Tag, cpdV6Tag, iV7McDataVersion))
	{
		return false;
	}

	//bool = 1
	cpdV6MergeData.PutByte(MU8STRV("CustomDisplayTile"), NBT_Type::Byte{ 1 });
	cpdV6MergeData.PutInt(MU8STRV("DisplayOffset"), GetMinecartDefaultDisplayOffset(strEntityId));

	return true;
}

void ProcessAreaEffectCloud(NBT_Type::Compound &cpdV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagRoot, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	(void)TryRenameMove<NBT_TAG::String>(cpdV7TagVal, MU8STRV("potion"), cpdV6TagRoot, MU8STRV("Potion"));//这也是写根部（下面也）
	(void)TryRenameMove<NBT_TAG::Int>(cpdV7TagVal, MU8STRV("custom_color"), cpdV6TagRoot, MU8STRV("Color"));
	(void)TryRenameTransfer<NBT_TAG::List, NBT_TAG::List>(
		cpdV7TagVal, MU8STRV("custom_effects"),
		cpdV6TagRoot, MU8STRV("Effects"),
		[&](auto &listV7, auto &listV6)
		{
			Invoker::ProcessSuccOnly<ProcessEffectsList>(listV7, listV6, iV7McDataVersion);
			return true;
		}
	);
}

ProcessResult ProcessAreaEffectCloudParticle(NBT_Type::Compound &cpdV7Tag, NBT_Type::String &strV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	static constexpr auto SerializeAecBlockState = +[](NBT_Node &nodeV7BlockState, const NBT_Type::Int iV7McDataVersion) -> NBT_Type::String
	{
		NBT_Type::Compound cpdV6BlockState;
		if (!ProcessBlock(nodeV7BlockState, cpdV6BlockState, iV7McDataVersion))
		{
			return {};
		}

		NBT_Type::String strOut{};
		if (auto *pName = cpdV6BlockState.HasString(MU8STRV("Name")); pName != NULL)
		{
			strOut = std::move(*pName);
		}
		else
		{
			return {};
		}

		const NBT_Type::Compound *pProperties = cpdV6BlockState.HasCompound(MU8STRV("Properties"));
		if (pProperties == NULL || pProperties->Empty())
		{
			return strOut;
		}

		strOut.push_back('[');
		for (auto &[strKey, nodeVal] : *pProperties)
		{
			auto *pVal = nodeVal.GetIfString();
			if (pVal == NULL)
			{
				continue;//skip->ignore
			}

			strOut += strKey;
			strOut += '=';
			strOut += *pVal;
			strOut += ',';
		}

		if (strOut.back() == ',')//保证不为空，此处非ub
		{
			strOut.back() = ']';
		}
		else
		{
			strOut.push_back(']');
		}

		return strOut;
	};

	static constexpr auto GetColor3 = +[](const NBT_Node &nodeColor, NBT_Type::Float &fR, NBT_Type::Float &fG, NBT_Type::Float &fB, const NBT_Type::Int iV7McDataVersion) -> bool
	{
		if (iV7McDataVersion < MC_1_21_2_MINECRAFT_DATA_VERSION)
		{
			if (!nodeColor.IsList())//1.20.5~1.21.1：color 、from_color、to_color -> List float[3]
			{
				return false;
			}

			auto &listColor = nodeColor.GetList();
			if (listColor.Size() != 3)
			{
				return false;
			}

			auto *pfR = listColor.HasFloat(0);
			auto *pfG = listColor.HasFloat(1);
			auto *pfB = listColor.HasFloat(2);

			if (pfR == NULL || pfG == NULL || pfB == NULL)
			{
				return false;
			}

			fR = *pfR;
			fG = *pfG;
			fB = *pfB;
			return true;
		}
		else//1.21.2+：color、from_color、to_color -> RGB Int
		{
			if (!nodeColor.IsInt())
			{
				return false;
			}

			auto iColor = nodeColor.GetInt();
			using UT = std::make_unsigned_t<NBT_Type::Int>;

			fR = (NBT_Type::Float)(((UT)iColor >> 16) & 0xFFu) / 255.0f;
			fG = (NBT_Type::Float)(((UT)iColor >>  8) & 0xFFu) / 255.0f;
			fB = (NBT_Type::Float)(((UT)iColor >>  0) & 0xFFu) / 255.0f;
			return true;
		}
	};

	//限制pType作用域，防止后续访问已移动对象
	if (auto *pType = cpdV7Tag.HasString(MU8STRV("type")); pType != NULL)
	{
		strV6Tag = std::move(*pType);//提前设置v6，方便回退
	}
	else
	{
		return ProcessResult::Drop;//找不到只能丢弃
	}

	//根据type进行处理
	switch (MapAecParticleType(strV6Tag))
	{
	case AecParticleType::BlockState:
		{
			auto *pBlockState = cpdV7Tag.Has(MU8STRV("block_state"));
			if (pBlockState == NULL)
			{
				return ProcessResult::Drop;
			}

			auto strBlockState = SerializeAecBlockState(*pBlockState, iV7McDataVersion);
			if (strBlockState.empty())
			{
				return ProcessResult::Drop;
			}

			//minecraft:block <BlockState>
			strV6Tag.push_back(' ');
			strV6Tag.append(strBlockState);
		}
		break;
	case AecParticleType::Item:
		{
			auto *pItem = cpdV7Tag.HasCompound(MU8STRV("item"));
			if (pItem == NULL)
			{
				return ProcessResult::Drop;
			}

			//转换物品格式
			NBT_Type::Compound cpdV6Item;
			if (Invoker::ProcessWithOut<ProcessSingleItem>(*pItem, cpdV6Item, iV7McDataVersion) != ProcessResult::Done)
			{
				return ProcessResult::Drop;
			}

			auto *pItemId = cpdV6Item.HasString(MU8STRV("id"));
			if (pItemId == NULL)
			{
				return ProcessResult::Drop;
			}

			//minecraft:item <itemId><SNBT>
			strV6Tag.push_back(' ');
			strV6Tag.append(*pItemId);
			if (auto *pTag = cpdV6Item.HasCompound(MU8STRV("tag")); pTag != NULL)
			{
				NBT_Type::String strSNBT = NBT_Helper::Serialize<NBT_Helper::DefaultCompoundSort<true>, false, true>(*pTag);
				strV6Tag.append(strSNBT);
			}
		}
		break;
	case AecParticleType::Dust:
		{
			auto *pColor = cpdV7Tag.Has(MU8STRV("color"));
			auto *pScale = cpdV7Tag.HasFloat(MU8STRV("scale"));
			if (pColor == NULL || pScale == NULL)
			{
				return ProcessResult::Drop;
			}

			NBT_Type::Float fR{}, fG{}, fB{};
			if (!GetColor3(*pColor, fR, fG, fB, iV7McDataVersion))
			{
				return ProcessResult::Drop;
			}

			//minecraft:dust <r> <g> <b> <scale> -> rgb = %.2f
			strV6Tag +=
			NBT_Type::String
			{
				std::format(" {:.2f} {:.2f} {:.2f} {:.2f}", fR, fG, fB, *pScale),
				NBT_Type::String::USE_RAW_DATA{}
			};
		}
		break;
	case AecParticleType::DustColorTransition:
		{
			auto *pFrom = cpdV7Tag.Has(MU8STRV("from_color"));
			auto *pTo = cpdV7Tag.Has(MU8STRV("to_color"));
			auto *pScale = cpdV7Tag.HasFloat(MU8STRV("scale"));
			if (pFrom == NULL || pTo == NULL || pScale == NULL)
			{
				return ProcessResult::Drop;
			}

			NBT_Type::Float fFR{}, fFG{}, fFB{}, fTR{}, fTG{}, fTB{};
			if (!GetColor3(*pFrom, fFR, fFG, fFB, iV7McDataVersion) || !GetColor3(*pTo, fTR, fTG, fTB, iV7McDataVersion))
			{
				return ProcessResult::Drop;
			}

			//minecraft:dust_color_transition <fromR> <fromG> <fromB> <scale> <toR> <toG> <toB> -> rgb = %.2f
			strV6Tag +=
			NBT_Type::String
			{
				std::format(" {:.2f} {:.2f} {:.2f} {:.2f} {:.2f} {:.2f} {:.2f}", fFR, fFG, fFB, *pScale, fTR, fTG, fTB),
				NBT_Type::String::USE_RAW_DATA{}
			};
		}
		break;
	case AecParticleType::SculkCharge:
		{
			auto *pRoll = cpdV7Tag.HasFloat(MU8STRV("roll"));
			if (pRoll == NULL)
			{
				return ProcessResult::Drop;
			}

			//minecraft:sculk_charge <roll> -> roll = %.2f
			strV6Tag += NBT_Type::String{ std::format(" {:.2f}", *pRoll), NBT_Type::String::USE_RAW_DATA{} };
		}
		break;
	case AecParticleType::Shriek:
		{
			auto *pDelay = cpdV7Tag.HasInt(MU8STRV("delay"));
			if (pDelay == NULL)
			{
				return ProcessResult::Drop;
			}

			//minecraft:shriek <delay>
			strV6Tag += NBT_Type::String{ std::format(" {:d}", *pDelay), NBT_Type::String::USE_RAW_DATA{} };
		}
		break;
	case AecParticleType::Vibration:
		{
			auto *pDestination = cpdV7Tag.HasCompound(MU8STRV("destination"));
			auto *pArrivalInTicks = cpdV7Tag.HasInt(MU8STRV("arrival_in_ticks"));
			if (pDestination == NULL || pArrivalInTicks == NULL)
			{
				return ProcessResult::Drop;
			}

			auto *pDestinationType = pDestination->HasString(MU8STRV("type"));
			if (pDestinationType == NULL || *pDestinationType != MU8STRV("minecraft:block"))
			{
				return ProcessResult::Drop;//entity position source没有坐标，低版本无实体追踪
			}

			//BlockPositionSource -> IntArray[3]
			auto *pPos = pDestination->HasIntArray(MU8STRV("pos"));
			if (pPos == NULL || pPos->size() != 3)
			{
				return ProcessResult::Drop;
			}

			//minecraft:vibration <x> <y> <z> <arrival_in_ticks> -> xyz = %.2f
			strV6Tag +=
			NBT_Type::String
			{
				std::format
				(
					" {:.2f} {:.2f} {:.2f} {:d}",
					(NBT_Type::Float)(*pPos)[0] + 0.5f,
					(NBT_Type::Float)(*pPos)[1] + 0.5f,
					(NBT_Type::Float)(*pPos)[2] + 0.5f,
					*pArrivalInTicks
				),
				NBT_Type::String::USE_RAW_DATA{}
			};
		}
		break;
	case AecParticleType::Simple:
	case AecParticleType::Unknown:
		//不认识的粒子或Simple，仅保留原始字符串
		break;//直接跳出即可
	}

	return ProcessResult::Done;
}

void ProcessDuplicationCooldown(NBT_Type::Long &lV7Tag, NBT_Type::Long &lV6Tag, NBT_Type::Compound &cpdV6MergeData, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	lV6Tag = std::move(lV7Tag);

	//顺手的事
	cpdV6MergeData.PutByte(MU8STRV("CanDuplicate"), NBT_Type::Byte{ lV6Tag == 0l });
}

void ProcessWeapon(NBT_Type::Compound &cpdV7TagVal, const NBT_Type::String &strV7TagKey, NBT_Type::Compound &cpdV6TagRoot, const NBT_Type::Int iV7McDataVersion, ProcessTag)
{
	//读一下1.21.0+的v7物品栏，如果是弩，设置ShotFromCrossbow=true，否则设置=false
	//1.21.0+才有这个字段，不再额外判断版本
	auto *pItemId = cpdV7TagVal.HasString(MU8STRV("id"));
	if (pItemId == NULL)
	{
		cpdV6TagRoot.PutByte(MU8STRV("ShotFromCrossbow"), NBT_Type::Byte{ 0 });
		return;
	}

	bool bIsCrossbow = *pItemId == MU8STRV("minecraft:crossbow");
	cpdV6TagRoot.PutByte(MU8STRV("ShotFromCrossbow"), NBT_Type::Byte{ bIsCrossbow });
	return;
}

//TODO:实体部分修正
void ProcessEntity(NBT_Type::Compound &cpdV7EntityData, NBT_Type::Compound &cpdV6EntityData, const NBT_Type::Int iV7McDataVersion)
{
	//槽位
	using EntityIdSlot = ContextSlot<const NBT_Type::String &>;
	using MergeDataSlot = ContextSlot<NBT_Type::Compound, NoEmptyCompoundMergeCommit>;

	//读写代理
	using REntityId = Read<EntityIdSlot>;
	using WMergeData = Write<MergeDataSlot>;

	//上下文、规则、映射表
	using EntityCtx = MappingContext<EntityIdSlot, MergeDataSlot>;
	using EntityRules = Rules<EntityCtx>;
	using EntityMapping = TagMapping<EntityRules>;

	//简写
	using R = EntityRules;

	const static EntityMapping mapProcess =
	{
		{ MU8STRV("custom_name"),			R::RenameTransfer<MU8RAW("CustomName"),			ProcessTextComponentTag> },
		{ MU8STRV("CustomName"),			R::RenameTransfer<MU8RAW("CustomName"),			ProcessTextComponentTag> },
		{ MU8STRV("active_effects"),		R::RenameTransfer<MU8RAW("ActiveEffects"),		ProcessEffectsList> },
		{ MU8STRV("SpawnData"),				R::RenameTransfer<MU8RAW("SpawnData"),			ProcessSpawnData> },//迁移entity
		{ MU8STRV("SpawnPotentials"),		R::RenameTransfer<MU8RAW("SpawnPotentials"),	ProcessSpawnPotentials> },//迁移data.entity
		{ MU8STRV("text"),					R::RenameTransfer<MU8RAW("text"),				ProcessTextComponentTag> },//TextDisplay

		//blockstate
		{ MU8STRV("block_state"),			R::RenameTransfer<MU8RAW("block_state"),		ProcessBlockState> },//BlockDisplay等
		{ MU8STRV("BlockState"),			R::RenameTransfer<MU8RAW("BlockState"),			ProcessBlockState> },//FallingBlock等
		{ MU8STRV("carriedBlockState"),		R::RenameTransfer<MU8RAW("carriedBlockState"),	ProcessBlockState> },
		{ MU8STRV("inBlockState"),			R::RenameTransfer<MU8RAW("inBlockState"),		ProcessBlockState> },
		{ MU8STRV("DisplayState"),			R::RenameTransfer<MU8RAW("DisplayState"),		ProcessDisplayBlockState, WMergeData, REntityId> },//矿车的
		//{ MU8STRV("DisplayOffset"),			R::RenameMove<MU8RAW("DisplayOffset")> },//矿车的，同名，走默认迁移

		//blockpos
		{ MU8STRV("beam_target"),			R::RenameTransfer<MU8RAW("BeamTarget"),			ProcessBlockPos> },
		{ MU8STRV("wander_target"),			R::RenameTransfer<MU8RAW("WanderTarget"),		ProcessBlockPos> },
		{ MU8STRV("patrol_target"),			R::RenameTransfer<MU8RAW("PatrolTarget"),		ProcessBlockPos> },

		{ MU8STRV("DuplicationCooldown"),	R::RenameTransfer<MU8RAW("DuplicationCooldown"),	ProcessDuplicationCooldown, WMergeData> },//低版本补一下CanDuplicate，何意味Ojang

		{ MU8STRV("has_egg"),				R::RenameMove<MU8RAW("HasEgg")> },
		{ MU8STRV("life_ticks"),			R::RenameMove<MU8RAW("LifeTicks")> },
		{ MU8STRV("size"),					R::RenameMove<MU8RAW("Size")> },
		{ MU8STRV("owner"),					R::RenameMove<MU8RAW("Owner")> },//迁移一下
		{ MU8STRV("angry_at"),				R::RenameMove<MU8RAW("AngryAt")> },//UUID [I] size:4
		//{ MU8STRV("anger_end_time"),				R::???<MU8RAW("AngerTime")> },//根据实际情况，此项无法转换，一个是绝对值时间一个是倒计时，忽略即可
		
		{ MU8STRV("anchor_pos"),			R::Inject<ProcessBlockPosExternal<MU8RAW("A")>, RV7Key, WV6Parent> },
		{ MU8STRV("block_pos"),				R::Inject<ProcessBlockPosExternal<MU8RAW("Tile")>, RV7Key, WV6Parent> },
		{ MU8STRV("bound_pos"),				R::Inject<ProcessBlockPosExternal<MU8RAW("Bound")>, RV7Key, WV6Parent> },
		{ MU8STRV("home_pos"),				R::Inject<ProcessBlockPosExternal<MU8RAW("HomePos")>, RV7Key, WV6Parent> },
		{ MU8STRV("sleeping_pos"),			R::Inject<ProcessBlockPosExternal<MU8RAW("Sleeping")>, RV7Key, WV6Parent> },
		
		{ MU8STRV("fall_distance"),			R::RenameCast<MU8RAW("FallDistance"),	NBT_TAG::Double,	NBT_TAG::Float> },
		{ MU8STRV("Dir"),					R::RenameCast<MU8RAW("Dir"),			NBT_TAG::Byte,		NBT_TAG::Int> },

		{ MU8STRV("Passengers"),			R::RenameTransfer<MU8RAW("Passengers"),		ProcessPassengers> },
		{ MU8STRV("flower_pos"),			R::RenameTransfer<MU8RAW("FlowerPos"),		ProcessBlockPos> },
		{ MU8STRV("hive_pos"),				R::RenameTransfer<MU8RAW("HivePos"),		ProcessBlockPos> },
		{ MU8STRV("SaddleItem"),			R::RenameTransfer<MU8RAW("SaddleItem"),		ProcessSingleItem> },
		{ MU8STRV("Item"),					R::RenameTransfer<MU8RAW("Item"),			ProcessSingleItem> },
		{ MU8STRV("Items"),					R::RenameTransfer<MU8RAW("Items"),			ProcessEntitySlotItems, REntityId> },//需要id分析带箱子坐骑
		{ MU8STRV("FireworksItem"),			R::RenameTransfer<MU8RAW("FireworksItem"),	ProcessFireworksItem> },//no rename, convert tag
		{ MU8STRV("Offers"),				R::RenameTransfer<MU8RAW("Offers"),			ProcessOffers> },//no rename, convert tag
		{ MU8STRV("leash"),					R::RenameTransfer<MU8RAW("Leash"),			ProcessLeash> },
		{ MU8STRV("ArmorItems"),			R::RenameTransfer<MU8RAW("ArmorItems"),		ProcessEntityItems<4>> },
		{ MU8STRV("HandItems"),				R::RenameTransfer<MU8RAW("HandItems"),		ProcessEntityItems<2>> },
		{ MU8STRV("Inventory"),				R::RenameTransfer<MU8RAW("Inventory"),		ProcessEntityItems<1>> },

		{ MU8STRV("Particle"),				R::RenameTransfer<MU8RAW("Particle"),		ProcessAreaEffectCloudParticle> },
		{ MU8STRV("custom_particle"),		R::RenameTransfer<MU8RAW("Particle"),		ProcessAreaEffectCloudParticle> },
		
		
		{ MU8STRV("attributes"),			R::RenameTransfer<MU8RAW("Attributes"),		ProcessAttributes,	REntityId> },
		{ MU8STRV("Attributes"),			R::RenameTransfer<MU8RAW("Attributes"),		ProcessAttributes,	REntityId> },//1.21-（不包含1.21）

		{ MU8STRV("weapon"),				R::Inject<ProcessWeapon, RV7Key, WV6Parent> },
		{ MU8STRV("potion_contents"),		R::Inject<ProcessAreaEffectCloud, RV7Key, WV6Parent> },
		{ MU8STRV("item"),					R::Inject<ProcessEntityItem, RV7Key, WV6Parent, REntityId> },//特别注意是小写item，部分需要转到根部，物品展示框、ItemDisplay、药水箭等用到
		{ MU8STRV("TNTFuse"),				R::Inject<ProcessFuse, RV7Key, WV6Parent, REntityId> },
		{ MU8STRV("fuse"),					R::Inject<ProcessFuse, RV7Key, WV6Parent, REntityId> },
		{ MU8STRV("body_armor_item"),		R::Inject<ProcessBodyArmorItem, RV7Key, WV6Parent, REntityId> },//1.20.5~1.21.4
		{ MU8STRV("equipment"),				R::Inject<ProcessEntityEquipment, RV7Key, WV6Parent, REntityId> },//1.21.5+
		{ MU8STRV("drop_chances"),			R::Inject<ProcessEntityDropChances, RV7Key, WV6Parent> },//1.21.5+
	};

	//首先处理id：先移入V6，业务函数需要时通过 RV6Parent 读取
	NBT_Type::String *pEntityId = NULL;
	if (auto *tmp = TryMove<NBT_TAG::String>(cpdV7EntityData, cpdV6EntityData, MU8STR("id")); tmp != NULL)
	{
		pEntityId = &tmp->GetString();
		cpdV7EntityData.Remove(MU8STR("id"));//务必删除，防止重复使用
	}
	
	//用于绑定ctx的id，必须有东西，为空替换为static
	NBT_Type::String *pCtxEntityId = pEntityId;
	if(pCtxEntityId == NULL)
	{
		static NBT_Type::String strEmpty{};//绑定到空，static仅构造一次，减少重复开销
		pCtxEntityId = &strEmpty;
	}

	//先映射
	EntityCtx ctx{ *pCtxEntityId, {} };//绑定到const &
	mapProcess.DoMapping(cpdV7EntityData, cpdV6EntityData, ctx, iV7McDataVersion);

	//最后处理id映射
	if (pEntityId != NULL)//注意这里拿原始id引用，而非绑定
	{
		ProcessIdMappings(*pEntityId, cpdV6EntityData, iV7McDataVersion);
	}
}
