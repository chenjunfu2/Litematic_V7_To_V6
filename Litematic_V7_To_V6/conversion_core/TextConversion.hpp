#pragma once

#include "BaseConversion.hpp"

/*
关于文本组件：
游戏不会使用列表形式进行序列化，仅使用字符串形式和复合标签形式存储与传输。
字符串格式是纯文本组件的简写形式。在实际使用中，字符串格式等价于复合标签格式的{text: <字符串>}。
如果一个文本组件所有样式均为默认值、不包含子组件且为纯文本组件，游戏在序列化或持久化此组件时会直接使用字符串格式而非复合标签格式。
*/

//前向声明
template<bool bRoot>
void ProcessTextComponentConversion(NBT_Node &nodeTextComponent, NBT_Node &nodeTextConversion, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag);

bool ProcessClickEvent(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	static const std::unordered_map<NBT_Type::String, NBT_Type::String> mapActionType =
	{
		{ MU8STR("open_url"),			MU8STR("url") },
		{ MU8STR("open_file"),			MU8STR("path") },
		{ MU8STR("run_command"),		MU8STR("command") },
		{ MU8STR("suggest_command"),	MU8STR("command") },
		{ MU8STR("copy_to_clipboard"),	MU8STR("value") },
		{ MU8STR("change_page"),		MU8STR("page") },
	};

	auto &cpdV7ClickEvent = cpdV7Tag;

	//从action匹配
	auto *pAction = cpdV7ClickEvent.HasString(MU8STRV("action"));
	if (pAction == NULL)
	{
		return false;
	}

	//找不到：未知字段、新字段等情况，不处理，原始保留
	auto itMappedActionTypeKey = mapActionType.find(*pAction);
	if (itMappedActionTypeKey == mapActionType.end())
	{
		return false;
	}

	//找到，不存在，原始保留，不处理
	auto pActionValue = cpdV7ClickEvent.Has(itMappedActionTypeKey->second);
	if (pActionValue == NULL)
	{
		return false;
	}

	NBT_Type::String strValue{};

	//目前只可能是这两种类型，否则失败
	if (pActionValue->IsString())
	{
		strValue = std::move(pActionValue->GetString());
	}
	else if (pActionValue->IsInt())
	{
		strValue = (NBT_Type::String)std::format("{:d}", pActionValue->GetInt());
	}
	else
	{
		return false;
	}

	//全部验证通过，转换
	cpdV6Tag.PutString(MU8STRV("action"), std::move(*pAction));
	cpdV6Tag.PutString(MU8STRV("value"), std::move(strValue));

	return true;
}

