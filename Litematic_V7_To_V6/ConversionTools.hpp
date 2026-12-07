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

#include <nbt_cpp/NBT_Node.hpp>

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

template<typename T>
requires(NBT_Type::IsValidType_V<T>)
struct TypeToTagSafe
{
	static constexpr NBT_TAG value = NBT_Type::TypeTag_V<T>;
};

template<>
struct TypeToTagSafe<NBT_Node>
{
	static constexpr NBT_TAG value = NBT_TAG::ENUM_END;
};

template<typename T>
constexpr NBT_TAG TypeToTagSafe_V = TypeToTagSafe<std::remove_cv_t<T>>::value;

static_assert(std::same_as<typename TagToTypeSafe<NBT_TAG::ENUM_END>::type, NBT_Node>);

template<NBT_TAG tagType>
using TagToTypeSafe_T = TagToTypeSafe<tagType>::type;


struct NoneValue//空值占位符
{};


template<NBT_TAG tagType = NBT_TAG::ENUM_END, typename DV = NoneValue, typename SS, typename ST>
requires
(
	NBT_String_Helper::Is_NBT_String_Or_View<std::remove_cvref_t<SS>> &&
	NBT_String_Helper::Is_NBT_String_Or_View<std::remove_cvref_t<ST>> &&
	(
		std::is_same_v<std::remove_cvref_t<DV>, NoneValue> ||
		std::is_constructible_v<TagToTypeSafe_T<tagType>, DV>//如果NoneValue，那么前面短路，否则tagType是END，那么测试NBT_NODE，否则按类型要求测试
	)
)
bool TryRenameMove(NBT_Type::Compound &cpdSource, SS &&strSource, NBT_Type::Compound &cpdTarget, ST &&strTarget, DV &&defaultVal = NoneValue{})
{
	if (NBT_Node *pSources = cpdSource.Has(std::forward<SS>(strSource));
		pSources != NULL && (tagType == NBT_TAG::ENUM_END || pSources->GetTag() == tagType))
	{
		cpdTarget.Put(std::forward<ST>(strTarget), std::move(*pSources));//always no cast, is same type, move nbt_node pack
		return true;
	}
	else
	{
		if constexpr (!std::same_as<std::remove_cvref_t<DV>, NoneValue>)
		{
			using Type_T = TagToTypeSafe_T<tagType>;//NBT_TAG::ENUM_END -> NBT_NODE
			if constexpr (std::same_as<std::remove_cvref_t<DV>, Type_T>)
			{
				cpdTarget.Put(std::forward<ST>(strTarget), std::forward<DV>(defaultVal));//no cast
			}
			else//requires DV constructible to Target_T
			{
				cpdTarget.Put(std::forward<ST>(strTarget), (Type_T)std::forward<DV>(defaultVal));//cast
			}
			
			return true;
		}
		else
		{
			return false;
		}
	}
}

template<NBT_TAG tagSourceType, NBT_TAG tagTargetType, typename DV = NoneValue, typename SS, typename ST>
requires
(
	NBT_String_Helper::Is_NBT_String_Or_View<std::remove_cvref_t<SS>> &&
	NBT_String_Helper::Is_NBT_String_Or_View<std::remove_cvref_t<ST>> &&
	tagSourceType != tagTargetType &&
	tagSourceType != NBT_TAG::ENUM_END &&
	tagTargetType != NBT_TAG::ENUM_END &&
	std::is_constructible_v<NBT_Type::TagToType_T<tagTargetType>, NBT_Type::TagToType_T<tagSourceType> &&> &&
	(
		std::is_same_v<std::remove_cvref_t<DV>, NoneValue> ||
		std::is_constructible_v<NBT_Type::TagToType_T<tagTargetType>, DV>
	)
)
bool TryRenameCast(NBT_Type::Compound &cpdSource, SS &&strSource, NBT_Type::Compound &cpdTarget, ST &&strTarget, DV &&defaultVal = NoneValue{})
{
	using Source_T = NBT_Type::TagToType_T<tagSourceType>;
	using Target_T = NBT_Type::TagToType_T<tagTargetType>;

	if (NBT_Node *pSources = cpdSource.Has(std::forward<SS>(strSource));
		pSources != NULL && pSources->GetTag() == tagSourceType)
	{
		cpdTarget.Put(std::forward<ST>(strTarget), (Target_T)std::move(pSources->Get<Source_T>()));//always cast
		return true;
	}
	else
	{
		if constexpr (!std::same_as<std::remove_cvref_t<DV>, NoneValue>)
		{
			if constexpr (std::same_as<std::remove_cvref_t<DV>, Target_T>)
			{
				cpdTarget.Put(std::forward<ST>(strTarget), std::forward<DV>(defaultVal));//no cast
			}
			else//requires DV constructible to Target_T
			{
				cpdTarget.Put(std::forward<ST>(strTarget), (Target_T)std::forward<DV>(defaultVal));//cast
			}
			return true;
		}
		else
		{
			return false;
		}	
	}
}

