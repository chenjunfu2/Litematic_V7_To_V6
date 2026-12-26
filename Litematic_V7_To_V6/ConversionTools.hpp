#pragma once

#include <unordered_map>
#include <functional>
#include <utility>
#include <type_traits>
#include <concepts>
#include <optional>
#include <initializer_list>
#include <tuple>
#include <charconv>
#include <system_error>
#include <array>
#include <bit>
#include <stddef.h>

#include <nbt_cpp/NBT_Node.hpp>
#include <util/MyAssert.hpp>
//#define TL_TEST
#include <util/TypeList.hpp>

template<typename T>
using Bare_T = std::remove_cvref_t<T>;

template<typename T>
concept IsBare = std::same_as<Bare_T<T>, T>;

template<typename T, template<typename...> typename Templ>//T:实例化 Templ:模板
struct IsSpecializationOfImpl : public std::false_type
{};

template<template<typename...> typename Templ, typename... Ts>//Templ:模板 Ts:模板类型
struct IsSpecializationOfImpl<Templ<Ts...>, Templ> : public std::true_type
{};

template<typename T, template<typename...> typename Templ>//T:实例化 Templ:模板
concept IsSpecializationOf = IsSpecializationOfImpl<T, Templ>::value;

template<typename S>
concept IsNBTKeyString = NBT_String_Helper::Is_NBT_String_Or_View<Bare_T<S>>;

#define RAWARR2STR(MUTF8RawArray) NBT_Type::String::View{ MUTF8RawArray.data(), MUTF8RawArray.size() }

template <typename T>
struct IsStdArrayImpl : std::false_type
{};

template <typename T, std::size_t N>
struct IsStdArrayImpl<std::array<T, N>> : std::true_type
{};

template <typename T>
concept IsStdArray = IsStdArrayImpl<Bare_T<T>>::value;

template<typename SL>
concept IsMU8StringArray = IsStdArray<SL> && std::same_as<typename Bare_T<SL>::value_type, MUTF8_Char_Type>;

template<auto F>//func f
#ifdef _MSC_VER
using FuncType_T = std::decay_t<decltype(F)>;//msvc bug
#else
using FuncType_T = decltype(F);
#endif

namespace Impl
{
template<NBT_TAG tagType>
requires(tagType <= NBT_TAG::ENUM_END)
struct TagToTypeSafe
{
	using type = NBT_Type::TagToType_T<tagType>;
};

template<>
struct TagToTypeSafe<NBT_TAG::ENUM_END>
{
	using type = NBT_Node;
};

static_assert(std::same_as<typename TagToTypeSafe<NBT_TAG::ENUM_END>::type, NBT_Node>);

template<typename T>
requires(NBT_Type::IsValidType_V<T> || std::same_as<T, NBT_Node>)
struct TypeToTagSafe
{
	static constexpr NBT_TAG value =
	[]
	{
		if constexpr (std::same_as<T, NBT_Node>)
		{
			return NBT_TAG::ENUM_END;
		}
		else
		{
			return NBT_Type::TypeTag_V<T>;
		}
	}();
};
}//---------------- Impl ----------------//



template<typename T>
constexpr NBT_TAG TypeToTagSafe_V = Impl::TypeToTagSafe<std::remove_cv_t<T>>::value;

template<NBT_TAG tagType>
using TagToTypeSafe_T = Impl::TagToTypeSafe<tagType>::type;


struct NoneValue//空值占位符
{};

template<typename T>
concept IsNoneValue = std::same_as<Bare_T<T>, NoneValue>;


template<NBT_TAG tagType = NBT_TAG::ENUM_END, typename DV = NoneValue, IsNBTKeyString SS, IsNBTKeyString ST>
requires
(
	IsNoneValue<DV> ||
	std::is_constructible_v<TagToTypeSafe_T<tagType>, DV>//如果NoneValue，那么前面短路，否则tagType是END，那么测试NBT_NODE，否则按类型要求测试
)
[[nodiscard]]
NBT_Node *TryRenameMove(NBT_Type::Compound &cpdSource, SS &&strSource, NBT_Type::Compound &cpdTarget, ST &&strTarget, DV &&defaultVal = DV{})
{
	if (NBT_Node *pSources = cpdSource.Has(std::forward<SS>(strSource));
		pSources != NULL && (tagType == NBT_TAG::ENUM_END || pSources->GetTag() == tagType))
	{
		return &cpdTarget.Put(std::forward<ST>(strTarget), std::move(*pSources)).first->second;//always no cast, is same type, move nbt_node pack
	}
	else
	{
		if constexpr (!IsNoneValue<DV>)
		{
			using Type_T = TagToTypeSafe_T<tagType>;//NBT_TAG::ENUM_END -> NBT_NODE
			if constexpr (std::same_as<Bare_T<DV>, Type_T>)
			{
				return &cpdTarget.Put(std::forward<ST>(strTarget), std::forward<DV>(defaultVal)).first->second;//no cast
			}
			else//requires DV constructible to Target_T
			{
				return &cpdTarget.Put(std::forward<ST>(strTarget), (Type_T)std::forward<DV>(defaultVal)).first->second;//cast
			}
		}
		else
		{
			return NULL;
		}
	}
}

template<NBT_TAG tagType = NBT_TAG::ENUM_END, typename DV = NoneValue, IsNBTKeyString SK>
requires
(
	requires(NBT_Type::Compound &cpdSource, NBT_Type::Compound &cpdTarget, SK &&strKey, DV &&defaultVal)
	{
		{
			TryRenameMove<tagType>(cpdSource, strKey, cpdTarget, std::forward<SK>(strKey), std::forward<DV>(defaultVal))
		} -> std::same_as<NBT_Node *>;
	}
)
[[nodiscard]]
NBT_Node *TryMove(NBT_Type::Compound &cpdSource, NBT_Type::Compound &cpdTarget, SK &&strKey, DV &&defaultVal = DV{})
{
	return TryRenameMove<tagType>(cpdSource, strKey, cpdTarget, std::forward<SK>(strKey), std::forward<DV>(defaultVal));//第一个str引用，第二个str走forward，因为总是先查询，然后才插入，不会导致访问已移动对象。
}

template<NBT_TAG tagSourceType, NBT_TAG tagTargetType, typename DV = NoneValue, IsNBTKeyString SS, IsNBTKeyString ST>
requires
(
	tagSourceType != tagTargetType &&
	tagSourceType < NBT_TAG::ENUM_END &&
	tagTargetType < NBT_TAG::ENUM_END &&
	std::is_constructible_v<NBT_Type::TagToType_T<tagTargetType>, NBT_Type::TagToType_T<tagSourceType> &&> &&
	(
		IsNoneValue<DV> ||
		std::is_constructible_v<NBT_Type::TagToType_T<tagTargetType>, DV>
	)
)
[[nodiscard]]
NBT_Node *TryRenameCast(NBT_Type::Compound &cpdSource, SS &&strSource, NBT_Type::Compound &cpdTarget, ST &&strTarget, DV &&defaultVal = DV{})
{
	using Source_T = NBT_Type::TagToType_T<tagSourceType>;
	using Target_T = NBT_Type::TagToType_T<tagTargetType>;

	do
	{
		NBT_Node *pSources = cpdSource.Has(std::forward<SS>(strSource));
		if (pSources == NULL)//find
		{
			break;
		}

		auto *pGet = pSources->GetIf<Source_T>();
		if (pGet == NULL)//get and cast
		{
			break;
		}

		return &cpdTarget.Put(std::forward<ST>(strTarget), (Target_T)std::move(*pGet)).first->second;//always cast

	} while (false);
	
	//fallback
	if constexpr (!IsNoneValue<DV>)
	{
		if constexpr (std::same_as<Bare_T<DV>, Target_T>)
		{
			return &cpdTarget.Put(std::forward<ST>(strTarget), std::forward<DV>(defaultVal)).first->second;//no cast
		}
		else//requires DV constructible to Target_T
		{
			return &cpdTarget.Put(std::forward<ST>(strTarget), (Target_T)std::forward<DV>(defaultVal)).first->second;//cast
		}
	}
	else
	{
		return NULL;
	}
}

template<NBT_TAG tagSourceType, NBT_TAG tagTargetType, typename DV = NoneValue, IsNBTKeyString SK>
requires
(
	requires(NBT_Type::Compound &cpdSource, NBT_Type::Compound &cpdTarget, SK &&strKey, DV &&defaultVal)
	{
		{
			TryRenameCast<tagSourceType, tagTargetType>(cpdSource, strKey, cpdTarget, std::forward<SK>(strKey), std::forward<DV>(defaultVal))
		} -> std::same_as<NBT_Node *>;
	}
)
[[nodiscard]]
NBT_Node *TryCast(NBT_Type::Compound &cpdSource, NBT_Type::Compound &cpdTarget, SK &&strKey, DV &&defaultVal = DV{})
{
	return TryRenameCast<tagSourceType, tagTargetType>(cpdSource, strKey, cpdTarget, std::forward<SK>(strKey), std::forward<DV>(defaultVal));//第一个str引用，第二个str走forward，因为总是先查询，然后才插入，不会导致访问已移动对象。
}

