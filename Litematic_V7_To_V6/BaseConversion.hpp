#pragma once

#include <nbt_cpp/NBT_All.hpp>

#include "TagMappings.hpp"
#include "ItemMappings.hpp"

#include "ConversionTools.hpp"
#include "JsonSerialize.hpp"
#include "UUID_Tools.hpp"

#include <utility>
#include <unordered_map>

//定义
//#define MC_1_21_5_MINECRAFT_DATA_VERSION 4325//物品组件二次修改关键版本
#define MC_1_21_4_MINECRAFT_DATA_VERSION 4189//文本组件修改关键版本
#define MC_1_21_2_MINECRAFT_DATA_VERSION 4080//属性ID修改关键版本
#define MC_1_21_0_MINECRAFT_DATA_VERSION 3953//属性uuid+name → id关键版本
//转换器仅接受1.20.5+之后的版本

//前向声明
void ProcessEntity(NBT_Type::Compound &cpdV7EntityData, NBT_Type::Compound &cpdV6EntityData, const NBT_Type::Int iV7McDataVersion);
void ProcessTileEntity(NBT_Type::Compound &cpdV7TileEntityData, NBT_Type::Compound &cpdV6TileEntityData, const NBT_Type::Int iV7McDataVersion);
void ProcessComponentsTag(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::String &strItemId, const NBT_Type::Int iV7McDataVersion);
bool ProcessTextComponent(NBT_Node &nodeTextComponent, NBT_Type::String &strRawJsonText, const NBT_Type::Int iV7McDataVersion);

NBT_Type::String MapEntityTypeIdForDisplay(NBT_Type::String &strId, const NBT_Type::Int iV7McDataVersion);

void ProcessItems(NBT_Type::List &listV7Tag, NBT_Type::List &listV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag);
bool ProcessSingleItem(NBT_Type::Compound &cpdV7Tag, NBT_Type::Compound &cpdV6Tag, const NBT_Type::Int iV7McDataVersion, ProcessWithOutTag);

enum class HideFlag : NBT_Type::Int
{
	ENCHANTMENTS	= 1 << 0,	//附魔名
	MODIFIERS		= 1 << 1,	//属性修饰符
	UNBREAKABLE		= 1 << 2,	//无法破坏
	CAN_DESTROY		= 1 << 3,	//可破坏
	CAN_PLACE		= 1 << 4,	//可放置
	ADDITIONAL		= 1 << 5,	//物品自身附加提示
	DYE				= 1 << 6,	//染色
	UPGRADES		= 1 << 7,	//盔甲纹饰
};

//use <= MC_1_21_4_MINECRAFT_DATA_VERSION
void TrySetHideFlags(NBT_Type::Compound &cpdV7, NBT_Type::Int &iHideFlags, HideFlag tag)
{
	if (auto *pShow = cpdV7.HasByte(MU8STRV("show_in_tooltip")); pShow != NULL && *pShow == 0)
	{
		iHideFlags |= std::underlying_type_t<HideFlag>(tag);
	}
}

//TODO:大量重构复杂重复逻辑为TryRenameMove等辅助函数，减少代码
//TODO:尽量重构那些ProcessCanBreak、ProcessAttributeModifiers之类的函数内部处理值的方式，除非多个值，否则改成编译期绑定比如ProcessAttributeModifiers<MU8RAW("AttributeModifiers")>
//TODO:MUSTR尽量全改MU8STRV，NBT库全线支持透明查找
//TODO:HideFlags完善（物品相关）
//TODO:CanPlace、CanBreak等物品其它属性转换，方块状态谓词转换
//TODO:其它组件转换
//TODO:方块替换功能（配置文件与LUA脚本支持）
//TODO:方块实体替换功能（仅LUA脚本支持）
//TODO:全面重构注册表，用模板自动匹配+注册式编译期绑定API替代原始普通绑定，并处理类型回退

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
				[&](auto &strIn, auto &iOut)
				{
					iOut = DyeColorMap(strIn);
					return true;
				},
				NBT_Type::Int{ 0 }//fallback
			);

			//查找并映射图样
			(void)TryRenameTransfer<NBT_TAG::String, NBT_TAG::String>(
				cpdV7Entry, MU8STR("pattern"),
				cpdV6Entry, MU8STR("Pattern"),
				[&](auto &strIn, auto &strOut)
				{
					strOut = BannerPatternMap(strIn);
					return true;
				},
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

	auto *pProperties = cpdV7Tag.Has(MU8STR("properties"));
	if (pProperties == NULL)
	{
		return;//提前返回（后面几个都是，不丢弃数据fallback，总是保留）
	}

	NBT_Type::List listTextures;
	if (pProperties->IsList())
	{
		TryTransferList<NBT_TAG::Compound, NBT_TAG::Compound>(
			pProperties->GetList(),
			listTextures,
			[&](auto &cpdV7Entry, auto &cpdV6Entry, size_t i)
			{
				//必须有名称且为纹理
				auto *pName = cpdV7Entry.HasString(MU8STR("name"));
				if (pName == NULL || *pName != MU8STRV("textures"))
				{
					return false;
				}

				//必须有纹理数据
				if (!TryRenameMove(cpdV7Entry, MU8STR("value"), cpdV6Entry, MU8STR("Value")))
				{
					return false;
				}

				//可选签名
				(void)TryRenameMove(cpdV7Entry, MU8STR("signature"), cpdV6Entry, MU8STR("Signature"));
				return true;
			}
		);
	}
	else if (pProperties->IsCompound())
	{
		auto *pTextures = GetCompound(*pProperties).HasList(MU8STR("textures"));
		if (pTextures == NULL)
		{
			return;//不存在样式
		}

		TryTransferList<NBT_TAG::String, NBT_TAG::Compound>(
			*pTextures,
			listTextures,
			[&](auto &strTexture, auto &cpdV6Entry, size_t i)
			{
				cpdV6Entry.PutString(MU8STR("Value"), std::move(strTexture));
				return true;
			}
		);
	}
	else//无法解析的类型
	{
		return;
	}

	if (!listTextures.Empty())
	{
		cpdV6Tag.PutCompound(MU8STR("Properties"),
			NBT_Type::Compound{ 
				{ MU8STR("textures"), NBT_Node{ std::move(listTextures) } },
			}
		);
	}

	return;
}