template<NBT_TAG tagType = NBT_TAG::ENUM_END, typename SS, typename ST, typename F>
requires
(
	NBT_String_Helper::Is_NBT_String_Or_View<std::remove_cvref_t<SS>> &&
	NBT_String_Helper::Is_NBT_String_Or_View<std::remove_cvref_t<ST>> &&
	(
		(
			tagType == NBT_TAG::ENUM_END &&
			std::same_as<std::invoke_result_t<F, NBT_Node &, NBT_Node &>, bool>//invoke_result_t失败良定义：原子约束满足性检查时，如果替换导致立即上下文中的类型或表达式无效，则约束不满足。
		) ||
		(
			tagType != NBT_TAG::ENUM_END &&//短路求值保护NBT_Type::TagToType_T<tagType>中的requires，否则硬错误
			std::same_as<std::invoke_result_t<F, NBT_Type::TagToType_T<tagType> &, NBT_Node &>, bool>//invoke_result_t失败良定义：原子约束满足性检查时，如果替换导致立即上下文中的类型或表达式无效，则约束不满足。
		)
	)
)// use: [](NBT_Node/NBT_Type::xxx &v7Val, NBT_Node &v6Val) -> bool {};
bool TryRenameTransfer(NBT_Type::Compound &cpdSource, SS &&strSource, NBT_Type::Compound &cpdTarget, ST &&strTarget, F &&funcTransfer)
{
	if (NBT_Node *pSources = cpdSource.Has(std::forward<SS>(strSource)); pSources != NULL)
	{
		NBT_Node tmpTarget{};
		if constexpr (tagType == NBT_TAG::ENUM_END)//不解包
		{
			if (!std::invoke(std::forward<F>(funcTransfer), *pSources, tmpTarget))
			{
				return false;
			}
		}
		else//constexpr
		{
			using Type_T = NBT_Type::TagToType_T<tagType>;//必不可能为NBT_TAG::ENUM_END
			if (pSources->GetTag() != tagType ||//短路求值保护Get<Type_T>()
				!std::invoke(std::forward<F>(funcTransfer), pSources->Get<Type_T>(), tmpTarget))
			{
				return false;
			}
		}

		cpdTarget.Put(std::forward<ST>(strTarget), std::move(tmpTarget));
		return true;
	}
	else
	{
		return false;
	}
}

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


#define MU8RAW(charLiteralString) U8TOMU8RAW(u8##charLiteralString)
#define RAWARR2STR(MUTF8RawArray) NBT_Type::String::View{ MUTF8RawArray.data(), MUTF8RawArray.size() }

template <class T>
struct IsStdArrayImpl : std::false_type
{};

template <class T, std::size_t N>
struct IsStdArrayImpl<std::array<T, N>> : std::true_type
{};

template <class T>
concept IsStdArray = IsStdArrayImpl<std::remove_cvref_t<T>>::value;

template<typename SL>
concept IsMU8StringArray = IsStdArray<SL> && std::same_as<typename std::remove_cvref_t<SL>::value_type, MUTF8_Char_Type>;

template<typename Map, typename Context, typename In, typename Out>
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
	Map mapTagProcessing;

public:
	TagMappingImpl(std::initializer_list<MapEntryType> initlist)
		: mapTagProcessing(initlist)
	{}

	template<typename... Args>
	requires(std::is_constructible_v<MapType, Args&&...>)
	TagMappingImpl(Args&&... args)
		: mapTagProcessing(std::forward<Args>(args)...)
	{}

	template<typename F>
	auto Before(F &&f)
	{
		return std::invoke(f, mapTagProcessing);
	}

	template<typename F>
	auto After(F &&f)
	{
		return std::invoke(f, mapTagProcessing);
	}

	void DoMapping(InType &in, OutType &out, ContextType &ctx)
	{
		//TODO



	}


};