bool ProcessHoverEvent(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	enum class ActionType : uint8_t
	{
		Text,
		Item,
		Entity,
	};

	static const std::unordered_map<NBT_Type::String, ActionType> mapActionType =
	{
		{ MU8STR("show_text"),			ActionType::Text },
		{ MU8STR("show_item"),			ActionType::Item },
		{ MU8STR("show_entity"),		ActionType::Entity },
	};

	auto &cpdV7ClickEvent = cpdV7Tag;

	//从action匹配
	auto *pAction = cpdV7ClickEvent.HasString(MU8STRV("action"));
	if (pAction == NULL)
	{
		return false;
	}

	//找不到：未知字段、新字段等情况，不处理，原始保留
	auto itMappedActionType = mapActionType.find(*pAction);
	if (itMappedActionType == mapActionType.end())
	{
		return false;
	}

	switch (itMappedActionType->second)
	{
	case ActionType::Text:
		{
			auto *pValue = cpdV7ClickEvent.Has(MU8STRV("value"));
			if (pValue == NULL)
			{
				return false;
			}

			NBT_Node nodeV6Contents{};
			switch (pValue->GetTag())
			{
			case NBT_TAG::String:
				{
					nodeV6Contents.SetString(std::move(pValue->GetString()));
				}
				break;
			case NBT_TAG::Compound://递归到文本组件主根（嵌套）
			case NBT_TAG::List://列表
				{
					Invoker::ProcessOrMove<ProcessTextComponentConversion<false>>(*pValue, nodeV6Contents, iV7McDataVersion);
				}
				break;
			default://必须有，否则失败
				{
					return false;
				}
				break;
			}

			//准备就绪，一次性插入
			cpdV6Tag.PutString(MU8STRV("action"), std::move(*pAction));
			cpdV6Tag.Put(MU8STRV("contents"), std::move(nodeV6Contents));
		}
		break;
	case ActionType::Item:
		{
			auto *pId = cpdV7ClickEvent.HasString(MU8STRV("id"));
			if (pId == NULL)
			{
				return false;
			}

			auto *pCount = cpdV7ClickEvent.HasInt(MU8STRV("count"));//可选，1.20.1也可选
			auto *pComponents = cpdV7ClickEvent.HasCompound(MU8STRV("components"));//可选1，1.20.1也可选
			
			//处理contents
			NBT_Node nodeV6Contents{};
			auto &cpdV6Contents = nodeV6Contents.SetCompound();

			//可选转换
			if (pCount != NULL)
			{
				cpdV6Contents.PutInt(MU8STR("count"), *pCount);
			}
			if (pComponents != NULL)
			{
				NBT_Type::Compound cpdV6Tag;
				ProcessComponentsTag(*pComponents, cpdV6Tag, *pId, iV7McDataVersion);
				cpdV6Contents.PutString(MU8STR("tag"), NBT_Helper::Serialize<NBT_Helper::DefaultCompoundSort<true>, false, true>(cpdV6Tag));//tag为SNBT字符串，序列化后写入
			}

			//最后映射物品ID并插入，因为前面ProcessComponentsTag用到id，不能提前移动，同时id映射必须在处理之后，又因为要消拷贝，所以放最后
			(void)ItemIdMap(*pId, *pId, iV7McDataVersion);
			cpdV6Contents.PutString(MU8STR("id"), std::move(*pId));

			//准备就绪，一次性插入
			cpdV6Tag.PutString(MU8STRV("action"), std::move(*pAction));
			cpdV6Tag.Put(MU8STRV("contents"), std::move(nodeV6Contents));
		}
		break;
	case ActionType::Entity:
		{
			auto *pId = cpdV7ClickEvent.HasString(MU8STRV("id"));
			if (pId == NULL)
			{
				return false;
			}

			auto *pUuid = cpdV7ClickEvent.Has(MU8STRV("uuid"));
			if (pUuid == NULL)
			{
				return false;
			}

			//处理contents
			NBT_Node nodeV6Contents{};
			auto &cpdV6Contents = nodeV6Contents.SetCompound();

			//别问为什么映射这么奇怪，id是uuid，type才是id，name是组件，问mojang去，无敌了
			if (pUuid->IsString())
			{
				cpdV6Contents.PutString(MU8STR("id"), std::move(pUuid->GetString()));
			}
			else if (pUuid->IsIntArray())
			{
				NBT_Type::String strUuid{};
				UUID uuid{};
				if (!IntArray2UUID(pUuid->GetIntArray(), uuid))
				{
					return false;
				}

				cpdV6Contents.PutString(MU8STR("id"), Uuid2String(uuid));
			}
			else//必须要是至少一个正确类型，否则失败
			{
				return false;
			}

			//前面失败提前返回，此插入必须在之后
			cpdV6Contents.PutString(MU8STR("type"), MapEntityTypeIdForDisplay(*pId, iV7McDataVersion));
			
			auto *pName = cpdV7ClickEvent.Has(MU8STRV("name"));//可选
			if (pName != NULL)
			{
				switch (pName->GetTag())
				{
				case NBT_TAG::String:
					{
						cpdV6Contents.PutString(MU8STR("name"), std::move(pName->GetString()));
					}
					break;
				case NBT_TAG::Compound:
				case NBT_TAG::List:
					{
						NBT_Node nodeV6TextComponent{};
						Invoker::ProcessOrMove<ProcessTextComponentConversion<false>>(*pName, nodeV6TextComponent, iV7McDataVersion);
						cpdV6Contents.Put(MU8STR("name"), std::move(nodeV6TextComponent));
					}
					break;
				default:
					{
						//ignored
					}
					break;
				}
			}

			//准备就绪，一次性插入
			cpdV6Tag.PutString(MU8STRV("action"), std::move(*pAction));
			cpdV6Tag.Put(MU8STRV("contents"), std::move(nodeV6Contents));
		}
		break;
	default:
		{
			return false;
		}
		break;
	}

	return true;
}



NBT_Type::Compound MakeEmptyTextComponent(void)
{
	return NBT_Type::Compound{ { MU8STRV("text"), MU8STR("") }, };
}

