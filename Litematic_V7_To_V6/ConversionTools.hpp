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

#include <nbt_cpp/NBT_Node.hpp>
#include <util/MyAssert.hpp>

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
		std::same_as<std::remove_cvref_t<DV>, NoneValue> ||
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
	tagSourceType < NBT_TAG::ENUM_END &&
	tagTargetType < NBT_TAG::ENUM_END &&
	std::is_constructible_v<NBT_Type::TagToType_T<tagTargetType>, NBT_Type::TagToType_T<tagSourceType> &&> &&
	(
		std::same_as<std::remove_cvref_t<DV>, NoneValue> ||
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
			tagType < NBT_TAG::ENUM_END &&//短路求值保护NBT_Type::TagToType_T<tagType>中的requires，否则硬错误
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

template <typename T>
struct IsStdArrayImpl : std::false_type
{};

template <typename T, std::size_t N>
struct IsStdArrayImpl<std::array<T, N>> : std::true_type
{};

template <typename T>
concept IsStdArray = IsStdArrayImpl<std::remove_cvref_t<T>>::value;

template<typename SL>
concept IsMU8StringArray = IsStdArray<SL> && std::same_as<typename std::remove_cvref_t<SL>::value_type, MUTF8_Char_Type>;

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
	void DoMapping(InType &in, OutType &out, ContextType &ctx, const NBT_Type::Int iMcVer, F &&f = {}) const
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

		if constexpr (!std::same_as<std::remove_cvref_t<F>, NoneValue>)
		{
			std::invoke(std::forward<F>(f), mapTagProcessing, in, out, ctx, iMcVer);//在提交之前执行
		}
		
		ctx.Commit(out);//槽位的产物提交
	}
};


template<typename V, typename Ctx>
class TagMapping : public TagMappingImpl<std::unordered_map<NBT_Type::String, V>, Ctx, NBT_Type::Compound, NBT_Type::Compound>
{
	using Base = TagMappingImpl<std::unordered_map<NBT_Type::String, V>, Ctx, NBT_Type::Compound, NBT_Type::Compound>;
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
struct CompoundCommit
{
	template<typename T, typename U>
	void operator()(T &data, U &value) const
	{
		constexpr static auto strKey = RAWARR2STR(Key);
		if (!value.Empty())
		{
			data.Put(strKey, std::move(value));
		}
	}
};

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
	requires(!std::same_as<std::remove_cvref_t<decltype(Func)>, NoneValue>)
	void Commit(D &data)
	{
		std::invoke(Func, data, value);
	}
};

static_assert(HasConstValue<ContextSlot<const NBT_Type::Compound, CompoundCommit<MU8RAW("test")>{}>>);
static_assert(HasConstValue<ContextSlot<NBT_Type::Compound, CompoundCommit<MU8RAW("test")>{}>>);

static_assert(!HasMutableValue<ContextSlot<const NBT_Type::Compound, CompoundCommit<MU8RAW("test")>{}>>);
static_assert(HasMutableValue<ContextSlot<NBT_Type::Compound, CompoundCommit<MU8RAW("test")>{}>>);

template<typename... Ts>
struct TypeList
{
	static constexpr size_t TypeSize = sizeof...(Ts);
};

template<typename T, typename TList>
struct IsInTypeListImpl
{
	static constexpr bool value = false;
};

template<typename T, typename... Ts>
struct IsInTypeListImpl<T, TypeList<Ts...>>
{
	static constexpr bool value = (std::same_as<T, Ts> || ...);
};

template<typename T, typename TList>
concept IsInTypeList = IsInTypeListImpl<T, TList>::value;


template<typename T>
struct IsTypeListImpl : public std::false_type
{};

template<typename... Ts>
struct IsTypeListImpl<TypeList<Ts...>> : public std::true_type
{};

template<typename T>
concept IsTypeList = IsTypeListImpl<T>::value;

template<typename... A, typename... B>
TypeList<A..., B...> operator+(TypeList<A...>, TypeList<B...>);

template<IsTypeList TL, IsTypeList TR>
using TypeListMerge = decltype(TL{} + TR{});

template<IsTypeList... Ls>
using TypeListConcat = decltype((TypeList<>{} + ... + Ls{}));

template<typename... Ts, std::size_t... I>
auto PopBackImpl(TypeList<Ts...>, std::index_sequence<I...>)
-> decltype((TypeList<>{} + ... + std::conditional_t<(I + 1 < sizeof...(Ts)), TypeList<Ts>, TypeList<>>{}));

template<typename... Ts>
requires(sizeof...(Ts) > 1)
auto PopBackImpl(TypeList<Ts...> l) -> decltype(PopBackImpl(l, std::index_sequence_for<Ts...>{}));


template<typename... Ts>
requires(sizeof...(Ts) == 0 || sizeof...(Ts) == 1)
TypeList<> PopBackImpl(TypeList<Ts...>);

template<typename... Ts>
requires(sizeof...(Ts) > 0)
auto EndImpl(TypeList<Ts...>) -> decltype((std::type_identity<Ts>{}, ...));

template<typename T>
using TypeListPopBack = decltype(PopBackImpl(T{}));

template<typename T>
using TypeListEnd = typename decltype(EndImpl(T{}))::type;

template<typename T, typename... Ts>
TypeList<Ts...> PopFrontImpl(TypeList<T, Ts...>);

template<typename T>
requires(T::TypeSize > 0)
using TypeListPopFront = decltype(PopFrontImpl(T{}));

template<typename T, typename... Ts>
std::type_identity<T> FrontImpl(TypeList<T, Ts...>);