namespace Impl
{
template <typename F>
struct MapperFuncTraits;

template<typename F>
requires(requires{ &F::operator(); })
struct MapperFuncTraits<F>
	: public MapperFuncTraits<decltype(&F::operator())>//非泛型lambda转类成员
{};

template<typename C, typename R, typename In>
struct MapperFuncTraits<R(C:: *)(In) const>//类成员函数const
	: public MapperFuncTraits<R(*)(In)>//类成员转函数指针
{};

template<typename C, typename R, typename In>
struct MapperFuncTraits<R(C:: *)(In) const noexcept>//类成员函数const noexcept
	: public MapperFuncTraits<R(*)(In)>//类成员转函数指针
{};

template<typename C, typename R, typename In>
struct MapperFuncTraits<R(C:: *)(In)>//类成员函数noconst
	: public MapperFuncTraits<R(*)(In)>//类成员转函数指针
{};

template<typename C, typename R, typename In>
struct MapperFuncTraits<R(C:: *)(In) noexcept>//类成员函数noconst noexcept
	: public MapperFuncTraits<R(*)(In)>//类成员转函数指针
{};

template <typename Ret, typename In>
struct MapperFuncTraits<Ret(*)(In) noexcept>//普通函数指针noexcept
	: public MapperFuncTraits<Ret(*)(In)>
{};

template <typename Ret, typename In>
requires
(
	(std::same_as<Bare_T<In>, NBT_Node> || NBT_Type::IsValidType_V<Bare_T<In>>) &&
	(std::same_as<Bare_T<Ret>, NBT_Node> || NBT_Type::IsValidType_V<Bare_T<Ret>>)
)
struct MapperFuncTraits<Ret(*)(In)>//普通函数指针（主实现）
{
	using InType = In;
	using RetType = Ret;
};
}

template <typename T>
using MapperFuncTraits = Impl::MapperFuncTraits<T>;

template <typename T>
concept MapperFunc = requires{ typename MapperFuncTraits<T>::InType; };

template<MapperFunc auto MapFunc, bool bMoveIn = false>
bool TransferMapper(
	Bare_T<typename MapperFuncTraits<FuncType_T<MapFunc>>::InType> &tIn,
	Bare_T<typename MapperFuncTraits<FuncType_T<MapFunc>>::RetType> &tOut
)
{
	if constexpr (bMoveIn)
	{
		tOut = MapFunc(std::move(tIn));
	}
	else
	{
		tOut = MapFunc(tIn);
	}

	return true;//true always
}


template<NBT_TAG tagType = NBT_TAG::ENUM_END, NBT_TAG tagOutType = NBT_TAG::ENUM_END, typename DV = NoneValue, IsNBTKeyString SS, IsNBTKeyString ST, typename F>
requires
(
	tagType <= NBT_TAG::ENUM_END &&
	tagOutType <= NBT_TAG::ENUM_END &&
	std::same_as<std::invoke_result_t<F, TagToTypeSafe_T<tagType> &, TagToTypeSafe_T<tagOutType> &>, bool> &&//invoke_result_t失败良定义：原子约束满足性检查时，如果替换导致立即上下文中的类型或表达式无效，则约束不满足。
	(
		IsNoneValue<DV> ||
		std::same_as<Bare_T<DV>, NBT_Node> ||
		NBT_Type::IsValidType_V<Bare_T<DV>>
	)
)// use: [](NBT_Node/NBT_Type::xxx &v7Val, NBT_Node/NBT_Type::xxx &v6Val) -> bool {};
[[nodiscard]]
NBT_Node *TryRenameTransfer(NBT_Type::Compound &cpdSource, SS &&strSource, NBT_Type::Compound &cpdTarget, ST &&strTarget, F &&funcTransfer, DV &&defaultVal = DV{})
{
	do
	{
		NBT_Node *pSources = cpdSource.Has(std::forward<SS>(strSource));
		if (pSources == NULL)
		{
			break;
		}

		TagToTypeSafe_T<tagOutType> tmpTarget{};//根据要求准备类型
		if constexpr (tagType == NBT_TAG::ENUM_END)//不解包
		{
			if (!std::invoke(std::forward<F>(funcTransfer), *pSources, tmpTarget))
			{
				return NULL;//函数失败总是硬错误，跳过值
			}
		}
		else//constexpr
		{
			//这里必不可能为NBT_TAG::ENUM_END
			auto *pGet = pSources->GetIf<TagToTypeSafe_T<tagType>>();
			if (pGet == NULL)
			{
				break;//错误处理
			}

			if (!std::invoke(std::forward<F>(funcTransfer), *pGet, tmpTarget))
			{
				return NULL;//函数失败总是硬错误，跳过值
			}
		}

		//成功插入
		return &cpdTarget.Put(std::forward<ST>(strTarget), std::move(tmpTarget)).first->second;

	} while (false);
	
	//类型错误，软回退
	if constexpr (!IsNoneValue<DV>)
	{
		return &cpdTarget.Put(std::forward<ST>(strTarget), std::forward<DV>(defaultVal)).first->second;
	}
	else
	{
		return NULL;
	}
}

template<NBT_TAG tagType = NBT_TAG::ENUM_END, NBT_TAG tagOutType = NBT_TAG::ENUM_END, typename DV = NoneValue, IsNBTKeyString SK, typename F>
requires
(
	requires(NBT_Type::Compound &cpdSource, NBT_Type::Compound &cpdTarget, SK &&strKey, F &&funcTransfer, DV &&defaultVal)
	{
		{
			TryRenameTransfer<tagType, tagOutType>(cpdSource, strKey, cpdTarget, std::forward<SK>(strKey), std::forward<F>(funcTransfer), std::forward<DV>(defaultVal))
		} -> std::same_as<NBT_Node *>;
	}
)// use: [](NBT_Node/NBT_Type::xxx &v7Val, NBT_Node/NBT_Type::xxx &v6Val) -> bool {};
[[nodiscard]]
NBT_Node *TryTransfer(NBT_Type::Compound &cpdSource, NBT_Type::Compound &cpdTarget, SK &&strKey, F &&funcTransfer, DV &&defaultVal = DV{})
{
	return TryRenameTransfer<tagType, tagOutType>(cpdSource, strKey, cpdTarget, std::forward<SK>(strKey), std::forward<F>(funcTransfer), std::forward<DV>(defaultVal));//第一个str引用，第二个str走forward，因为总是先查询，然后才插入，不会导致访问已移动对象。
}

/*
TryTransferList：把 listSource 按顺序投影到 listTarget。

每个源元素最多产生一个目标元素，index 为源列表下标，从 0 开始，包含被跳过的元素。

两种模式：
1. tagType == NBT_TAG::ENUM_END（要求 DV = NoneValue）
   - 不检查元素类型，回调接收 NBT_Node&。
   - 回调返回 true：将输出追加到 listTarget。
   - 回调返回 false：跳过该元素。

2. tagType 为具体类型
   - 元素类型匹配：回调接收 TagToType_T<tagType>&。
	   返回 true 追加输出，返回 false 跳过。
   - 元素类型不匹配：不调用回调。
	   - DV == NoneValue：跳过该元素；
	   - DV == KeepElement：把原元素 move 到 listTarget；
	   - 其他 NBT_Node 或合法 NBT 类型：追加该默认值。

- 回调返回 false 永远只表示跳过，不使用 fallback/defaultVal。
- fallback 只在元素类型不匹配时触发。
- listTarget 必须由调用方准备好；函数只追加，不清空列表，也不检查列表类型。
- 函数没有整体返回值，每个元素独立处理。
*/

struct KeepElement//标记类型，仅TryTransferList使用
{};

