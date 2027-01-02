#include "LitematicConversion.h"

#include "RegionConversion.hpp"

#define STR_I(x) #x
#define NUM_TO_STR(x) STR_I(x)

bool ConvertLitematicData_V7_To_V6(NBT_Type::Compound &cpdV7Input, NBT_Type::Compound &cpdV6Output, std::string &strErrorMessage)
{
	//尝试获取唯一根部
	if (cpdV7Input.Size() != 1)
	{
		strErrorMessage = cpdV7Input.Empty() ?
			"Root node is missing! (expect exactly one)" :
			"Root node is ambiguous! (expect exactly one)";
		return false;
	}

	//必须要是Compound
	auto *pRoot = cpdV7Input.begin()->second.GetIfCompound();
	const auto &strRootName = cpdV7Input.begin()->first;
	if (pRoot == NULL)
	{
		strErrorMessage = "Root node is not a Compound type! (expected Compound)";
		return false;
	}

	//获取根部，并插入根部，最后获取根部引用
	auto &cpdV7DataRoot = *pRoot;
	auto &cpdV6DataRoot = cpdV6Output.PutCompound(strRootName, {}).first->second.GetCompound();//拷贝原先的V7根部名称

	//先处理版本信息
	auto *pMinecraftDataVersion = cpdV7DataRoot.HasInt(MU8STR("MinecraftDataVersion"));
	//auto *pVersion = cpdV7DataRoot.HasInt(MU8STR("Version"));
	//auto *pSubVersion = cpdV7DataRoot.HasInt(MU8STR("SubVersion"));

	//版本验证
	if (pMinecraftDataVersion == NULL || *pMinecraftDataVersion <= V6_MINECRAFT_DATA_VERSION_END)// || (pVersion == NULL || *pVersion <= V6_LITEMATIC_VERSION)//投影版本检测去除，仅关注MC版本
	{
		strErrorMessage = "MinecraftDataVersion Error! (must be > " NUM_TO_STR(V6_MINECRAFT_DATA_VERSION_END) ")";
		return false;
	}

	//基础数据
	if (!TryMove(cpdV7DataRoot, cpdV6DataRoot, MU8STR("Metadata")))//直接转移所有权，消除拷贝
	{
		strErrorMessage = "Metadata not found!";
		return false;
	}

	//设置基础版本信息
	cpdV6DataRoot.PutInt(MU8STR("MinecraftDataVersion"), V6_MINECRAFT_DATA_VERSION_SAFE);
	cpdV6DataRoot.PutInt(MU8STR("Version"), V6_LITEMATIC_VERSION);
	cpdV6DataRoot.PutInt(MU8STR("SubVersion"), V6_LITEMATIC_SUBVERSION);

	//获取
	auto *pRegions = cpdV7DataRoot.HasCompound(MU8STR("Regions"));
	if (pRegions == NULL)
	{
		strErrorMessage = "Regions not found!";
		return false;
	}

	//插入选区根
	auto &cpdV6Regions = cpdV6DataRoot.PutCompound(MU8STR("Regions"), {}).first->second.GetCompound();

	//遍历选区
	for (auto &[sV7RegionName, nodeV7RegionData] : *pRegions)
	{
		if (!nodeV7RegionData.IsCompound())
		{
			strErrorMessage = std::format("ProcessRegion [{}] fail: Region not Compound!", sV7RegionName.ToCharTypeUTF8());
			return false;
		}

		auto &cpdNewV6RegionData = cpdV6Regions.PutCompound(sV7RegionName, {}).first->second.GetCompound();
		if (!ProcessRegion(nodeV7RegionData.GetCompound(), cpdNewV6RegionData, *pMinecraftDataVersion, strErrorMessage))
		{
			strErrorMessage = std::format("ProcessRegion [{}] fail: {}", sV7RegionName.ToCharTypeUTF8(), strErrorMessage);
			return false;
		}
	}

	return true;
}


#ifndef L7T6_TOOL_VERSION
#define L7T6_TOOL_VERSION "dev-local"
#endif

#ifndef L7T6_TOOL_COMMIT_HASH
#define L7T6_TOOL_COMMIT_HASH "unknown"
#endif

#define L7T6_TOOL_VERSION_INFO (L7T6_TOOL_VERSION "-" L7T6_TOOL_COMMIT_HASH)

std::string_view GetToolVersion(void) noexcept
{
	return std::string_view{ L7T6_TOOL_VERSION, sizeof(L7T6_TOOL_VERSION) - sizeof("") };
}

std::string_view GetToolCommitHash(void) noexcept
{
	return std::string_view{ L7T6_TOOL_COMMIT_HASH, sizeof(L7T6_TOOL_COMMIT_HASH) - sizeof("") };
}

std::string_view GetToolVersionInfo(void) noexcept
{
	return std::string_view{ L7T6_TOOL_VERSION_INFO, sizeof(L7T6_TOOL_VERSION_INFO) - sizeof("") };
}