template<typename T>
requires(T::TypeSize > 0)
using TypeListFront = typename decltype(FrontImpl(T{}))::type;


template<typename... Types>
requires(IsUniqueTypes<Types...> && (IsStorageSlotType<Types> && ...))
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
	requires(std::is_constructible_v<StorageType, Args&&...>)
	MappingContext(Args&&... args)
		: storage(std::forward<Args>(args)...)
	{}

	template<typename T>
	requires IsInTypeList<T, StoragedTypeList>
	auto &Value(void)
	{
		return std::get<T>(storage).Value();
	}

	template<typename T>
	requires IsInTypeList<T, StoragedTypeList>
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

template <typename T>
struct ValidMappingContextImpl : public std::false_type
{};

template <typename... Ts>
requires(IsUniqueTypes<Ts...> && (IsStorageSlotType<Ts> && ...))
struct ValidMappingContextImpl<MappingContext<Ts...>> : public std::true_type
{};

template <typename T>
concept ValidMappingContext = ValidMappingContextImpl<T>::value;

template <typename... Args>
requires(sizeof...(Args) > 0)
using LastType_T = typename decltype((std::type_identity<Args>{}, ...))::type;

template<typename F>
struct ProcessTraits;

template<typename F>
requires(requires(F f) { &F::operator(); })
struct ProcessTraits<F>
	: public ProcessTraits<decltype(&F::operator())>//非泛型lambda转类成员
{};

template<typename C, typename R, typename... Args>
struct ProcessTraits<R(C:: *)(Args...) const>//类成员函数const
	: public ProcessTraits<R(*)(Args...)>//类成员转函数指针
{};

template<typename C, typename R, typename... Args>
struct ProcessTraits<R(C:: *)(Args...) const noexcept>//类成员函数const noexcept
	: public ProcessTraits<R(*)(Args...)>//类成员转函数指针
{};

template<typename C, typename R, typename... Args>
struct ProcessTraits<R(C:: *)(Args...)>//类成员函数noconst
	: public ProcessTraits<R(*)(Args...)>//类成员转函数指针
{};

template<typename C, typename R, typename... Args>
struct ProcessTraits<R(C:: *)(Args...) noexcept>//类成员函数noconst noexcept
	: public ProcessTraits<R(*)(Args...)>//类成员转函数指针
{};

template<typename R, typename... Args>
struct ProcessTraits<R(*)(Args...) noexcept> : public ProcessTraits<R(*)(Args...)>//普通函数指针noexcept
{};

template<typename R, typename In, typename... Args>
requires
(
	(std::is_void_v<R> || std::same_as<R, bool>) &&
	(std::same_as<In, NBT_Node> || NBT_Type::IsValidType_V<In>) &&
	(sizeof...(Args) > 0 && std::same_as<std::remove_cvref_t<LastType_T<Args...>>, NBT_Type::Int>)//至少有一个，也就是末尾Int
)
struct ProcessTraits<R(*)(In &tagIn, Args...)>//普通函数指针
{
	using InType = In;
	using ArgList = TypeListPopBack<TypeList<Args...>>;//去除末尾Int
	static constexpr NBT_TAG tag = TypeToTagSafe_V<In>;
	static constexpr bool IsLegacy = std::is_void_v<R>;
};

template<typename T>
concept LvalueRef = std::is_lvalue_reference_v<T>;

template<HasConstValue T>
requires(std::same_as<std::remove_cvref_t<T>, T>)
struct Read
{
public:
	using Type = T;

	template<typename S>
	requires(LvalueRef<decltype(std::as_const(std::declval<S &>().ctx).template Value<T>())>)
	static auto Value(S &site) -> decltype(std::as_const(site.ctx).template Value<T>())
	{
		return std::as_const(site.ctx).template Value<T>();
	}
};

template<HasMutableValue T>
requires(std::same_as<std::remove_cvref_t<T>, T>)
struct Write
{
public:
	using Type = T;

	template<typename S>
	requires(LvalueRef<decltype(std::declval<S &>().ctx.template Value<T>())>)
	static auto Value(S &site) -> decltype(site.ctx.template Value<T>())
	{
		return site.ctx.template Value<T>();
	}
};

template<typename T, typename S>
concept IsRW =
requires(S &site)
{
	{ T::Value(site) } -> LvalueRef;
};

template<typename T, typename S>
using RWRetType = decltype(T::Value(std::declval<S &>()));

template<typename T, typename S>
concept IsConstRet = std::is_const_v<std::remove_reference_t<RWRetType<T, S>>>;

template<typename F>
concept ProcessFunc = requires { typename ProcessTraits<F>::InType; };

struct V6ParentTag
{};

struct WV6Parent
{
	using Type = V6ParentTag;//去重
	template<typename S>
	static NBT_Type::Compound &Value(S &site)
	{
		return site.cpdV6Parent;
	}
};

struct RV6Parent
{
	using Type = V6ParentTag;//去重
	template<typename S>
	static const NBT_Type::Compound &Value(S &site)
	{
		return site.cpdV6Parent;
	}
};

struct RKeyV7//默认使用自身去重
{
	template<typename S>
	static const NBT_Type::String &Value(S &site)
	{
		return site.strV7Key;
	}
};

template<typename T>
struct RWTypeImpl
{
	using Type = T;
};

template<typename T>
requires(requires { typename T::Type; })
struct RWTypeImpl<T>
{
	using Type = std::remove_cvref_t<typename T::Type>;
};

template<typename T>
using RWType = typename RWTypeImpl<T>::Type;