template<NBT_TAG tagType = NBT_TAG::ENUM_END, NBT_TAG tagOutType = NBT_TAG::ENUM_END, typename DV = NoneValue, typename F>
requires
(
	tagType <= NBT_TAG::ENUM_END &&
	tagOutType <= NBT_TAG::ENUM_END &&
	std::same_as<std::invoke_result_t<F, TagToTypeSafe_T<tagType> &, TagToTypeSafe_T<tagOutType> &, size_t>, bool> &&//invoke_result_t失败良定义：原子约束满足性检查时，如果替换导致立即上下文中的类型或表达式无效，则约束不满足。
	(
		(tagType == NBT_TAG::ENUM_END && IsNoneValue<DV>) || //函数是形式1则DV必须是NoneValue，因为回退值永无作用
		(tagType < NBT_TAG::ENUM_END)//其余形式2则DV不做特别约束
	) &&
	(
		IsNoneValue<DV> ||
		std::same_as<Bare_T<DV>, KeepElement> ||
		std::same_as<Bare_T<DV>, NBT_Node> ||
		NBT_Type::IsValidType_V<Bare_T<DV>>
	)
)// use: [](NBT_Node/NBT_Type::xxx &v7Val, NBT_Node/NBT_Type::xxx &v6Val, size_t) -> bool {};
void TryTransferList(NBT_Type::List &listSource, NBT_Type::List &listTarget, F &&funcTransfer, DV &&defaultVal = DV{})//列表转换后插版本
{
	for (size_t i = (size_t)-1; auto &itSource : listSource)//unsigned类型环绕良定义。
	{
		++i;//计数

		TagToTypeSafe_T<tagOutType> tmpTarget{};//根据要求准备类型
		if constexpr (tagType == NBT_TAG::ENUM_END)//不解包
		{
			if (!std::invoke(std::forward<F>(funcTransfer), itSource, tmpTarget, i))
			{
				continue;//函数失败总是硬错误，跳过值
			}
		}
		else//constexpr
		{
			//必不可能为NBT_TAG::ENUM_END
			if (auto *pGet = itSource.GetIf<NBT_Type::TagToType_T<tagType>>(); pGet != NULL)
			{
				if (!std::invoke(std::forward<F>(funcTransfer), *pGet, tmpTarget, i))
				{
					continue;//函数失败总是硬错误，跳过值
				}
			}
			else
			{
				//类型失败，软回退
				if constexpr (!IsNoneValue<DV>)
				{
					if constexpr (std::same_as<Bare_T<DV>, KeepElement>)
					{
						listTarget.AddBack(std::move(itSource));
					}
					else
					{
						listTarget.AddBack(defaultVal);//no cast
					}
				}

				continue;
			}
		}

		//成功插入
		listTarget.AddBack(std::move(tmpTarget));
	}
}

[[nodiscard]]
std::optional<NBT_Type::Int> String2Int(const NBT_Type::String &strNumber)
{
	if (strNumber.empty())
	{
		return std::nullopt;
	}

	auto sv = strNumber.GetCharTypeView();
	NBT_Type::Int iRet{};
	auto [ptr, ec] = std::from_chars(sv.data(), sv.data() + sv.size(), iRet);

	if (ec != std::errc{} || ptr != (sv.data() + sv.size()))
	{
		return std::nullopt;
	}

	return iRet;
}

template <typename T>
concept HasConstValue = requires(const T &t)
{
	{
		t.Value()
	};
	requires
	(
		std::is_lvalue_reference_v<decltype(t.Value())> &&
		std::is_const_v<std::remove_reference_t<decltype(t.Value())>>
	);
};

template <typename T>
concept HasMutableValue =
requires(T &t)
{
	{
		t.Value()
	};
	requires
	(
		std::is_lvalue_reference_v<decltype(t.Value())> &&
		!std::is_const_v<std::remove_reference_t<decltype(t.Value())>>
	);
};

template<typename T>
concept IsStorageSlotType = HasConstValue<T> || HasMutableValue<T>;

template<IsMU8StringArray auto Key>
void NoEmptyCompoundCommit(NBT_Type::Compound &data, NBT_Type::Compound &value)
{
	constexpr static auto strKey = RAWARR2STR(Key);
	if (!value.Empty())
	{
		data.Put(strKey, std::move(value));
	}
}

template<IsMU8StringArray auto Key>
void NoZeroIntCommit(NBT_Type::Compound &data, NBT_Type::Int &value)
{
	constexpr static auto strKey = RAWARR2STR(Key);
	if (value != 0)
	{
		data.Put(strKey, value);
	}
}

void NoEmptyCompoundMergeCommit(NBT_Type::Compound &data, NBT_Type::Compound &value)
{
	if (!value.Empty())
	{
		data.Merge(std::move(value));
	}
}

template<typename T, auto Func = NoneValue{}>
struct ContextSlot//用于context的槽位
{
public:
	using Storage = T;
	static constexpr bool IsConst = std::is_const_v<std::remove_reference_t<T>>;

public:
	Storage value;

public://accessor
	auto &Value(void)//r/w
	requires(!IsConst)
	{
		return value;
	}

	const auto &Value(void) const//r
	{
		return value;
	}

public:
	template<typename D>
	requires(!IsNoneValue<decltype(Func)>)
	void Commit(D &data)
	{
		static_assert(std::is_invocable_v<FuncType_T<Func>, D &, decltype((value))>);//取value值类型而非声明类型
		std::invoke(Func, data, value);
	}
};

static_assert(HasConstValue<ContextSlot<const NBT_Type::Compound, NoEmptyCompoundCommit<MU8RAW("test")>>>);
static_assert(HasConstValue<ContextSlot<NBT_Type::Compound, NoEmptyCompoundCommit<MU8RAW("test")>>>);

static_assert(!HasMutableValue<ContextSlot<const NBT_Type::Compound, NoEmptyCompoundCommit<MU8RAW("test")>>>);
static_assert(HasMutableValue<ContextSlot<NBT_Type::Compound, NoEmptyCompoundCommit<MU8RAW("test")>>>);


template<IsStorageSlotType... Types>
requires(TL::IsUniqueTypes<TypeList<Types...>> && (IsBare<Types> && ...))
class MappingContext
{
public:
	using StorageType = std::tuple<Types...>;
	using StoragedTypeList = TypeList<Types...>;

protected:
	StorageType storage;

	template<typename T, typename D>
	static auto TryCommit(T &val, D &data)
	{
		if constexpr (requires{ val.Commit(data); })//has commit
		{
			return val.Commit(data);
		}
		else
		{
			//ignore
			return;
		}
	}

public:
	// 禁止拷贝与移动（构造、赋值）
	MappingContext(const MappingContext &) = delete;
	MappingContext(MappingContext &&) = delete;
	MappingContext &operator=(const MappingContext &) = delete;
	MappingContext &operator=(MappingContext &&) = delete;

	template<typename... Args>
	requires
	(
		sizeof...(Args) > 0 &&
		std::is_constructible_v<StorageType, Args&&...> &&
		(std::same_as<Bare_T<Args>, Types> && ...)
	)
	explicit MappingContext(Args&&... args)//万能无损转发构造
		: storage(std::forward<Args>(args)...)
	{}

	explicit MappingContext(typename Types::Storage... args)//从包装器原始值直接构造，引用无损转发，裸值转为右值
		: storage(Types{ std::forward<typename Types::Storage>(args) }...)
	{}

	template<typename T>
	requires(TL::Contains<T, StoragedTypeList>)
	auto &Value(void)
	{
		return std::get<T>(storage).Value();
	}

	template<typename T>
	requires(TL::Contains<T, StoragedTypeList>)
	const auto &Value(void) const
	{
		return std::as_const(std::get<T>(storage)).Value();
	}

	StorageType &Storage(void)
	{
		return storage;
	}

	template<typename T>
	void Commit(T &data)
	{
		std::apply(
			[&](auto&... vals) -> void
			{
				(TryCommit(vals, data), ...);
			},
			storage
		);
	}
};

namespace Impl
{
template <typename T>
struct ValidMappingContextImpl : public std::false_type
{};

template <IsStorageSlotType... Ts>
requires(TL::IsUniqueTypes<TypeList<Ts...>>)
struct ValidMappingContextImpl<MappingContext<Ts...>> : public std::true_type
{};
};

template <typename T>
concept ValidMappingContext = Impl::ValidMappingContextImpl<T>::value;

enum class [[nodiscard]] ProcessResult : uint8_t
{
	Fail,//失败：回退（根据 Fallback 策略）
	Done,//成功：插入结果
	Drop,//成功但丢弃：忽略结果
};

template<typename T>
class AccessTag
{
	template<ValidMappingContext Context>
	friend class Rules;
	friend class Invoker;

public:
	using AccessType = T;

private:
	//私有构造，仅允许友元

	//平凡构造，配合平凡析构，不影响尾递归
	AccessTag(void) = default;
	AccessTag(const AccessTag &) = default;
	AccessTag(AccessTag &&) = default;

	AccessTag &operator=(const AccessTag &)//非平凡拷贝赋值，防止std::bit_cast，不影响尾递归
	{
		return *this;
	}
	AccessTag &operator=(AccessTag &&) = default;//有非平凡拷贝赋值，移动赋值默认即可

public:
	~AccessTag(void) = default;//平凡析构，公开允许外部析构
};

namespace Impl
{
struct ProcessAccess//弱约束权限
{};

struct ProcessWithOutAccess//带输出强约束权限
{};

using AccessList = TypeList<ProcessAccess, ProcessWithOutAccess>;//权限列表
}

template<typename T>
concept IsAccessTag =
IsSpecializationOf<T, AccessTag> &&
TL::Contains<typename T::AccessType, Impl::AccessList>;//必须在权限列表中，禁止自定义权限

using ProcessTag = AccessTag<Impl::ProcessAccess>;//更弱约束
static_assert(IsAccessTag<ProcessTag>);