//统一fallback为目标对象根，列表返回其余元素，并在外层作为extra
void ExtractFallbackRoot(NBT_Node &nodeFallback, NBT_Type::Compound &cpdRoot, NBT_Type::List &listSiblings)
{
	switch (nodeFallback.GetTag())
	{
	case NBT_TAG::List://列表根第一个元素是根组件，其余元素是siblings
		{
			auto &listFallback = nodeFallback.GetList();
			if (listFallback.Empty())
			{
				cpdRoot = MakeEmptyTextComponent();
				break;
			}

			//递归第一层
			ExtractFallbackRoot(listFallback.Get(0), cpdRoot, listSiblings);

			//其余放入sibilings
			for (size_t i = 1; i < listFallback.Size(); ++i)
			{
				listSiblings.AddBack(std::move(listFallback.Get(i)));
			}
		}
		break;
	case NBT_TAG::String:
		cpdRoot.PutString(MU8STRV("text"), std::move(nodeFallback.GetString()));
		break;
	case NBT_TAG::Compound:
		cpdRoot = std::move(nodeFallback.GetCompound());
		break;
	default:
		cpdRoot = MakeEmptyTextComponent();
		break;
	}
}

//fallback根内容/样式为用外层style覆盖，fallback siblings做外层extra。
void MergeObjectFallback(NBT_Type::Compound &cpdOuter, NBT_Node &nodeFallback, NBT_Type::Compound &cpdRoot)
{
	NBT_Type::List listFallbackSiblings{};
	ExtractFallbackRoot(nodeFallback, cpdRoot, listFallbackSiblings);

	static const NBT_Type::String::View sArrTextStyleKeys[] =
	{
		MU8STRV("color"),
		MU8STRV("shadow_color"),
		MU8STRV("bold"),
		MU8STRV("italic"),
		MU8STRV("underlined"),
		MU8STRV("strikethrough"),
		MU8STRV("obfuscated"),
		MU8STRV("clickEvent"),
		MU8STRV("hoverEvent"),
		MU8STRV("insertion"),
		MU8STRV("font"),
	};

	//外层style覆盖fallback
	for (const auto &key : sArrTextStyleKeys)
	{
		if (auto *pStyle = cpdOuter.Has(key))
		{
			cpdRoot.Put(key, std::move(*pStyle));
		}
	}

	//解出extra，没有则添加
	auto &listExtra = cpdRoot.TryPutList(MU8STRV("extra"), NBT_Type::List{}).first->second.GetList();

	//siblings合并
	listExtra.Merge(std::move(listFallbackSiblings));

	//外层extra合并
	if (auto *pOuterExtra = cpdOuter.HasList(MU8STRV("extra")); pOuterExtra != NULL)
	{
		listExtra.Merge(std::move(*pOuterExtra));
	}

	if (listExtra.Empty())
	{
		cpdRoot.Remove(MU8STRV("extra"));
	}
}