/*
# TODO: 用 SourceProfile 替代散落的版本判断

> 触发时机：下次 Mojang 改动、需要维护转换时实施。
> 目标：版本号只在入口看一次，转换代码只问“这个版本长什么样”。

## 核心思路

- 现在各子例程收 `int mcVer` 并各自 `if (mcVer >= X)`，版本知识散落各处。
- 改为：入口根据版本号 `SelectProfile` 一次，得到 `const SourceProfile&`，
  之后所有转换函数原样传递它，不再接触版本号。
- Profile = “版本的样子”的**只读描述**（编译期 constexpr 常量）：
  - 普通字段：版本间不同的**值**（键名、开关、默认值），字段名本身就是命名谓词
  - 函数指针：版本间不同的**做法**（策略函数），相当于按版本的二级分派 / 手写虚表
- 二级分派：注册表（如 R::RenameTransfer）按字段/ID 分派是第一级，
  Profile 按版本分派是第二级。
- Profile 按**领域**分组（Text / Item / Entity / BlockEntity ...），
  每个领域只用自己的子表，由领域内部决定怎么用。
- 跨领域递归（实体 -> 物品 -> 文本）时把**整个** Profile 原样往下传。
- **读按版本分派，写只有一份**（所有源版本最后走同一个 WriteXxxV6）。
  如果写也要按源版本分派，说明中间态还没填平差异，应补中间态的字段。

## Profile vs 中间态（不要混）

|          | Profile                    | 中间态（ItemExtra 等）     |
|----------|----------------------------|---------------------------|
| 内容     | 版本的样子：键名/开关/读函数 | 这一个对象读出来的数据     |
| 生命周期 | 编译期常量，全文件一个     | 每次调用栈上现场构造       |
| 可变性   | 只读                       | 读写                      |

- 中间态要能装下源的全部信息，信息压缩只在 WriteXxxV6 里发生一次。

## 示例

```cpp
// ---- 领域子表：直接存值（不要用引用成员） ----
struct TextProfile   { void (*read)(const NBT &, TextData &); };
struct ItemProfile   { std::string_view countKey;               // "Count" / "count"
					   void (*readExtra)(const NBT &, ItemExtra &); };
struct EntityProfile { ... };

struct SourceProfile {
	TextProfile   text;
	ItemProfile   item;
	EntityProfile entity;
};

// ---- 定义复用：没变的领域沿用旧子表 ----
constexpr ItemProfile   kItemOld{ "Count", ReadExtra_Tag };
constexpr ItemProfile   kItemNew{ "count", ReadExtra_Components };
constexpr SourceProfile kProfA{ kTextOld, kItemOld, kEntityOld };
constexpr SourceProfile kProfB{ kTextNew, kItemNew, kEntityOld };

// ---- 唯一出现版本号的地方；魔数写成命名常量 ----
constexpr int kDataVer_1_20_5 = 3837; // 示意值，实施时核对
const SourceProfile &SelectProfile(int dataVer)
{
	return dataVer >= kDataVer_1_20_5 ? kProfB : kProfA;
}

// ---- 转换：读按版本分派，写只有一份，递归传整个 p ----
void ConvertText(const NBT &in, NBT &out, const SourceProfile &p)
{
	TextData t;                 // 中间态：栈上局部
	p.text.read(in, t);
	WriteTextV6(out, t);
}

void ConvertItem(const NBT &in, NBT &out, const SourceProfile &p)
{
	ItemExtra e;
	p.item.readExtra(in, e);    // 版本差异在这里被填平
	ConvertText(e.name, outName, p);
	WriteItemV6(out, in[p.item.countKey], e);
}

void ConvertEntity(const NBT &in, NBT &out, const SourceProfile &p)
{
	for (auto &it : Items(in, p)) ConvertItem(it, outItem, p);
	...
}

// ---- 注册函数：Profile 从上下文拿，不在这里 SelectProfile ----
// 若签名固定加不了参数，把 const SourceProfile * 放进现有转换上下文/状态对象。
void SomeRegisteredTransfer(const NBT &in, NBT &out, Ctx &ctx)
{
	const SourceProfile &p = *ctx.profile;
	...
}

// ---- 例外：嵌套数据自带版本号，只覆盖受影响的领域 ----
SourceProfile q = p;
q.item = SelectItemProfile(nestedVer);
ConvertNested(in, out, q);
```

## 规则 / 注意

- Profile 在入口选一次，以 const& 一路传递；不做全局变量。
- 子表默认存值（小、可复制、便于 q.item = ... 这种部分覆盖）。
  子表变大或需要按身份比较时改用 const X *；大映射表用 std::span 指向外部 constexpr 数组。
  不用引用成员（不可重绑、不可赋值、有悬垂风险）。
- 有了 Profile 后不再留“命名谓词函数”：每个谓词直接变成一个 Profile 字段。
- Profile 只回答“这个版本长什么样”，不决定“怎么转”，不塞业务逻辑。
- 只有一处用到的微小差异可以先不进 Profile。
- 避免：虚基类+每版本派生类（大量重复）、模板参数化版本（无收益、拖慢编译）。

## 相关决策（备忘）

- 保持点对点转换到 V6，不做 Via 式相邻版本链：链式信息量 <= 链上最窄版本，
  近似替换会累积；只有一个目标版本时没有收益。
- 用“相邻 diff 做研究，点对点写代码”：维护一份字段谱系文档（哪个字段在哪版改名/拆分/改语义）。
- 源版本变多后，函数 Profile 自然演进成“源版本适配器 + 宽中间态 + 单一 V6 写出器”。
- 配置化只用于纯键值映射表（最好构建期生成 constexpr），带条件的一律留在 C++。
*/