using ProcessWithOutTag = AccessTag<Impl::ProcessWithOutAccess>;//更强约束
static_assert(IsAccessTag<ProcessWithOutTag>);

namespace Impl
{
template<typename S, typename T>
concept BitCastable = requires(S t)
{
	std::bit_cast<T>(t);
};

static_assert(!BitCastable<char, AccessTag<NoneValue>> && !std::is_trivially_copyable_v<AccessTag<NoneValue>>);
}

namespace Impl
{
template<typename F>
struct ProcessTraits;

template<typename F>
requires(requires{ &F::operator(); })
struct ProcessTraits<F>
	: public ProcessTraits<decltype(&F::operator())>//非泛型lambda转类成员
{
	static constexpr bool IsLambda = true;
};

template<typename C, typename R, typename... Args>
struct ProcessTraits<R(C:: *)(Args...) const>//类成员函数const
	: public ProcessTraits<R(*)(Args...)>//类成员转函数指针
{
	static constexpr bool IsMemberFunc = true;
	static constexpr bool IsConstMember = true;
};

template<typename C, typename R, typename... Args>
struct ProcessTraits<R(C:: *)(Args...) const noexcept>//类成员函数const noexcept
	: public ProcessTraits<R(*)(Args...)>//类成员转函数指针
{
	static constexpr bool IsNoexcept = true;
	static constexpr bool IsMemberFunc = true;
	static constexpr bool IsConstMember = true;
};

template<typename C, typename R, typename... Args>
struct ProcessTraits<R(C:: *)(Args...)>//类成员函数noconst
	: public ProcessTraits<R(*)(Args...)>//类成员转函数指针
{
	static constexpr bool IsMemberFunc = true;
};

template<typename C, typename R, typename... Args>
struct ProcessTraits<R(C:: *)(Args...) noexcept>//类成员函数noconst noexcept
	: public ProcessTraits<R(*)(Args...)>//类成员转函数指针
{
	static constexpr bool IsNoexcept = true;
	static constexpr bool IsMemberFunc = true;
};

template<typename R, typename... Args>
struct ProcessTraits<R(*)(Args...) noexcept> : public ProcessTraits<R(*)(Args...)>//普通函数指针noexcept
{
	static constexpr bool IsNoexcept = true;
};

template<typename R, typename In, typename... Args>
requires
(
	(std::is_void_v<R> || std::same_as<R, bool> || std::same_as<R, ProcessResult>) &&
	(std::same_as<In, NBT_Node> || NBT_Type::IsValidType_V<In>) &&
	(
		sizeof...(Args) >= 2 &&
		IsAccessTag<TL::Back<TypeList<Args...>>> &&//最后必须是AccessTag<T>，不可引用，通配所有约束，最弱
		std::same_as<std::remove_const_t<TL::Back<TL::PopBack<TypeList<Args...>>>>, NBT_Type::Int>//前一个是Int，不可引用
	)//至少有2个，末尾必须是NBT_Type::Int, AccessTag
)
struct ProcessTraits<R(*)(In &tagIn, Args...)>//普通函数指针
{
	using InType = In;//Always Bare Type
	using RetType = R;
	using ArgList = TL::PopBack<TL::PopBack<TypeList<Args...>>>;//去除末尾Int与AccessTag
	using AccessType = TL::Back<TypeList<Args...>>;//拿出最后一个类型
	static constexpr NBT_TAG tagIn = TypeToTagSafe_V<In>;
	static constexpr bool IsSuccessOnly = std::is_void_v<R>;

	static constexpr bool IsNoexcept = false;
	static constexpr bool IsLambda = false;
	static constexpr bool IsMemberFunc = false;
	static constexpr bool IsConstMember = false;

};

}//---------------- Impl ----------------//

template <typename T>
using ProcessTraits = Impl::ProcessTraits<T>;

template<typename F>
concept ProcessFunc = requires { typename ProcessTraits<F>::InType; };

template<typename T>
concept IsConstRef = std::is_const_v<std::remove_reference_t<T>>;

namespace Impl
{
template<ProcessFunc F>
requires
(
	ProcessTraits<F>::ArgList::TypeSize >= 1 &&//至少要有一个
	std::is_lvalue_reference_v<TL::Front<typename ProcessTraits<F>::ArgList>> &&//这里没有ProcessTraits的模板约束必须直接写ref判断
	!IsConstRef<TL::Front<typename ProcessTraits<F>::ArgList>> &&
	(
		std::same_as<Bare_T<TL::Front<typename ProcessTraits<F>::ArgList>>, NBT_Node> ||
		NBT_Type::IsValidType_V<Bare_T<TL::Front<typename ProcessTraits<F>::ArgList>>>
	) &&
	std::same_as<typename ProcessTraits<F>::AccessType, ProcessWithOutTag>//加强约束AccessType只能是ProcessWithOutTag
)
struct ProcessTraitsWithOut : public ProcessTraits<F>
{
protected:
	using Base = ProcessTraits<F>;

public:
	using OutType = Bare_T<TL::Front<typename ProcessTraits<F>::ArgList>>;
	using ArgList = TL::PopFront<typename Base::ArgList>;
	static constexpr NBT_TAG tagOut = TypeToTagSafe_V<OutType>;

};
}

template <typename T>
using ProcessTraitsWithOut = Impl::ProcessTraitsWithOut<T>;

template<typename F>
concept ProcessFuncWithOut = requires { typename ProcessTraitsWithOut<F>::OutType; };

namespace TestImpl
{
void TestFuncFail0(NBT_Node &, NBT_Type::Int)
{}

void TestFuncFail1(NBT_Node &, NBT_Type::Int, ProcessTag &)
{}

void TestFuncFail2(NBT_Node &, NBT_Type::Int, ProcessWithOutTag &&)
{}

void TestFuncFail3(NBT_Node &, NBT_Type::Int, const ProcessTag &)
{}

int TestFuncFail4(NBT_Node &, NBT_Type::Int, ProcessWithOutTag)
{
	return {};
}

void TestFuncFail5(NBT_Node, NBT_Type::Int, ProcessTag)
{}

void TestFuncFail6(NBT_Node &, ProcessWithOutTag)
{}

void TestFuncFail7(const NBT_Node &, ProcessTag)
{}

void TestFuncFail8(const NBT_Node &, NBT_Type::Int &, ProcessWithOutTag)
{}

void TestFuncFail9(NBT_Node &, NBT_Type::Int, AccessTag<NoneValue>)//自定义权限测试
{}

static_assert(!ProcessFunc<FuncType_T<TestFuncFail0>>);
static_assert(!ProcessFunc<FuncType_T<TestFuncFail1>>);
static_assert(!ProcessFunc<FuncType_T<TestFuncFail2>>);
static_assert(!ProcessFunc<FuncType_T<TestFuncFail3>>);
static_assert(!ProcessFunc<FuncType_T<TestFuncFail4>>);
static_assert(!ProcessFunc<FuncType_T<TestFuncFail5>>);
static_assert(!ProcessFunc<FuncType_T<TestFuncFail6>>);
static_assert(!ProcessFunc<FuncType_T<TestFuncFail7>>);
static_assert(!ProcessFunc<FuncType_T<TestFuncFail8>>);
static_assert(!ProcessFunc<FuncType_T<TestFuncFail9>>);

void TestFuncSucc0(NBT_Node &, NBT_Type::Int, ProcessWithOutTag)
{}

void TestFuncSucc1(NBT_Node &, NBT_Type::Int, const ProcessTag)
{}

bool TestFuncSucc2(NBT_Type::Compound &, const NBT_Type::Int, ProcessWithOutTag)
{
	return true;
}

ProcessResult TestFuncSucc3(NBT_Type::Compound &, NBT_Type::Int, ProcessTag)
{
	return ProcessResult::Done;
}

static_assert(ProcessFunc<FuncType_T<TestFuncSucc0>>);
static_assert(ProcessFunc<FuncType_T<TestFuncSucc1>>);
static_assert(ProcessFunc<FuncType_T<TestFuncSucc2>>);
static_assert(ProcessFunc<FuncType_T<TestFuncSucc3>>);
}


template<typename T>
concept IsLvalueRef = std::is_lvalue_reference_v<T>;

template<HasConstValue T>
requires(IsBare<T>)
struct Read
{
public:
	using Type = T;

	template<typename S>
	requires(IsLvalueRef<decltype(std::as_const(std::declval<S &>().GetContext()).template Value<T>())>)
	static auto Value(S &site) -> decltype(std::as_const(site.GetContext()).template Value<T>())
	{
		return std::as_const(site.GetContext()).template Value<T>();
	}
};

template<HasMutableValue T>
requires(IsBare<T>)
struct Write
{
public:
	using Type = T;

	template<typename S>
	requires(IsLvalueRef<decltype(std::declval<S &>().GetContext().template Value<T>())>)
	static auto Value(S &site) -> decltype(site.GetContext().template Value<T>())
	{
		return site.GetContext().template Value<T>();
	}
};