template<typename T>
concept IsConstV = std::is_const_v<T>;

template<typename Arg, typename Cap, typename Site>
concept CapArgMatch =
IsRW<Cap, Site> && LvalueRef<Arg> &&
std::same_as<std::remove_cvref_t<Arg>, std::remove_cvref_t<RWRetType<Cap, Site>>> &&
std::is_convertible_v<RWRetType<Cap, Site>, Arg>;

template<typename ArgsList, typename CapsList, typename Site>
struct CapsArgListMatchImpl : public std::false_type
{};

template<typename... Args, typename... Caps, typename Site>
requires(sizeof...(Args) == sizeof...(Caps))
struct CapsArgListMatchImpl<TypeList<Args...>, TypeList<Caps...>, Site>
	: public std::bool_constant<(CapArgMatch<Args, Caps, Site> && ...)>
{};

template<typename T>
struct IsUniqueCaps;

template<typename... Caps>
struct IsUniqueCaps<TypeList<Caps...>>
	: public std::bool_constant<IsUniqueTypes<RWType<Caps>...>>
{};


template<typename ArgList, typename CapList, typename Site>
concept ArgsCapsMatch =
IsTypeList<ArgList> && IsTypeList<CapList> &&
ArgList::TypeSize == CapList::TypeSize &&
CapsArgListMatchImpl<ArgList, CapList, Site>::value &&
IsUniqueCaps<CapList>::value;

//Transfer首个其余参数必须是NBT_Node&，去掉后才是Caps
template<typename F>
concept TransferFunc = ProcessFunc<F> &&
ProcessTraits<F>::ArgList::TypeSize > 0 &&
std::same_as<TypeListFront<typename ProcessTraits<F>::ArgList>, NBT_Node &>;

template<TransferFunc F>
using TransferCaps = TypeListPopFront<typename ProcessTraits<F>::ArgList>;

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
concept IsDest = IsRW<T, S> && std::same_as<RWRetType<T, S>, NBT_Type::Compound &>;

template<auto F>//func f
#ifdef _MSC_VER
using FuncType_T = std::decay_t<decltype(F)>;
#else
using FuncType_T = decltype(F);
#endif

template<ValidMappingContext Context>
class Rules
{
	Rules(void) = delete;
	~Rules(void) = delete;

public:
	using FuncType = void(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer);
	using FuncPointer = FuncType *;
	using ContextType = Context;

protected:
	struct Site
	{
		Context &ctx;
		NBT_Type::Compound &cpdV6Parent;
		const NBT_Type::String &strV7Key;
	};

	template<auto Func, IsRW<Site>... Capacity, typename... Front>
	static bool InvokeProcessFunc(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer, Front&... front)
	{
		using PT = ProcessTraits<FuncType_T<Func>>;

		Site site{ ctx, cpdV6Val, strV7Key };

		auto CallFunc = [&](auto &in) -> bool
		{
			if constexpr (PT::IsLegacy)
			{
				std::invoke(Func, in, front..., Capacity::Value(site)..., iMcVer);
				return true;
			}
			else
			{
				return std::invoke(Func, in, front..., Capacity::Value(site)..., iMcVer);
			}
		};

		if constexpr (PT::tag == NBT_TAG::ENUM_END)
		{
			return CallFunc(nodeV7Val);
		}
		else
		{
			return nodeV7Val.GetTag() == PT::tag && CallFunc(nodeV7Val.Get<typename PT::InType>());//短路保护Get
		}
	}

	template<NBT_TAG tagFrom, NBT_TAG tagTo>
	static bool CastFunc(NBT_Type::TagToType_T<tagFrom> &in, NBT_Node &out, const NBT_Type::Int iMcVer)
	{
		out.Set<NBT_Type::TagToType_T<tagTo>>(std::move(in));
		return true;
	}

public:
	template<typename Dest, FuncPointer Inner>
	requires(IsDest<Dest, Site> && Inner != nullptr)
	static void Into(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		Site site{ ctx, cpdV6Val, strV7Key };
		Inner(strV7Key, nodeV7Val, Dest::Value(site), ctx, iMcVer);//狸猫换太子，只影响写入、回退位置。
	}

	template<IsMU8StringArray auto NewKey>
	static void RenameMove(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		static constexpr auto strNewKey = RAWARR2STR(NewKey);
		cpdV6Val.Put(strNewKey, std::move(nodeV7Val));
	}

	template<IsMU8StringArray auto NewKey, NBT_TAG tagFrom, NBT_TAG tagTo, FallbackPolicy OnFail = KeepRenamed>
	requires
	(
		tagFrom != tagTo && tagFrom < NBT_TAG::ENUM_END && tagTo < NBT_TAG::ENUM_END &&
		std::is_constructible_v<NBT_Type::TagToType_T<tagTo>, NBT_Type::TagToType_T<tagFrom> &&>
	)
	static void RenameCast(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		RenameTransfer<NewKey, &CastFunc<tagFrom, tagTo>, OnFail>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
	}