template<typename K, typename V, typename Ctx, typename I, typename O>
class TagMapping : public TagMappingImpl<std::unordered_map<K, V>, Ctx, I, O>
{
	using Base = TagMappingImpl<std::unordered_map<K, V>, Ctx, I, O>;
	using Base::Base;//继承基类构造
};

template<typename T>
struct TypeBase
{};

template<size_t i, typename T>
struct Indexed : public TypeBase<T>
{};

template<typename Seq, typename... Ts>
struct UniqueCheckerImpl;

template<size_t... Is, typename... Ts>
struct UniqueCheckerImpl<std::index_sequence<Is...>, Ts...> : public Indexed<Is, Ts>...
{};

template<typename... Ts>
using UniqueChecker = UniqueCheckerImpl<std::index_sequence_for<Ts...>, Ts...>;

template<typename... Ts>
concept IsUniqueTypes = (std::is_convertible_v<UniqueChecker<Ts...> *, TypeBase<Ts> *> && ...);

static_assert(IsUniqueTypes<int, double, char>);
static_assert(IsUniqueTypes<>);
static_assert(!IsUniqueTypes<int, bool, int>);
static_assert(!IsUniqueTypes<bool, bool, int>);
static_assert(!IsUniqueTypes<int, int>);

template<typename T, typename... Ts>
concept IsInTypeList = (std::is_same_v<T, Ts> && ...);

template <typename T>
concept HasConstValue = requires(const T & t)
{
	{
		t.Value()
	};
	requires
	!std::is_reference_v<decltype(t.Value())> ||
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
concept IsStorageType = HasConstValue<T> || HasMutableValue<T>;

template<HasConstValue T>
struct I
{
	using Type = T;
};

template<HasMutableValue T>
struct O
{
	using Type = T;
};

template<typename T>
requires(HasConstValue<T> &&HasMutableValue<T>)
struct IO
{
	using Type = T;
};


struct StorageTypeExample
{
public:
	int val;

public://accessor
	auto &Value(void)//r/w
	{
		return val;
	}

	const auto &Value(void) const//r
	{
		return val;
	}

public:
	template<typename T>
	void Commit(T &data)
	{
		data.Put("val", val);
	}

};

static_assert(IsStorageType<StorageTypeExample>);

template<typename... Types>
requires IsUniqueTypes<Types...> && (IsStorageType<Types> && ...)
class MappingContext
{
public:
	using StorageType = std::tuple<Types...>;

protected:
	StorageType storage;

	template<typename T, typename D>
	static auto TryCommit(T &val, D &data)
	{
		if constexpr (requires{val.Commit(data)})//has commit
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
	template<typename... Args>
	requires(std::is_constructible_v<StorageType, Args&&...>)
	MappingContext(Args&&... args)
		: storage(std::forward<Args>(args)...)
	{}

	template<typename T>
	requires IsInTypeList<T, Types...>
	auto &Value(void)
	{
		return std::get<T>(storage).Value();
	}

	StorageType &Storage(void)
	{
		return storage;
	}

	template<typename T>
	void Commit(T &data)
	{
		std::apply(
			[this](auto&... vals) -> void
			{
				(TryCommit(vals, data), ...);
			},
			storage
		);
	}
};



template<typename F>
struct ProcTraits : public ProcTraits<decltype(&F::operator())>//非泛型lambda转类成员
{};

template<typename C, typename R, typename In, typename... Caps>
struct ProcTraits<R(C:: *)(In &, NBT_Node &, Caps...) const> : public ProcTraits<R(*)(In &, NBT_Node &, Caps...)>//类成员函数const
{};

template<typename C, typename R, typename In, typename... Caps>
struct ProcTraits<R(C:: *)(In &, NBT_Node &, Caps...)> : public ProcTraits<R(*)(In &, NBT_Node &, Caps...)>//类成员函数no const
{};

template<typename R, typename In, typename... Caps>
struct ProcTraits<R(*)(In &tagIn, NBT_Node &tagOut, Caps...)>//普通指针
{
	using In_T = In;
	using Caps_T = std::tuple<Caps...>;
	static constexpr NBT_TAG tag = TypeToTagSafe_V<In>;
	static constexpr bool bLegacy = std::is_void_v<R>;
};