template<typename T, typename S>
concept IsRW =
requires(S &site)
{
	{ T::Value(site) } -> IsLvalueRef;
};

template<typename T, typename S>
using RWRetType = decltype(T::Value(std::declval<S &>()));

template<typename T, typename S>
concept IsConstRet = std::is_const_v<std::remove_reference_t<RWRetType<T, S>>>;



namespace Impl
{
template<typename T>
struct RWType
{
	using Type = T;
};

template<typename T>
requires(requires { typename T::Type; })
struct RWType<T>
{
	using Type = Bare_T<typename T::Type>;
};
}

template<typename T>
using RWType = typename Impl::RWType<T>::Type;

namespace Impl
{
template<typename Arg, typename Cap, typename Site>
concept CapArgMatch =
IsRW<Cap, Site> &&//首先约束RW访问包装器
IsLvalueRef<Arg> &&//必须是引用（防止写入失败和意外的拷贝）
std::same_as<Bare_T<Arg>, Bare_T<RWRetType<Cap, Site>>> &&//基础类型相同
std::is_convertible_v<RWRetType<Cap, Site>, Arg>;//必须要能转换

template<typename ArgsList, typename CapsList, typename Site>
struct CapsArgListMatch : public std::false_type
{};

template<typename... Args, typename... Caps, typename Site>
requires(sizeof...(Args) == sizeof...(Caps))
struct CapsArgListMatch<TypeList<Args...>, TypeList<Caps...>, Site>
	: public std::bool_constant<(CapArgMatch<Args, Caps, Site> && ...)>
{};

template<typename T>
concept IsUniqueCaps = TL::IsTypeList<T> && TL::IsUniqueTypes<TL::Transform<RWType, T>>;
}//---------------- Impl ----------------//

template<typename ArgList, typename CapList, typename Site>
concept ArgsCapsMatch =
TL::IsTypeList<ArgList> && TL::IsTypeList<CapList> &&
ArgList::TypeSize == CapList::TypeSize &&
Impl::CapsArgListMatch<ArgList, CapList, Site>::value &&
Impl::IsUniqueCaps<CapList>;

//Inject默认无特殊参数
template<ProcessFunc F>
using InjectCaps = typename ProcessTraits<F>::ArgList;

struct KeepRenamed//原值放到新key下
{
	static void Apply(const NBT_Type::String &strOld, NBT_Type::String::View strNew, NBT_Node &nodeMove, NBT_Type::Compound &cpdTarget)
	{
		cpdTarget.Put(strNew, std::move(nodeMove));
	}
};

struct KeepOriginal//原值保留在原key下
{
	static void Apply(const NBT_Type::String &strOld, NBT_Type::String::View strNew, NBT_Node &nodeMove, NBT_Type::Compound &cpdTarget)
	{
		cpdTarget.Put(strOld, std::move(nodeMove));
	}
};

struct Drop//丢弃
{
	static void Apply(const NBT_Type::String &strOld, NBT_Type::String::View strNew, NBT_Node &nodeMove, NBT_Type::Compound &cpdTarget)
	{
		return;
	}
};

template<typename T>
concept FallbackPolicy =
requires(const NBT_Type::String &strOld, NBT_Type::String::View strNew, NBT_Node &nodeMove, NBT_Type::Compound &cpdTarget)
{
	{
		T::Apply(strOld, strNew, nodeMove, cpdTarget)
	} -> std::same_as<void>;
};

static_assert(FallbackPolicy<KeepRenamed>);
static_assert(FallbackPolicy<KeepOriginal>);
static_assert(FallbackPolicy<Drop>);

template<typename T, typename S>
concept IsDest = IsRW<T, S> && std::same_as<RWRetType<T, S>, NBT_Type::Compound &>;//noconst

struct V6ParentTag
{};

struct WV6Parent
{
	using Type = V6ParentTag;//去重
	template<typename S>
	static NBT_Type::Compound &Value(S &site)
	{
		return site.cpdV6Val;
	}
};

struct RV6Parent
{
	using Type = V6ParentTag;//去重
	template<typename S>
	static const NBT_Type::Compound &Value(S &site)
	{
		return site.cpdV6Val;
	}
};

struct RV7Key//默认使用自身去重
{
	template<typename S>
	static const NBT_Type::String &Value(S &site)
	{
		return site.strV7Key;
	}
};

struct RRunner//继承当前执行环境
{
	template<typename S>
	static const auto &Value(S &site)
	{
		return std::as_const(site.GetRunner());
	}
};

static_assert(!FallbackPolicy<WV6Parent> && !FallbackPolicy<RV6Parent> && !FallbackPolicy<RV7Key> && !FallbackPolicy<RRunner>);

template<typename Cap, typename Dest>
using ResolveId = std::conditional_t<std::same_as<RWType<Cap>, V6ParentTag>, RWType<Dest>, RWType<Cap>>;//把Cap中是V6ParentTag的映射为Dest

//重定向Dest后去重Caps
template<typename Dest, typename... Caps>
concept NoParentAlias = TL::IsUniqueTypes<TypeList<ResolveId<Caps, Dest>...>>;//映射V6p为W后去重：Into<W>下，V6p和W同时出现在Caps里时拦截，因为语义等效。

template<typename Cap, typename S>
concept IsWriteCap = !std::is_const_v<std::remove_reference_t<RWRetType<Cap, S>>>;

template<typename Cap, typename Dest, typename S>
concept WritesDest = IsWriteCap<Cap, S> && std::same_as<ResolveId<Cap, Dest>, RWType<Dest>>;//检测是否申请写入（可能被）重定向的目标Cap

template<typename Dest>
requires(IsBare<Dest>)
struct Into//重定向写入环境，重定向后WV6Parent语义与Dest等同，环境全部继承Dest，类型去重替换为Dest，如果重定向为原始WV6Parent则效果不变
{
	using DestType = Dest;
};

template<typename T>
concept IsInto = IsSpecializationOf<T, Into>;


constexpr ProcessResult ToResult(bool bRet) noexcept
{
	return bRet ? ProcessResult::Done : ProcessResult::Fail;
}

constexpr ProcessResult ToResult(ProcessResult eRet) noexcept
{
	return eRet;
}

template<ValidMappingContext Context>
class Rules
{
	Rules(void) = delete;
	~Rules(void) = delete;

public:
	using FuncType = void(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer);
	using FuncPointer = FuncType *;
	using ContextType = Context;

	struct Runner
	{
	public:
		const NBT_Type::String &strV7Key;
		NBT_Node &nodeV7Val;
		NBT_Type::Compound &cpdV6Val;
		Context &ctx;
		const NBT_Type::Int iMcVer;