	template<IsMU8StringArray auto NewKey, ProcessFunc auto Func, FallbackPolicy OnFail = KeepRenamed, IsRW<Site>... Capacity>
	requires
	(
		!std::same_as<Capacity, WV6Parent> &&//禁止写入parent，使用Capacity或注入，而不是Transfer
		TransferFunc<FuncType_T<Func>> && ArgsCapsMatch<TransferCaps<FuncType_T<Func>>, TypeList<Capacity...>, Site>
	)
	static void RenameTransfer(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		static constexpr auto strNewKey = RAWARR2STR(NewKey);
		NBT_Node nodeV6Out;
		if (InvokeProcessFunc<Func, Capacity...>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer, nodeV6Out))
		{
			cpdV6Val.Put(strNewKey, std::move(nodeV6Out));
		}
		else
		{
			OnFail::Apply(strV7Key, strNewKey, nodeV7Val, cpdV6Val);
		}
	}

	template<ProcessFunc auto Func, IsRW<Site>... Capacity>
	requires
	(
		ArgsCapsMatch<InjectCaps<FuncType_T<Func>>, TypeList<Capacity...>, Site> &&
		ProcessTraits<FuncType_T<Func>>::IsLegacy && ProcessTraits<FuncType_T<Func>>::tag == NBT_TAG::ENUM_END
	)
	static void Inject(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		(void)InvokeProcessFunc<Func, Capacity...>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
	}

	template<void(*Func)(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)>
	static void Legacy(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		(void)Func(strV7Key, nodeV7Val, cpdV6Val, iMcVer);
	}
};