//进行映射，因为所有文本注解都从这里转换，MC WIKI已经无法提供更多信息，从Java多版本源代码分析格式变动
template<bool bRoot>
void ProcessTextComponentConversion(NBT_Node &nodeTextComponent, NBT_Node &nodeTextConversion, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	using TextComponentCtx = MappingContext<>;//TextComponent无特殊槽位
	using TextComponentRules = Rules<TextComponentCtx>;
	using TextComponentMapping = TagMapping<TextComponentRules>;
	using R = TextComponentRules;

	static const TextComponentMapping mapProcess =
	{
		{ MU8STRV("click_event"),	R::RenameTransfer<MU8RAW("clickEvent"),	ProcessClickEvent> },
		{ MU8STRV("hover_event"),	R::RenameTransfer<MU8RAW("hoverEvent"),	ProcessHoverEvent> },
		{ MU8STRV("extra"),			R::RenameTransfer<MU8RAW("extra"),		ProcessTextComponentConversion<false>> },//此处递归，因为extra是递归结构，内部可以继续存储TextComponentTag
		{ MU8STRV("with"),			R::RenameTransfer<MU8RAW("with"),		ProcessTextComponentConversion<false>> },//此处递归，因为with是递归结构，内部可以继续存储TextComponentTag
		{ MU8STRV("separator"),		R::RenameTransfer<MU8RAW("separator"),	ProcessTextComponentConversion<false>> },//此处递归，因为separator是递归结构，内部可以继续存储TextComponentTag
		{ MU8STRV("fallback"),		R::RenameTransfer<MU8RAW("fallback"),	ProcessTextComponentConversion<false>> },//此处递归，因为fallback是递归结构，内部可以继续存储TextComponentTag
	};

	switch (nodeTextComponent.GetTag())
	{
	case NBT_TAG::Compound:
		{
			auto &cpdTextConversion = nodeTextConversion.SetCompound();

			TextComponentCtx ctx{};
			mapProcess.DoMapping(GetCompound(nodeTextComponent), cpdTextConversion, ctx, iV7McDataVersion);

			//至少包含其中之一的字段
			static const NBT_Type::String::View svArrKeyTest[] =
			{
				MU8STRV("text"),
				MU8STRV("translate"),
				MU8STRV("score"),
				MU8STRV("selector"),
				MU8STRV("keybind"),
				MU8STRV("nbt"),
			};

			bool bHasAtLeastOne = false;
			for (const auto &key : svArrKeyTest)
			{
				if (cpdTextConversion.Contains(key))
				{
					bHasAtLeastOne = true;
				}
			}

			if (bHasAtLeastOne)
			{
				break;
			}

			//一个都没有，为了防止解析错误，至少添加一个
			//首先检查fallback是否存在，存在用fallback内容替换当前
			auto *pFallback = cpdTextConversion.Has(MU8STRV("fallback"));
			if (pFallback != NULL)
			{
				NBT_Type::Compound cpdMerged{};
				MergeObjectFallback(cpdTextConversion, *pFallback, cpdMerged);
				cpdTextConversion = std::move(cpdMerged);
				break;
			}

			//啥也没有，只能走默认空text回退
			cpdTextConversion.PutString(MU8STRV("text"), MU8STR(""));
		}
		break;
	case NBT_TAG::List://对每个list项递归处理
		{
			auto &listTextComponent = GetList(nodeTextComponent);
			auto &listTextConversion = nodeTextConversion.SetList();

			listTextConversion.Reserve(listTextComponent.Size());
			for (auto &itText : listTextComponent)
			{
				Invoker::ProcessSuccOnly<ProcessTextComponentConversion<false>>(itText, listTextConversion.AddBack(NBT_Node{}), iV7McDataVersion);//插入并转换
			}
		}
		break;
	case NBT_TAG::String:
		{
			nodeTextConversion = std::move(nodeTextComponent);
		}
		break;
	default://unknown type
		{
			if constexpr (!bRoot)
			{
				nodeTextConversion = std::move(nodeTextComponent);//fallback
			}
			return;
		}
		break;
	}
}


bool IsBoolKey(const NBT_Type::String &key)
{
	static const std::unordered_set<NBT_Type::String> setBoolKeys =
	{
		MU8STR("bold"),
		MU8STR("italic"),
		MU8STR("underlined"),
		MU8STR("strikethrough"),
		MU8STR("obfuscated"),
		MU8STR("interpret"),
	};

	return setBoolKeys.contains(key);
}

//内部函数：调用语义，如果目标只接受字符串，那么直接完整调用，否则如果目标本身是字符串列表，就应该外部解包后挨个调用
//备注，1.21.5前的JSON字符串混入了新组件格式，根据实际情况，极度复杂，选择放弃处理。
bool ProcessTextComponent(NBT_Node &nodeTextComponent, NBT_Type::String &strRawJsonText, const NBT_Type::Int iV7McDataVersion)
{
	NBT_Node nodeTextConversion{};
	Invoker::ProcessSuccOnly<ProcessTextComponentConversion<true>>(nodeTextComponent, nodeTextConversion, iV7McDataVersion);//进行全部的映射转换

	switch (nodeTextConversion.GetTag())
	{
	case NBT_TAG::String:
		{
			strRawJsonText = NBTJsonHelper::RawStringToJsonString(GetString(nodeTextConversion));
		}
		break;
	case NBT_TAG::Compound:
		{
			auto &cpdText = GetCompound(nodeTextConversion);
			strRawJsonText = NBTJsonHelper::JsonSerialize<IsBoolKey>(cpdText);//转化为json字符串（自动转义特殊字符）
		}
		break;
	case NBT_TAG::List:
		{
			auto &listText = GetList(nodeTextConversion);
			strRawJsonText = NBTJsonHelper::JsonSerialize<IsBoolKey>(listText);//转化为json字符串（自动转义特殊字符）
		}
		break;
	default:
		return false;
		break;
	}

	return true;
}
//TODO:文本组件