	public:
		Runner(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
			: strV7Key(strV7Key), nodeV7Val(nodeV7Val), cpdV6Val(cpdV6Val), ctx(ctx), iMcVer(iMcVer)
		{}
		Runner(const Runner &) = delete;
		Runner(Runner &&) = delete;
		Runner &operator=(const Runner &) = delete;
		Runner &operator=(Runner &&) = delete;

		template<FuncPointer Func>
		void Call(void) const
		{
			Func(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
		}
	};

protected:
	struct Site : public Runner
	{
		using Runner::Runner;//代理构造

		const Runner &GetRunner(void) const
		{
			return *this;
		}

		Context &GetContext(void)
		{
			return Runner::ctx;
		}
	};

	template<auto Func, IsRW<Site>... Capacity, typename... Front>
	static ProcessResult InvokeProcessFunc(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer, Front&&... front)
	{
		using PT = ProcessTraits<FuncType_T<Func>>;

		Site site{ strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer };

		auto CallFunc = [&](auto &in) -> ProcessResult
		{
			if constexpr (PT::IsSuccessOnly)
			{
				(void)Func(in, std::forward<Front>(front)..., Capacity::Value(site)..., iMcVer, typename PT::AccessType{});
				return ToResult(true);
			}
			else
			{
				return ToResult(Func(in, std::forward<Front>(front)..., Capacity::Value(site)..., iMcVer, typename PT::AccessType{}));
			}
		};

		if constexpr (PT::tagIn == NBT_TAG::ENUM_END)
		{
			return CallFunc(nodeV7Val);
		}
		else
		{
			if (nodeV7Val.GetTag() != PT::tagIn)//失败直接返回
			{
				return ToResult(false);
			}

			return CallFunc(nodeV7Val.Get<typename PT::InType>());
		}
	}

	template<NBT_TAG tagFrom, NBT_TAG tagTo>
	static bool CastFunc(NBT_Type::TagToType_T<tagFrom> &in, NBT_Node &out, const NBT_Type::Int iMcVer, ProcessWithOutTag)
	{
		out.Set<NBT_Type::TagToType_T<tagTo>>((NBT_Type::TagToType_T<tagTo>)std::move(in));
		return true;
	}

public:
	template<IsInto At, IsMU8StringArray auto NewKey>
	requires(IsDest<typename At::DestType, Site>)
	static void RenameMove(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		static constexpr auto strNewKey = RAWARR2STR(NewKey);
		Site site{ strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer };
		At::DestType::Value(site).Put(strNewKey, std::move(nodeV7Val));
	}

	template<IsMU8StringArray auto NewKey>
	requires
	(
		requires
		{
			RenameMove<Into<WV6Parent>, NewKey>(std::declval<const NBT_Type::String &>(), std::declval<NBT_Node &>(), std::declval<NBT_Type::Compound &>(), std::declval<Context &>(), std::declval<const NBT_Type::Int>());
		}
	)
	static void RenameMove(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		return RenameMove<Into<WV6Parent>, NewKey>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
	}

	template<IsInto At, IsMU8StringArray auto NewKey, NBT_TAG tagFrom, NBT_TAG tagTo, FallbackPolicy OnFail = KeepRenamed>
	requires
	(
		IsDest<typename At::DestType, Site> &&
		tagFrom != tagTo && tagFrom < NBT_TAG::ENUM_END && tagTo < NBT_TAG::ENUM_END &&
		std::is_constructible_v<NBT_Type::TagToType_T<tagTo>, NBT_Type::TagToType_T<tagFrom> &&>
	)
	static void RenameCast(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		return RenameTransferImpl<At, NewKey, &CastFunc<tagFrom, tagTo>, OnFail>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
	}

	template<IsMU8StringArray auto NewKey, NBT_TAG tagFrom, NBT_TAG tagTo, FallbackPolicy OnFail = KeepRenamed>
	requires
	(
		requires
		{
			RenameCast<Into<WV6Parent>, NewKey, tagFrom, tagTo, OnFail>(std::declval<const NBT_Type::String &>(), std::declval<NBT_Node &>(), std::declval<NBT_Type::Compound &>(), std::declval<Context &>(), std::declval<const NBT_Type::Int>());
		}
	)
	static void RenameCast(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		return RenameCast<Into<WV6Parent>, NewKey, tagFrom, tagTo, OnFail>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
	}

protected:
	template<IsInto At, IsMU8StringArray auto NewKey, ProcessFuncWithOut auto Func, FallbackPolicy OnFail, IsRW<Site>... Capacity>
	requires
	(
		IsDest<typename At::DestType, Site> &&
		(!WritesDest<Capacity, typename At::DestType, Site> && ...) &&
		NoParentAlias<typename At::DestType, Capacity...> &&
		ArgsCapsMatch<typename ProcessTraitsWithOut<FuncType_T<Func>>::ArgList, TypeList<Capacity...>, Site>
	)
	static void RenameTransferImpl(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)//void/bool Func(NBT_Type_Any V7Val, NBT_Node V6Out, CapStorage..., NBT_Int McVer)
	{
		using PTO = ProcessTraitsWithOut<FuncType_T<Func>>;
		static constexpr auto strNewKey = RAWARR2STR(NewKey);
		
		Site site{ strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer };
		auto &cpdDest = At::DestType::Value(site);

		typename PTO::OutType tV6Out{};
		switch (InvokeProcessFunc<Func, Capacity...>(strV7Key, nodeV7Val, cpdDest, ctx, iMcVer, tV6Out))
		{
		case ProcessResult::Fail:
			OnFail::Apply(strV7Key, strNewKey, nodeV7Val, cpdDest);
			break;
		case ProcessResult::Done:
			cpdDest.Put(strNewKey, std::move(tV6Out));
			break;
		case ProcessResult::Drop:
			//ignore
			break;
		}
	}

public:
	template<IsInto At, IsMU8StringArray auto NewKey, ProcessFuncWithOut auto Func, FallbackPolicy OnFail, IsRW<Site>... Capacity>
	static void RenameTransfer(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		RenameTransferImpl<At, NewKey, Func, OnFail, Capacity...>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
	}

	template<IsInto At, IsMU8StringArray auto NewKey, ProcessFuncWithOut auto Func, IsRW<Site>... Capacity>
	static void RenameTransfer(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		RenameTransferImpl<At, NewKey, Func, KeepRenamed, Capacity...>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
	}

	template<IsMU8StringArray auto NewKey, ProcessFuncWithOut auto Func, FallbackPolicy OnFail, IsRW<Site>... Capacity>
	static void RenameTransfer(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		RenameTransferImpl<Into<WV6Parent>, NewKey, Func, OnFail, Capacity...>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
	}

	template<IsMU8StringArray auto NewKey, ProcessFuncWithOut auto Func, IsRW<Site>... Capacity>
	static void RenameTransfer(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		RenameTransferImpl<Into<WV6Parent>, NewKey, Func, KeepRenamed, Capacity...>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
	}

	template<IsInto At, ProcessFunc auto Func, IsRW<Site>... Capacity>
	requires
	(
		IsDest<typename At::DestType, Site> &&
		NoParentAlias<typename At::DestType, Capacity...> &&
		ArgsCapsMatch<InjectCaps<FuncType_T<Func>>, TypeList<Capacity...>, Site> &&
		!std::same_as<typename ProcessTraits<FuncType_T<Func>>::RetType, ProcessResult>
	)
	static void Inject(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)//void/bool Func(NBT_Type_Any V7Val, CapStorage..., NBT_Int McVer)
	{
		Site site{ strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer };
		auto &cpdDest = At::DestType::Value(site);
		if (InvokeProcessFunc<Func, Capacity...>(strV7Key, nodeV7Val, cpdDest, ctx, iMcVer) == ProcessResult::Fail)//Only Fail or Done, not Drop
		{
			cpdDest.Put(strV7Key, std::move(nodeV7Val));
		}
	}

	template<ProcessFunc auto Func, IsRW<Site>... Capacity>
	requires
	(
		requires
		{
			Inject<Into<WV6Parent>, Func, Capacity...>(std::declval<const NBT_Type::String &>(), std::declval<NBT_Node &>(), std::declval<NBT_Type::Compound &>(), std::declval<Context &>(), std::declval<const NBT_Type::Int>());
		}
	)
	static void Inject(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		return Inject<Into<WV6Parent>, Func, Capacity...>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
	}

	template<IsInto At, void(*Func)(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagRoot, const NBT_Type::Int iV7McDataVersion)>
	requires(IsDest<typename At::DestType, Site>)
	[[deprecated("Use Inject instead")]]
	static void Legacy(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)//void Func(NBT_Str V7Key, NBT_Node V7Val, NBT_Cpd V6Val, NBT_Int McVer)
	{
		Site site{ strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer };
		(void)Func(strV7Key, nodeV7Val, At::DestType::Value(site), iMcVer);
	}

	template<void(*Func)(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagRoot, const NBT_Type::Int iV7McDataVersion)>
	requires
	(
		requires
		{
			Legacy<Into<WV6Parent>, Func>(std::declval<const NBT_Type::String &>(), std::declval<NBT_Node &>(), std::declval<NBT_Type::Compound &>(), std::declval<Context &>(), std::declval<const NBT_Type::Int>());
		}
	)
	[[deprecated("Use Inject instead")]]
	static void Legacy(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)//void Func(NBT_Str V7Key, NBT_Node V7Val, NBT_Cpd V6Val, NBT_Int McVer)
	{
		return Legacy<Into<WV6Parent>, Func>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
	}

	template<FuncPointer... FuncList>
	requires(sizeof...(FuncList) > 0)
	static void Sequence(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)//void Func(NBT_Str V7Key, NBT_Node V7Val, NBT_Cpd V6Val, Context ctx, NBT_Int McVer)...
	{
		((void)FuncList(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer), ...);//顺序执行
	}
};


namespace Impl
{
template<typename Map, typename Context, typename In = NBT_Type::Compound, typename Out = NBT_Type::Compound>
class TagMappingImpl
{
public:
	using ContextType = Context;
	using MapType = Map;
	using InType = In;
	using OutType = Out;

	using MapEntryType = MapType::value_type;
	using MapKeyType = MapType::key_type;
	using MapValType = MapType::mapped_type;

protected:
	const Map mapTagProcessing;

public:
	TagMappingImpl(std::initializer_list<MapEntryType> initlist)
		: mapTagProcessing(initlist)
	{}

	template<typename... Args>
	requires(std::is_constructible_v<MapType, Args&&...>)
		TagMappingImpl(Args&&... args)
		: mapTagProcessing(std::forward<Args>(args)...)
	{}