/*
# 依赖图

图例：`──▶` 直接依赖；`┄┄▶` 间接依赖（经 concept / `decltype` 传递）；`⚠` requires 敏感点（短路/良定义性/多层间接）；`[外]` 外部库；`{ }` concept；`< >` 模板特化；`L#` 层级。

---

## 主图：全局层次

```
┌────────────────────────────────────────────────────────────────────────────┐
│ [外] nbt_cpp/NBT_Node.hpp                                                  │
│  NBT_Node  NBT_TAG  NBT_Type::{Compound,String,Int,TagToType_T,            │
│                                TypeTag_V,IsValidType_V}                    │
│  NBT_String_Helper::Is_NBT_String_Or_View   MUTF8_Char_Type   U8TOMU8RAW   │
└───────────────────────────────────┬────────────────────────────────────────┘
									│
   ┌─────────────┬─────────────┬────┴────────┬──────────────────┐
   ▼             ▼             ▼             ▼                  ▼
NBT_Node   NBT_Type::*     NBT_TAG   NBT_String_Helper    MUTF8_Char_Type
   │             │             │             │                  │
   └──────┬──────┴──────┬──────┴──────┬──────┴────────┬─────────┘
		  ▼             ▼             ▼               ▼
┌────────────────────────────────────────────────────────────────────────────┐
│ L1 类型桥接 / 字面量                                                       │
│  TagToTypeSafe<TAG> ◀──互逆──▶ TypeToTagSafe<T>                            │
│  TagToTypeSafe_T<TAG>          TypeToTagSafe_V<T>                          │
│  NoneValue        MU8RAW()        RAWARR2STR()                             │
└───────────────────────────────────┬────────────────────────────────────────┘
									│
		  ┌─────────────────────────┴─────────────────────────┐
		  ▼                                                   ▼
┌─────────────────────────────┐                   ┌─────────────────────────────┐
│ L2a  TypeList 家族          │                   │ L2b  唯一性 / Array         │
│   (细化图 A)                │                   │   (细化图 B)                │
└─────────────┬───────────────┘                   └─────────────┬───────────────┘
			  └───────────────────────┬─────────────────────────┘
									  ▼
┌────────────────────────────────────────────────────────────────────────────┐
│ L3  Slot / Context        (细化图 C)                                       │
│   HasConstValue / HasMutableValue → IsStorageSlotType                      │
│   CompoundCommit<Key>  →  ContextSlot<T,Func>  →  MappingContext<Ts...>    │
│   ValidMappingContext {concept}                                            │
└───────────────────────────────────┬────────────────────────────────────────┘
									│
		  ┌─────────────────────────┴──────────────────────────┐
		  ▼                                                    ▼
┌─────────────────────────────┐                   ┌─────────────────────────────┐
│ L4  ProcessTraits           │◀────── ArgList ───│ L5  Capacity 体系 + 匹配    │
│   (细化图 E)                │                   │   (细化图 D)                │
│   ProcessFunc {concept}     │                   │   ArgsCapsMatch {concept}   │
│                             │                   │   TransferFunc / InjectCaps │
└─────────────┬───────────────┘                   └─────────────┬───────────────┘
			  │                                                 │
			  └──────────────────────┬──────────────────────────┘
									 ▼
┌────────────────────────────────────────────────────────────────────────────┐
│ L6  Fallback 策略                                                          │
│   KeepRenamed / KeepOriginal / Drop   →   FallbackPolicy {concept}         │
└───────────────────────────────────┬────────────────────────────────────────┘
									▼
┌────────────────────────────────────────────────────────────────────────────┐
│ L7  Rules<Context>          (细化图 F)                                     │
│   requires ValidMappingContext<Context>                                    │
│   Site   InvokeProcessFunc   CastFunc                                      │
│   Into / RenameMove / RenameCast / RenameTransfer / Inject / Legacy        │
│   IsDest {concept}                                                         │
└───────────────────────────────────┬────────────────────────────────────────┘
									▼
┌────────────────────────────────────────────────────────────────────────────┐
│ L8  TagMappingImpl<Map,Ctx,In,Out>   →   TagMapping<V,Ctx>                 │
│   DoMapping: 遍历 in → 命中 mapTagProcessing → invoke(rule) → ctx.Commit   │
└────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────┐
│ 独立自由函数（不依赖 L3–L8，仅依赖 L1 + 外部）                              │
│   TryRenameMove<TAG,DV>         ⚠ 依赖 TagToTypeSafe_T<TAG>                │
│   TryRenameCast<Src,Tgt,DV>     ⚠ 依赖 NBT_Type::TagToType_T<both>         │
│   TryRenameTransfer<TAG,F>      ⚠ 依赖 std::invoke + NBT_Node::Get<T>      │
│   String2Int(String)            ⚠ 缺 inline（ODR），依赖 from_chars<char>  │
└────────────────────────────────────────────────────────────────────────────┘
```

---

## 细化图 A — TypeList 家族

```
┌─ TypeList<Ts...> ──────────────────────────────────────────────────────────┐
│  { TypeSize = sizeof...(Ts) }                                              │
│                                                                            │
│  operator+(TypeList<A...>, TypeList<B...>) → TypeList<A...,B...>           │
│       │  (仅声明，仅用于 decltype)                                          │
│       ├── TypeListMerge<TL,TR> = decltype(TL{} + TR{})                     │
│       └── TypeListConcat<Ls...> = decltype((TypeList<>{} + ... + Ls{}))    │
│                                                                            │
│  PopBackImpl<TypeList<Ts...>, index_sequence<I...>>                        │
│       ⚠ 折叠: (TypeList<>{} + ... +                                         │
│                std::conditional_t<(I+1<N), TypeList<Ts>, TypeList<>>{})    │
│       ├── PopBackImpl(TypeList<Ts...>) requires sizeof...>1  ──┐           │
│       ├── PopBackImpl(TypeList<Ts...>) requires sizeof...∈{0,1} → TypeList<>│
│       └── TypeListPopBack<L> = decltype(PopBackImpl(L{}))      │           │
│                                                                │           │
│  EndImpl<TypeList<Ts...>> → decltype((type_identity<Ts>{}, ...))│           │
│       └── TypeListEnd<L> = decltype(EndImpl(L{}))::type        │           │
│                                                                │           │
│  PopFrontImpl<TypeList<T, Ts...>> → TypeList<Ts...>            │           │
│       └── TypeListPopFront<L> requires L::TypeSize>0           │           │
│                                                                │           │
│  FrontImpl<TypeList<T, Ts...>> → type_identity<T>              │           │
│       └── TypeListFront<L> requires L::TypeSize>0              │           │
│                                                                │           │
│  IsInTypeListImpl<T, TypeList<Ts...>> = (same_as<T,Ts> || ...) │           │
│       └── IsInTypeList<T,L> {concept}                          │           │
│                                                                │           │
│  IsTypeListImpl<TypeList<...>> : true_type                     │           │
│       └── IsTypeList<T> {concept}                              │           │
│                                                                │           │
│  LastType_T<Args...> = decltype((type_identity<Args>{}, ...))::type        │
│       ⚠ 逗号折叠，至少一个参数                                              │
└────────────────────────────────────────────────────────────────────────────┘
```

---

## 细化图 B — 唯一性 / Array

```
┌─ 唯一性（Boost.Mp11 技巧） ────────────────────────────────────────────────┐
│  TypeBase<T> {}                                                            │
│  Indexed<i, T> : TypeBase<T> {}                                            │
│                                                                            │
│  UniqueCheckerImpl<index_sequence<Is...>, Ts...>                           │
│         : Indexed<Is, Ts>...        ⚠ 多重继承，重复 T 造成基类歧义        │
│                                                                            │
│  UniqueChecker<Ts...> = UniqueCheckerImpl<index_sequence_for<Ts...>, Ts...>│
│         │                                                                  │
│         ▼  (is_convertible_v<UniqueChecker*, TypeBase<Ts>*> && ...)        │
│  IsUniqueTypes<Ts...> {concept}                                            │
│                                                                            │
│  static_assert 用例: <int,double,char> ✓  <> ✓                            │
│                      <int,bool,int> ✗    <bool,bool,int> ✗  <int,int> ✗   │
└────────────────────────────────────────────────────────────────────────────┘

┌─ Array ────────────────────────────────────────────────────────────────────┐
│  IsStdArrayImpl<T>           : false_type                                  │
│  IsStdArrayImpl<std::array<T,N>> : true_type                               │
│         └── IsStdArray<T> {concept}                                        │
│                                                                            │
│  IsMU8StringArray<SL> =                                                    │
│       IsStdArray<SL>                                                       │
│     ∧ same_as<SL::value_type, MUTF8_Char_Type>    ⚠ 外部类型              │
└────────────────────────────────────────────────────────────────────────────┘
```

---

## 细化图 C — Slot / Context

```
┌─ 访问探测 ─────────────────────────────────────────────────────────────────┐
│  HasConstValue<T> = requires(const T& t){                                  │
│        { t.Value() }                                                       │
│      requires lvalue_ref<decltype> ∧ is_const<remove_ref> }                │
│  HasMutableValue<T> = requires(T& t){ ... 同上但 !is_const ... }           │
│         │                                                                  │
│         ▼                                                                  │
│  IsStorageSlotType<T> = HasConstValue<T> || HasMutableValue<T>             │
└────────────────────────────────────────────────────────────────────────────┘

┌─ Slot 实现 ────────────────────────────────────────────────────────────────┐
│  CompoundCommit<Key>  (Key: IsMU8StringArray auto)                         │
│      operator()(T& data, U& value) const                                   │
│         static constexpr strKey = RAWARR2STR(Key)                          │
│         if (!value.Empty()) data.Put(strKey, move(value))                  │
│                                                                            │
│  ContextSlot<T, Func=NoneValue>                                            │
│      Storage = T;  value;  ⚠ T 可为引用 T&                                 │
│      IsConst = is_const<remove_reference<T>>                               │
│      Value()        requires !IsConst          // r/w                      │
│      Value() const                             // r                        │
│      Commit<D>(D&)  requires Func ≠ NoneValue                              │
│          → std::invoke(Func, data, value)                                  │
│                                                                            │
│  static_assert:  HasConstValue / HasMutableValue 组合正确                  │
└────────────────────────────────────────────────────────────────────────────┘
			  │
			  ▼
┌─ MappingContext ───────────────────────────────────────────────────────────┐
│  requires IsUniqueTypes<Ts...> ∧ (IsStorageSlotType<Ts> && ...)            │
│  StorageType = std::tuple<Types...>;  StoragedTypeList = TypeList<Ts...>   │
│  storage (protected)                                                       │
│  拷贝/移动 构造与赋值 = delete   ⚠ 因 Slot 可持引用（有意为之）            │
│                                                                            │
│  Value<T>() requires IsInTypeList<T, StoragedTypeList>                     │
│      → std::get<T>(storage).Value()                                        │
│  Commit(D&) → apply( (TryCommit(vals, D), ...), storage )                  │
│      TryCommit: requires{ val.Commit(data); } ? val.Commit(data) : ignore  │
│         ⚠ SFINAE 探测可提交性                                               │
│                                                                            │
│  ValidMappingContextImpl<MappingContext<Ts...>> : true_type                │
│      (特化带同样的 requires)                                                │
│  ValidMappingContext<T> {concept}                                          │
└────────────────────────────────────────────────────────────────────────────┘
```

---

## 细化图 D — Capacity 体系 + 参数匹配

```
┌─ 读写抽象 ─────────────────────────────────────────────────────────────────┐
│  LvalueRef<T> = is_lvalue_reference_v<T>                                   │
│                                                                            │
│  Read<T>  requires HasConstValue<T> ∧ remove_cvref<T> == T                 │
│     Value(S&) → std::as_const(site.ctx).template Value<T>()                │
│     ⚠ requires LvalueRef<decltype(...)> 保护返回类型                        │
│  Write<T> requires HasMutableValue<T> ∧ remove_cvref<T> == T               │
│     Value(S&) → site.ctx.template Value<T>()                               │
│                                                                            │
│  IsRW<T,S> = requires(S& s){ { T::Value(s) } -> LvalueRef; }               │
│  RWRetType<T,S> = decltype(T::Value(declval<S&>()))                        │
│  IsConstRet<T,S> = is_const_v<remove_reference_t<RWRetType<T,S>>>          │
└────────────────────────────────────────────────────────────────────────────┘

┌─ 内置 Capacity 标记 ───────────────────────────────────────────────────────┐
│  V6ParentTag {}                                                            │
│  WV6Parent { Type=V6ParentTag;  Value(S&) → site.cpdV6Parent }             │
│  RV6Parent { Type=V6ParentTag;  Value(S&) → const cpdV6Parent }            │
│  RKeyV7    {                     Value(S&) → site.strV7Key }  // 自身去重  │
│                                                                            │
│  RWTypeImpl<T>            → Type = T                                       │
│  RWTypeImpl<T 有 ::Type>  → Type = remove_cvref_t<T::Type>                 │
│  RWType<T> = RWTypeImpl<T>::Type        // 用于 IsUniqueCaps               │
│  IsConstV<T> = is_const_v<T>            // 声明但当前未使用                 │
└────────────────────────────────────────────────────────────────────────────┘

┌─ 参数 ↔ Capacity 匹配 ─────────────────────────────────────────────────────┐
│  CapArgMatch<Arg,Cap,Site> =                                               │
│       IsRW<Cap,Site>                                                       │
│     ∧ LvalueRef<Arg>                                                       │
│     ∧ same_as<remove_cvref<Arg>, remove_cvref<RWRetType<Cap,Site>>>        │
│     ∧ is_convertible_v<RWRetType<Cap,Site>, Arg>                           │
│           │                                                                │
│           ▼                                                                │
│  CapsArgListMatchImpl<TypeList<Args...>, TypeList<Caps...>, Site>          │
│     requires sizeof...(Args) == sizeof...(Caps)                           │
│     : bool_constant<(CapArgMatch<Args,Caps,Site> && ...)>                  │
│           │                                                                │
│           ▼                                                                │
│  IsUniqueCaps<TypeList<Caps...>> = IsUniqueTypes<RWType<Caps>...>          │
│           │                                                                │
│           ▼                                                                │
│  ArgsCapsMatch<ArgList,CapList,Site> =                                     │
│       IsTypeList<ArgList> ∧ IsTypeList<CapList>                            │
│     ∧ ArgList::TypeSize == CapList::TypeSize                               │
│     ∧ CapsArgListMatchImpl<...>::value                                     │
│     ∧ IsUniqueCaps<CapList>::value        ⚠ 六层间接，编译报错深           │
└────────────────────────────────────────────────────────────────────────────┘

┌─ 函数签名分类 ─────────────────────────────────────────────────────────────┐
│  TransferFunc<F> =                                                         │
│       ProcessFunc<F>                     ⚠ 依赖顺序：先保证 InType 存在     │
│     ∧ ProcessTraits<F>::ArgList::TypeSize > 0                             │
│     ∧ same_as<TypeListFront<ArgList>, NBT_Node&>   ⚠ 依赖顺序：先>0 再Front │
│           │                                                                │
│           ├── TransferCaps<F> = TypeListPopFront<ArgList>                  │
│           └── InjectCaps<F>   = ArgList                                    │
└────────────────────────────────────────────────────────────────────────────┘
```

---

## 细化图 E — ProcessTraits 降级链

```
┌─ ProcessTraits<F>  (三级降级) ─────────────────────────────────────────────┐
│                                                                            │
│  ProcessTraits<F>                                                          │
│    requires requires(F f){ &F::operator(); }                               │
│       : ProcessTraits<decltype(&F::operator())>                            │
│              │   (泛型/非泛型 lambda：成员指针)                            │
│              ▼                                                             │
│  ProcessTraits<R(C::*)(Args...)[const][noexcept]>                          │
│       : ProcessTraits<R(*)(Args...)>                                       │
│              │   (成员指针 → 函数指针)                                     │
│              ▼                                                             │
│  ProcessTraits<R(*)(Args...)[noexcept]>  : ProcessTraits<R(*)(Args...)>    │
│              │   (去 noexcept)                                             │
│              ▼                                                             │
│  ProcessTraits<R(*)(In&, Args...)>        ⚠ 最终落点                       │
│    requires                                                                │
│       (is_void<R> || same_as<R,bool>)                                      │
│     ∧ (same_as<In,NBT_Node> || NBT_Type::IsValidType_V<In>)                │
│     ∧ sizeof...(Args) > 0                                                  │
│     ∧ same_as<LastType_T<Args...>, NBT_Type::Int>                          │
│                                                                            │
│    提供成员:                                                                │
│      InType    = In                                                        │
│      ArgList   = TypeListPopBack<TypeList<Args...>>                        │
│      tag       = TypeToTagSafe_V<In>                                       │
│      IsLegacy  = is_void<R>                                                │
│                                                                            │
│  ProcessFunc<F> = requires { ProcessTraits<F>::InType; }                   │
│      ⚠ 依赖 ArgList/tag/IsLegacy 存在性，但仅检查 InType                   │
└────────────────────────────────────────────────────────────────────────────┘

依赖: L2 LastType_T, TypeListPopBack
	  L1 TypeToTagSafe_V
	  [外] NBT_Type::IsValidType_V, NBT_Type::Int, NBT_Node
```

---

## 细化图 F — Rules

```
┌─ Rules<Context>  requires ValidMappingContext<Context> ────────────────────┐
│  构造/析构 = delete                                                        │
│                                                                            │
│  FuncType    = void(const String&, NBT_Node&, Compound&, Context&, Int)    │
│  FuncPointer = FuncType*                                                   │
│                                                                            │
│  ┌─ Site { Context& ctx; Compound& cpdV6Parent; const String& strV7Key } ─┐│
│  │  ⚠ 所有 Capacity 的 IsRW<Capacity, Site> 校验都基于此                  ││
│  └────────────────────────────────────────────────────────────────────────┘│
│                                                                            │
│  InvokeProcessFunc<Func, Caps...>(..., Front&... front)                    │
│     PT = ProcessTraits<FuncType_T<Func>>                                   │
│     CallFunc(in):                                                          │
│        if PT::IsLegacy: invoke(Func,in,front...,Caps::Value(site)...,ver)  │
│                         return true                                        │
│        else:            return invoke(...)                                 │
│     if PT::tag == ENUM_END: return CallFunc(nodeV7Val)                     │
│     else: return nodeV7Val.GetTag()==PT::tag && CallFunc(Get<InType>())    │
│              ⚠ 短路保护 Get<InType>()                                       │
│                                                                            │
│  CastFunc<from,to>(in, out, ver)                                           │
│     out.Set<TagToType_T<to>>(std::move(in)); return true                   │
│                                                                            │
│  ── 对外规则 ────────────────────────────────────────────────────────────  │
│                                                                            │
│  Into<Dest, Inner>        requires IsDest<Dest,Site>                       │
│     Inner(..., Dest::Value(site), ...)   // 写入重定向，回退仍用 cpdV6Val  │
│                                                                            │
│  RenameMove<NewKey>       requires IsMU8StringArray<NewKey>                │
│     cpdV6Val.Put(strNewKey, move(nodeV7Val))                               │
│                                                                            │
│  RenameCast<NewKey, from, to, OnFail=KeepRenamed>                          │
│     requires from≠to ∧ 均<END ∧ constructible<To, From&&>                  │
│     → RenameTransfer<NewKey, &CastFunc<from,to>, OnFail>                   │
│                                                                            │
│  RenameTransfer<NewKey, Func, OnFail=KeepRenamed, Caps...>                 │
│     requires TransferFunc<Func>                                            │
│            ∧ ArgsCapsMatch<TransferCaps<Func>, Caps..., Site>              │
│            ∧ (!same_as<Capacity, WV6Parent> && ...)  ⚠ 禁写 parent         │
│     body: NBT_Node nodeV6Out;                                              │
│           if InvokeProcessFunc<...>(...,nodeV6Out):                        │
│               Put(strNewKey, move(nodeV6Out))                              │
│           else OnFail::Apply(...)                                          │
│                                                                            │
│  Inject<Func, Caps...>                                                     │
│     requires ArgsCapsMatch<InjectCaps<Func>, Caps..., Site>                │
│            ∧ IsLegacy ∧ tag == ENUM_END        ⚠ 仅 void 且不解包          │
│     (void)InvokeProcessFunc<...>(...)                                      │
│                                                                            │
│  Legacy<FuncPtr>                                                           │
│     FuncPtr = void(*)(const String&, NBT_Node&, Compound&, Int)            │
│     (void)FuncPtr(...)            // 完全绕过 ProcessTraits 体系            │
│                                                                            │
│  IsDest<T,S> = IsRW<T,S> ∧ same_as<RWRetType<T,S>, Compound&>              │
└────────────────────────────────────────────────────────────────────────────┘

依赖清单:
  L1  TagToTypeSafe_T / TypeToTagSafe_V
  L2  IsMU8StringArray / TypeList{PopBack,PopFront,Front} / ArgsCapsMatch
  L3  ValidMappingContext
  L4  ProcessTraits / ProcessFunc
  L5  IsRW / RWRetType / ArgsCapsMatch / TransferFunc / TransferCaps / InjectCaps
  L6  FallbackPolicy
  宏  FuncType_T (MSVC 分支)
  [外] NBT_Type::{TagToType_T,Compound,String,Int}  NBT_Node
```

---

## 跨层依赖速查（谁用了谁）

```
		  L1    L2a   L2b   L3    L4    L5    L6    L7    L8
L1 桥接    -     ·     ·     ·     ·     ·     ·     ·     ·
L2a TL     -     -     ·     ·     ·     ·     ·     ·     ·
L2b 唯一   -     ·     -     ·     ·     ·     ·     ·     ·
L3 Slot    ·     ·     ·     -     ·     ·     ·     ·     ·
L4 PT      ·     ·     ·     ·     -     ·     ·     ·     ·
L5 Cap     ·     ·     ·     ·     ·     -     ·     ·     ·
L6 Fallback·    ·     ·     ·     ·     ·     -     ·     ·
L7 Rules   ·     ·     ·     ·     ·     ·     ·     -     ·
L8 Mapping ·     ·     ·     ·     ·     ·     ·     ·     -

⚠ 实际箭头（被依赖 → 依赖方）:
  L1 ◀── L4(ProcessTraits::tag)
  L1 ◀── L7(Rules::CastFunc / RenameCast)
  L1 ◀── 自由函数(TryRenameMove / TryRenameCast)
  L2a ◀── L4(ArgList = PopBack)
  L2a ◀── L5(TypeSize, Front, PopFront, bool_constant)
  L2a ◀── L3(IsInTypeList, StoragedTypeList)
  L2b ◀── L3(IsUniqueTypes)
  L2b ◀── L5(IsUniqueCaps)
  L2b ◀── L7(IsMU8StringArray)
  L3  ◀── L7(ValidMappingContext)
  L4  ◀── L5(TransferFunc 先 ProcessFunc)
  L5  ◀── L7(ArgsCapsMatch / TransferCaps / InjectCaps / IsRW / RWRetType)
  L6  ◀── L7(FallbackPolicy)
  L7  ◀── L8(mapTagProcessing 里存 FuncPointer)
```

---

## 关键依赖路径 Top 6（读代码时最常撞上的）

```
①  TransferFunc<F>
		┄▶ ProcessFunc<F> ┄▶ ProcessTraits<F>::InType
		┄▶ ProcessTraits<F>::ArgList ┄▶ TypeListPopBack ┄▶ conditional_t 折叠
		┄▶ TypeListFront<ArgList>   ┄▶ FrontImpl 模式匹配
		┄▶ NBT_Node& (same_as)
	 ⚠ 约束顺序不可换

②  ArgsCapsMatch<ArgList, Caps..., Site>
		┄▶ IsTypeList ×2 ┄▶ IsTypeListImpl
		┄▶ CapsArgListMatchImpl ┄▶ CapArgMatch ┄▶ IsRW / RWRetType
		┄▶ IsUniqueCaps ┄▶ IsUniqueTypes ┄▶ UniqueChecker ┄▶ Indexed 歧义

③  RenameTransfer 的 requires 链
		┄▶ TransferFunc<Func>          (见 ①)
		┄▶ ArgsCapsMatch<TransferCaps<Func>, Capacity..., Site>  (见 ②)
		┄▶ !same_as<Capacity, WV6Parent> 逐个展开

④  InvokeProcessFunc 运行期路径
		┄▶ ProcessTraits<Func> ┄▶ IsLegacy / tag / InType
		┄▶ Capacity::Value(site)  ┄▶ Site ┄▶ ctx / cpdV6Parent / strV7Key
		┄▶ std::invoke(Func, in, front..., caps..., iMcVer)
	 ⚠ 参数顺序 = 函数签名顺序，一处不符 requires 全崩

⑤  MappingContext::Commit
		┄▶ std::apply ┄▶ TryCommit ┄▶ requires{ val.Commit(data); }
		┄▶ ContextSlot::Commit ┄▶ std::invoke(Func, data, value)
		┄▶ CompoundCommit::operator() ┄▶ RAWARR2STR ┄▶ NBT_Type::String::View

⑥  String2Int  ⚠ 独立且唯一缺 inline
		┄▶ GetCharTypeView → basic_string_view<char>
		┄▶ std::from_chars(const char*, const char*, Int&)   ✓ 类型匹配
		┄▶ std::errc（缺 <system_error>）
```

---

## 一句总结图

```
外部 NBT
   │
   ▼
类型桥接 (TagToTypeSafe / TypeToTagSafe / NoneValue)
   │
   ├──▶ 元编程基座 (TypeList, IsUniqueTypes, IsMU8StringArray)
   │        │
   │        └──▶ Slot/Context (MappingContext, ContextSlot)
   │                 │
   ▼                 ▼
ProcessTraits ──▶ Capacity 匹配 (ArgsCapsMatch / TransferFunc) ──▶ Fallback
   │                                                            │
   └──────────────────┬─────────────────────────────────────────┘
					  ▼
				  Rules<Context>  ⚠ 全部约束在此汇聚
					  │
					  ▼
			  TagMappingImpl / TagMapping
```
*/
