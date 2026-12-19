#pragma once

#include <nbt_cpp/NBT_All.hpp>

#include "McVersions.hpp"
#include "TagMappings.hpp"
#include "ItemMappings.hpp"

#include "ConversionTools.hpp"
#include "JsonSerialize.hpp"
#include "UUID_Tools.hpp"

#include <utility>
#include <unordered_map>

//前向声明
void ProcessEntity(NBT_Type::Compound &cpdV7EntityData, NBT_Type::Compound &cpdV6EntityData, const NBT_Type::Int iV7McDataVersion);
void ProcessTileEntity(NBT_Type::Compound &cpdV7TileEntityData, NBT_Type::Compound &cpdV6TileEntityData, const NBT_Type::Int iV7McDataVersion);
void ProcessComponentsTag(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::String &strItemId, const NBT_Type::Int iV7McDataVersion);
bool ProcessTextComponent(NBT_Node &nodeTextComponent, NBT_Type::String &strRawJsonText, const NBT_Type::Int iV7McDataVersion);

NBT_Type::String MapEntityTypeIdForDisplay(NBT_Type::String &strId, const NBT_Type::Int iV7McDataVersion);

void ProcessItems(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag);
bool ProcessSingleItem(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag);

//use <= MC_1_21_4_MINECRAFT_DATA_VERSION
void TrySetHideFlags(NBT_Type::Compound &cpdV7, NBT_Type::Int &iHideFlags, HideFlag tag)
{
	if (auto *pShow = cpdV7.HasByte(MU8STRV("show_in_tooltip")); pShow != NULL && *pShow == 0)
	{
		iHideFlags |= std::underlying_type_t<HideFlag>(tag);//bit set
	}
}

//需要对照mc源代码，重构完后开始
//TODO:源码对照与校验：Item、Text、Entity、TileEntity
//TODO:其它组件转换

//下面无线延期
//TODO:MUSTR尽量全改MU8STRV，NBT库全线支持透明查找
//TODO:方块替换功能（配置文件与LUA脚本支持）
//TODO:方块实体替换功能（仅LUA脚本支持）

bool ProcessBlockPos(NBT_Type::IntArray &iarrV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	//V7为IntArray顺序存储的xyz坐标
	//V6为Compound打包的x、y、z的Int类型成员
	//坐标只有3个
	if (iarrV7Tag.size() != 3)
	{
		return false;
	}

	cpdV6Tag.PutInt(MU8STR("X"), iarrV7Tag[0]);
	cpdV6Tag.PutInt(MU8STR("Y"), iarrV7Tag[1]);
	cpdV6Tag.PutInt(MU8STR("Z"), iarrV7Tag[2]);

	return true;
}

void ProcessBees(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
		listV7Tag,
		listV6Tag,
		[&](auto &cpdV7Entry, auto &cpdV6Entry, size_t i)
		{
			(void)TryRenameMove<NBT_TAG::Int>(cpdV7Entry, MU8STR("ticks_in_hive"), cpdV6Entry, MU8STR("TicksInHive"), 0);
			(void)TryRenameMove<NBT_TAG::Int>(cpdV7Entry, MU8STR("min_ticks_in_hive"), cpdV6Entry, MU8STR("MinOccupationTicks"), 0);

			//处理实体数据转换
			(void)TryRenameTransfer<NBT_TAG::Compound, NBT_TAG::Compound>(
				cpdV7Entry, MU8STR("entity_data"),
				cpdV6Entry, MU8STR("EntityData"),
				[&iV7McDataVersion](auto &cpdIn, auto &cpdOut)
				{
					//实体转换代理
					ProcessEntity(cpdIn, cpdOut, iV7McDataVersion);
					return true;
				},
				NBT_Type::Compound{}//fallback
			);

			return true;
		}
	);

	return;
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

void ProcessPatterns(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
		listV7Tag, listV6Tag,
		[&](auto &cpdV7Entry, auto &cpdV6Entry, size_t i)
		{
			//查找并映射颜色
			(void)TryRenameTransfer<NBT_TAG::String, NBT_TAG::Int>(
				cpdV7Entry, MU8STR("color"),
				cpdV6Entry, MU8STR("Color"),
				TransferMapper<DyeColorMap>,
				NBT_Type::Int{ 0 }//fallback
			);

			//查找并映射图样
			(void)TryRenameTransfer<NBT_TAG::String, NBT_TAG::String>(
				cpdV7Entry, MU8STR("pattern"),
				cpdV6Entry, MU8STR("Pattern"),
				TransferMapper<BannerPatternMap>,
				MU8STR("b")//fallback
			);
			return true;
		}
	);

	return;
}

bool ProcessTextComponentTag(NBT_Node &nodeV7Tag, NBT_Type::String &strV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	//1.21.4及以前无需修改（具体问题参考ProcessTextComponentListTag中的说明）
	if (iV7McDataVersion <= MC_1_21_4_MINECRAFT_DATA_VERSION)
	{
		return false;//总是走fallback原样返回
	}

	//1.21.4后修改
	//目标只能是字符串，不论是str、cpd、list都直接序列化为字符串
	return ProcessTextComponent(nodeV7Tag, strV6Tag, iV7McDataVersion);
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

void ProcessSkullProfile(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag)
{
	//UUID
	(void)TryRenameMove<NBT_TAG::IntArray>(cpdV7Tag, MU8STR("id"), cpdV6Tag, MU8STR("Id"));
	//Name
	(void)TryRenameMove<NBT_TAG::String>(cpdV7Tag, MU8STR("name"), cpdV6Tag, MU8STR("Name"));

	auto *pProperties = cpdV7Tag.HasList(MU8STR("properties"));
	if (pProperties == NULL)
	{
		return;//提前返回（后面几个都是，不丢弃数据fallback，总是保留）
	}

	NBT_Type::Compound cpdProperties{};
	for (auto &itV7Entry : *pProperties)
	{
		if (!itV7Entry.IsCompound())
		{
			continue;//drop
		}

		auto &cpdV7Entry = itV7Entry.GetCompound();

		auto *pName = cpdV7Entry.HasString(MU8STR("name"));
		if (pName == NULL)
		{
			continue;//drop
		}

		//name作为key，合并多个到列表中，同名的多个则合并进同一个compound的列表尾部
		auto &listTextures = cpdProperties.TryPutList(*pName, {}).first->second.GetList();

		NBT_Type::Compound cpdV6Entry{};
		(void)TryRenameMove(cpdV7Entry, MU8STR("value"), cpdV6Entry, MU8STR("Value"));
		(void)TryRenameMove(cpdV7Entry, MU8STR("signature"), cpdV6Entry, MU8STR("Signature"));
		if (!cpdV6Entry.Empty())
		{
			listTextures.AddBackCompound(std::move(cpdV6Entry));
		}
	}

	if (!cpdProperties.Empty())
	{
		cpdV6Tag.PutCompound(MU8STR("Properties"), std::move(cpdProperties));
	}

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
