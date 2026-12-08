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
#include <array>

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
	tagSourceType < NBT_TAG::ENUM_END &&
	tagTargetType < NBT_TAG::ENUM_END &&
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
	(std::is_void_v<R> || std::is_same_v<R, bool>) &&
	(std::is_same_v<In, NBT_Node> || NBT_Type::IsValidType_V<In>) &&
	(sizeof...(Args) > 0 && std::is_same_v<LastType_T<Args...>, NBT_Type::Int>)//至少有一个，也就是末尾Int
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
requires(std::is_same_v<std::remove_cvref_t<T>, T>)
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
requires(std::is_same_v<std::remove_cvref_t<T>, T>)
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
std::is_same_v<std::remove_cvref_t<Arg>, std::remove_cvref_t<RWRetType<Cap, Site>>> &&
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
std::is_same_v<TypeListFront<typename ProcessTraits<F>::ArgList>, NBT_Node &>;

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