	template<typename F = NoneValue>//f: 提交前执行
	void DoMapping(InType &in, OutType &out, ContextType &ctx, const NBT_Type::Int iMcVer, F &&f = F{}) const
	{
		MyAssert(std::addressof(in) != std::addressof(out), "in same as out");

		for (auto &[strV7Key, nodeV7Val] : in)
		{
			auto itFind = mapTagProcessing.find(strV7Key);
			if (itFind == mapTagProcessing.end())
			{
				out.Put(strV7Key, std::move(nodeV7Val));//未注册：原样移动
				continue;
			}
			std::invoke(itFind->second, strV7Key, nodeV7Val, out, ctx, iMcVer);//注册，处理
		}

		if constexpr (!IsNoneValue<F>)
		{
			std::invoke(std::forward<F>(f), mapTagProcessing, in, out, ctx, iMcVer);//在提交之前执行
		}

		ctx.Commit(out);//槽位的产物提交
	}
};

template<typename T>
struct IsRules : public std::false_type
{};

template<ValidMappingContext Context>
struct IsRules<Rules<Context>> : public std::true_type
{};
}//---------------- Impl ----------------//

template<typename T>
concept IsRules = Impl::IsRules<T>::value;

template<IsRules RulesType>
class TagMapping : public Impl::TagMappingImpl<std::unordered_map<NBT_Type::String, typename RulesType::FuncPointer>, typename RulesType::ContextType, NBT_Type::Compound, NBT_Type::Compound>
{
	using Base = Impl::TagMappingImpl<std::unordered_map<NBT_Type::String, typename RulesType::FuncPointer>, typename RulesType::ContextType, NBT_Type::Compound, NBT_Type::Compound>;
	using Base::Base;//继承基类构造
};

class Invoker
{
	Invoker(void) = delete;
	~Invoker(void) = delete;

public:
	template<ProcessFunc auto Func, IsBare InType, typename... Args>
	requires
	(
		(std::same_as<InType, NBT_Node> || NBT_Type::IsValidType_V<InType>) &&
		requires(typename ProcessTraits<FuncType_T<Func>>::InType &funcIn, Args &&...args)//检测Args是否能调用，In使用原始类型跳过，内部分流
		{
			Func(funcIn, std::forward<Args>(args)..., typename ProcessTraits<FuncType_T<Func>>::AccessType{});
		}
	)
	static ProcessResult Process(InType &tIn, Args &&...args)
	{
		using PT = ProcessTraits<FuncType_T<Func>>;
		using FuncIn = typename PT::InType;
	
		auto CallFunc =//辅助调用，处理void情况为true
		[&](auto &in) -> ProcessResult
		{
			if constexpr (PT::IsSuccessOnly)
			{
				(void)Func(in, std::forward<Args>(args)..., typename PT::AccessType{});
				return ToResult(true);
			}
			else
			{
				return ToResult(Func(in, std::forward<Args>(args)..., typename PT::AccessType{}));
			}
		};
	
		if constexpr (std::same_as<InType, FuncIn>)//类型等同，透传
		{
			return CallFunc(tIn);
		}
		else if constexpr (std::same_as<InType, NBT_Node>)//类型不同但是是节点，尝试转换
		{
			auto *pIn = tIn.template GetIf<FuncIn>();
			if (pIn == NULL)
			{
				return ToResult(false);
			}
	
			return CallFunc(*pIn);
		}
		else//什么鬼
		{
			static_assert(false, "Invoker::Process InType requires same as Func InType or NBT_Node");
		}
	}
	
	template<ProcessFuncWithOut auto Func, IsBare InType, IsBare OutType, typename... Args>
	requires
	(
		(std::same_as<NBT_Node, OutType> || NBT_Type::IsValidType_V<OutType>) &&//在内部走static assert而非模板约束
		requires(InType &tIn, OutType &tOut, typename ProcessTraitsWithOut<FuncType_T<Func>>::OutType &tFuncOut, Args &&...args)
		{
			{
				Process<Func>(tIn, tFuncOut, std::forward<Args>(args)...)//包含InType验证
			} -> std::same_as<ProcessResult>;
		}
	)
	static ProcessResult ProcessWithOut(InType &tIn, OutType &tOut, Args &&...args)
	{
		using PTO = ProcessTraitsWithOut<FuncType_T<Func>>;

		if constexpr (std::same_as<OutType, typename PTO::OutType>)//类型一致透传
		{
			return Process<Func>(tIn, tOut, std::forward<Args>(args)...);
		}
		else
		{
			if constexpr (std::same_as<OutType, NBT_Node>)//装箱
			{
				return Process<Func>(tIn, tOut.template Set<typename PTO::OutType>(), std::forward<Args>(args)...);
			}
			else
			{
				static_assert(false, "Invoker::ProcessOrMove OutType requires same as Func OutType or NBT_Node");
			}
		}
	}

	template<ProcessFuncWithOut auto Func, IsBare InType, IsBare OutType, typename... Args>
	requires
	(
		!std::same_as<typename ProcessTraitsWithOut<FuncType_T<Func>>::RetType, ProcessResult> &&//限制不能是ProcessResult，原始函数只能是bool，ProcessResult只有Done和Fail二值
		(std::same_as<NBT_Node, OutType> || NBT_Type::IsValidType_V<OutType>) &&
		requires(InType &tIn, OutType &tOut, Args &&...args)
		{
			{
				ProcessWithOut<Func>(tIn, tOut, std::forward<Args>(args)...)//包含InType验证
			} -> std::same_as<ProcessResult>;
			{
				tOut = std::move(tIn)//校验IO类型是否能赋值（覆盖装箱）
			};
		} &&
		(//要么目标可以装箱，要么目标不可装箱但是类型必须等同，不允许隐式Cast
			(std::same_as<NBT_Node, OutType>) ||
			(!std::same_as<NBT_Node, OutType> && std::same_as<InType, OutType>)
		)
	)
	static void ProcessOrMove(InType &tIn, OutType &tOut, Args &&...args)
	{
		if (ProcessWithOut<Func>(tIn, tOut, std::forward<Args>(args)...) == ProcessResult::Fail)//注意哪怕函数是SuccessOnly的，因为Process有In/Out转换，也可能导致失败
		{
			tOut = std::move(tIn);
		}
		
		return;
	}

	template<ProcessFunc auto Func, IsBare InType, typename... Args>
	requires
	(
		ProcessTraits<FuncType_T<Func>>::IsSuccessOnly &&//限制总是成功
		std::same_as<typename ProcessTraits<FuncType_T<Func>>::InType, InType> &&//首参数必须是InType引用
		requires(InType &tIn, Args &&...args)
		{
			Func(tIn, std::forward<Args>(args)..., typename ProcessTraits<FuncType_T<Func>>::AccessType{});
		}
	)
	static void ProcessSuccOnly(InType &tIn, Args &&...args)
	{
		(void)Func(tIn, std::forward<Args>(args)..., typename ProcessTraits<FuncType_T<Func>>::AccessType{});
	}
	
	
	template<ProcessFuncWithOut auto Func, typename ToFunc, typename FallbackFunc, IsBare InType, typename... Args>
	requires
	(
		requires(ToFunc &&funcTo, FallbackFunc &&funcFallback, ProcessResult ret, InType &tIn, typename ProcessTraitsWithOut<FuncType_T<Func>>::OutType &tOut, Args &&...args)
		{
			{
				Process<Func>(tIn, tOut, std::forward<Args>(args)...)
			} -> std::same_as<ProcessResult>;
			{
				std::invoke(std::forward<ToFunc>(funcTo), tOut)
			};
			{
				std::invoke(std::forward<FallbackFunc>(funcFallback), tIn, ret)
			};
		}
	)
	static ProcessResult Transfer(ToFunc &&funcTo, FallbackFunc &&funcFallback, InType &tIn, Args &&...args)
	{
		using PTO = ProcessTraitsWithOut<FuncType_T<Func>>;
		typename PTO::OutType tOut{};
		auto ret = Process<Func>(tIn, tOut, std::forward<Args>(args)...);
		if (ret == ProcessResult::Done)
		{
			(void)std::invoke(std::forward<ToFunc>(funcTo), tOut);
		}
		else
		{
			(void)std::invoke(std::forward<FallbackFunc>(funcFallback), tIn, ret);
		}
	
		return ret;
	}
	
