#pragma once

#include "BaseConversion.hpp"
#include "BlockMappings.hpp"

void ProcessBlock(NBT_Type::Compound &cpdV7BlockData, NBT_Type::Compound &cpdV6BlockData, const NBT_Type::Int iV7McDataVersion)
{
	//目前，仅有name-name映射，没有方块state的相关处理，暂时不使用复杂方案，仅对name进行映射，有需要后续再改
	cpdV6BlockData = std::move(cpdV7BlockData);
	auto *pBlockName = cpdV6BlockData.HasString(MU8STR("Name"));
	if (pBlockName != NULL)
	{
		(void)BlockNameMap(*pBlockName, *pBlockName, iV7McDataVersion);//直接映射并替换，如果失败不会进行替换
	}
}

//WTF什么叫26.3+给我改了，Name->id，Properties->properties
//何意味啊Ojang？没M了？
//TODO:转换，查验是否有其它依赖Block的部分，改成依赖Block字段映射，不再直接查找，
//顺便投影本身高版本序列化还是老格式，但是兼容新格式读取，转换之前，扫一遍有没有id的和prop小写的，有的就转老格式，否则不动