	template<ProcessFuncWithOut auto Func, typename ToFunc, IsBare InType, typename... Args>
	requires
	(
		requires(ToFunc &&funcTo, ProcessResult ret, InType &tIn, typename ProcessTraitsWithOut<FuncType_T<Func>>::OutType &tOut, Args &&...args)
		{
			{
				Process<Func>(tIn, tOut, std::forward<Args>(args)...)
			} -> std::same_as<ProcessResult>;
			{
				std::invoke(std::forward<ToFunc>(funcTo), tOut)
			};
		}
	)
	static void TransferOrDrop(ToFunc &&funcTo, InType &tIn, Args &&...args)
	{
		using PTO = ProcessTraitsWithOut<FuncType_T<Func>>;
		typename PTO::OutType tOut{};
		if (Process<Func>(tIn, tOut, std::forward<Args>(args)...) == ProcessResult::Done)
		{
			(void)std::invoke(std::forward<ToFunc>(funcTo), tOut);
		}
		else
		{
			//Drop
		}
	}


};

/*
================ ConversionTools 使用说明（Rules / Invoker） ================

一、总体流程
------------------------------------------------------------
TagMapping::DoMapping 遍历 V7 Compound：
  - 已注册的 key：调用对应的规则函数处理。
  - 未注册的 key：原样 move 到输出 Compound。
全部 key 处理完后执行 ctx.Commit(out)，提交上下文槽位的产物。

规则不需要手写 traits：框架通过 ProcessTraits 从函数签名自动识别
In / Out / 返回类型 / Cap。注册时把函数作为非类型模板参数传入。

二、规则函数签名
------------------------------------------------------------
规则函数必须以如下形式结尾（[] 表示可选，顺序固定）：

  RenameTransfer（有 out）：
    R Func(In& in, Out& out, [Cap&... caps,] NBT_Type::Int mcVer, ProcessWithOutTag)

  Inject（无 out）：
    R Func(In& in, [Cap&... caps,] NBT_Type::Int mcVer, ProcessTag)

  - In：V7 输入。NBT_Node 或具体 NBT 类型，必须是非 const 左值引用。
    写成具体类型时框架先检查节点 tag，不匹配直接按 Fail 处理（不调用函数）。
  - Out：V6 输出。NBT_Node 或具体 NBT 类型，必须是非 const 左值引用。
    框架先默认构造 out，再调用函数。
  - caps：可选，个数和顺序必须与注册时给出的 Capacity... 完全一致，
    位于 out（如有）之后、mcVer 之前；每个形参都必须是对应绑定的引用。
  - mcVer：NBT_Type::Int，按值传递（可以加 const，不能是引用）。
  - 末尾的 ProcessWithOutTag / ProcessTag 是访问标记：框架自动构造并追加，
    用户只需在形参列表声明，不要自己构造，也不要写成引用。
    ProcessWithOutTag 用于带 out 的形式，ProcessTag 用于 Inject 形式。

  返回类型：
    void          视为 Done
    bool          true = Done，false = Fail
    ProcessResult 原样使用（Drop 仅 RenameTransfer 有意义）
    通过 Rules::Inject 注册时禁止返回 ProcessResult（只能 void / bool）。

三、Cap（绑定参数）
------------------------------------------------------------
注册规则时把 Cap 类型作为模板参数传入，函数按相同顺序接收引用：

  Read<Slot>    读取 MappingContext 槽位（只读）
  Write<Slot>   读写 MappingContext 槽位（仅可写槽）
  RV7Key        当前 V7 key（const NBT_Type::String&）
  RV6Parent     当前 V6 目标 Compound（只读）
  WV6Parent     当前 V6 目标 Compound（可写）
  RRunner       只读的当前执行环境，用 Call<&RuleFunc>() 转调另一条规则

  - RV6Parent / WV6Parent 指向的“目标 Compound”受 At 影响：
    省略 At 时是当前 V6 输出节点；Into<Dest> 时重定向为 Dest。
  - 同一规则内，经 Into 重定向后 RWType 相同的 Cap 不能重复出现
    （NoParentAlias）。例如 RV6Parent 与 WV6Parent 不能同时申请；
    Into<Dest> 下 WV6Parent 与 Dest 等价，也不能同时申请。
  - RRunner 不要直接操作成员，只通过 Call<&RuleFunc>() 调用子规则。

四、结果与回退
------------------------------------------------------------
  RenameTransfer：
    Done  把 out 写入目标的 NewKey 下。
    Fail  丢弃 out，执行 OnFail 策略：
             KeepRenamed  （默认）原值移到 NewKey 下
             KeepOriginal 原值保留在原 key 下
             Drop         丢弃原值
    Drop  丢弃 out，不写入，也不执行 OnFail。

  Inject：
    只有一种回退：Fail 时把原 V7 节点按原 key 写入 At 指定的目标。
    没有 Drop 语义；Done 时框架不会自动写入任何值，需要输出时在函数内
    通过可写 Cap（如 Write<WV6Parent>）自行写入，或直接 move in。

  约定：返回 Fail / Drop 前不要修改 in，也不要写任何可写 Cap，
  否则回退依据的就不再是原始数据。

五、Rules 提供的规则
------------------------------------------------------------
以下均为 Rules<Context> 的静态成员函数，取地址即可放入 TagMapping 映射表：
    { MU8STRV("v7Key"), R::RenameTransfer<MU8RAW("v6Key"), Func> }

RenameTransfer<At, NewKey, Func, OnFail, Capacity...>
  - At 省略时默认 Into<WV6Parent>；OnFail 省略时默认 KeepRenamed。
  - 调用 Func（签名见第二节），Done 时把 out 写入 NewKey 下。
  - Func 不能申请写入目标 Compound（经 Into 重定向后与目标等价的 Cap
    会被拦截）；需要直接写目标请改用 Inject。

Inject<At, Func, Capacity...>
  - At 省略时默认 Into<WV6Parent>。
  - Func 通过可写 Cap 直接写目标；框架只负责调用和 Fail 回退。

RenameMove<At, NewKey> / RenameMove<NewKey>
  - 不调用用户函数，直接把原节点 move 到 NewKey 下。

RenameCast<At, NewKey, tagFrom, tagTo, OnFail> / RenameCast<NewKey, tagFrom, tagTo, OnFail>
  - 不调用用户函数；要求 tagFrom != tagTo，且目标类型可由源类型构造。
  - 检查源节点 tag：匹配则转换后写入 NewKey；不匹配按 OnFail 处理
    （默认 KeepRenamed）。

Legacy<At, Func> / Legacy<Func>    已弃用，新代码请用 Inject。
  - void Func(const NBT_Type::String& key, NBT_Node& val,
              NBT_Type::Compound& out, NBT_Type::Int mcVer)
  - 旧式钩子，直接拿到 key/value 与目标 Compound；At 决定 out 指向哪里。

Sequence<FuncPointer...>
  - 顺序调用多个规则函数指针。FuncPointer 即 Rules<Context>::FuncPointer：
        void(const NBT_Type::String& key, NBT_Node& val,
             NBT_Type::Compound& out, Context& ctx, NBT_Type::Int mcVer)
  - 注意它带 Context&，且不接受 At 重定向。

六、Invoker 直接调用（不经 Rules 注册表，用于函数间复用）
------------------------------------------------------------
访问标记由 Invoker 自动追加，下面所有 args 都不包含末尾的访问标记。

Invoker::Process<Func>(in, args...) -> ProcessResult
  - Func：RenameTransfer 或 Inject 形式的函数。
  - in：NBT_Node，或与 Func 的 In 相同的具体类型。
    in 为 NBT_Node 而 Func 的 In 是具体类型时，节点类型不匹配返回 Fail。
  - args：按 Func 形参顺序传入 out（如有）、Cap 的值、mcVer。
  - 返回：void→Done，bool→Done/Fail，ProcessResult 原样返回。
  - 只调用并解析返回值，不写 NewKey，也不执行 OnFail。

Invoker::ProcessWithOut<Func>(in, out, args...) -> ProcessResult
  - Func：RenameTransfer 形式。
  - out：NBT_Node，或与 Func 的 Out 相同的具体类型。
    out 为 NBT_Node 时按 Func 的 Out 类型装箱后传入。
  - args：Cap 的值、mcVer（不包含 out，也不包含访问标记）。

Invoker::ProcessSuccOnly<Func>(in, args...) -> void
  - Func 必须返回 void，且 Func 的 In 必须与 in 的具体类型完全一致，
    不做 NBT_Node 类型探测/转换。
  - args：按 Func 形参顺序传入（如有 out、Cap、mcVer 也要传）。
  - 用于确定成功、无需检查返回值的调用。

Invoker::ProcessOrMove<Func>(in, out, args...) -> void
  - Func：RenameTransfer 形式，返回 void 或 bool（不接受 ProcessResult）。
  - out：NBT_Node，或同时与 in、Func 的 Out 类型相同的具体 NBT 类型，
    否则编译期报错。
  - args：Cap 的值、mcVer。
  - Done：out 保留 Func 的结果；Fail：把 in move 到 out。
    输入类型不匹配同样视为 Fail，因此会触发原值回退。

Invoker::Transfer<Func>(to, fallback, in, args...) -> ProcessResult
  - Func：RenameTransfer 形式（返回 void / bool / ProcessResult）。
  - 内部默认构造临时 Out 并调用 Func。
  - to(out)：仅 Done 时调用，用于提交结果。
  - fallback(in, ret)：仅 Fail / Drop 时调用。
  - 返回 ProcessResult；Fail / Drop 都丢弃临时 out，
    是否视为整体失败由调用方决定。
  - args：Cap 的值、mcVer。

Invoker::TransferOrDrop<Func>(to, in, args...) -> void
  - 只有 to(out)，仅 Done 时调用；Fail / Drop 直接丢弃临时 out，
    不调用回退。
  - args：Cap 的值、mcVer。
*/

//TODO:核心逻辑独立，记得分文件夹，外围可切换JNI、可执行。

