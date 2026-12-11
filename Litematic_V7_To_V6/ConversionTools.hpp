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
#include <stddef.h>

#include <nbt_cpp/NBT_Node.hpp>
#include <util/MyAssert.hpp>
//#define TL_TEST
#include <util/TypeList.hpp>

template<typename T>
using Bare_T = std::remove_cvref_t<T>;

template<typename T>
concept IsBare = std::same_as<Bare_T<T>, T>;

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
		if constexpr (!IsNoneValue<DV>)
		{
			using Type_T = TagToTypeSafe_T<tagType>;//NBT_TAG::ENUM_END -> NBT_NODE
			if constexpr (std::same_as<Bare_T<DV>, Type_T>)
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
		if constexpr (!IsNoneValue<DV>)
		{
			if constexpr (std::same_as<Bare_T<DV>, Target_T>)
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

template<NBT_TAG tagType = NBT_TAG::ENUM_END, IsNBTKeyString SS, IsNBTKeyString ST, typename F>
requires
(
	(
		tagType == NBT_TAG::ENUM_END &&
		std::same_as<std::invoke_result_t<F, NBT_Node &, NBT_Node &>, bool>//invoke_result_t失败良定义：原子约束满足性检查时，如果替换导致立即上下文中的类型或表达式无效，则约束不满足。
	) ||
	(
		tagType < NBT_TAG::ENUM_END &&//短路求值保护NBT_Type::TagToType_T<tagType>中的requires，否则硬错误
		std::same_as<std::invoke_result_t<F, NBT_Type::TagToType_T<tagType> &, NBT_Node &>, bool>//invoke_result_t失败良定义：原子约束满足性检查时，如果替换导致立即上下文中的类型或表达式无效，则约束不满足。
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

		if constexpr (!IsNoneValue<F>)
		{
			std::invoke(std::forward<F>(f), mapTagProcessing, in, out, ctx, iMcVer);//在提交之前执行
		}

		ctx.Commit(out);//槽位的产物提交
	}
};
}//---------------- Impl ----------------//

template<typename V, typename Ctx>
class TagMapping : public Impl::TagMappingImpl<std::unordered_map<NBT_Type::String, V>, Ctx, NBT_Type::Compound, NBT_Type::Compound>
{
	using Base = Impl::TagMappingImpl<std::unordered_map<NBT_Type::String, V>, Ctx, NBT_Type::Compound, NBT_Type::Compound>;
	using Base::Base;//继承基类构造
};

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
	requires(!IsNoneValue<decltype(Func)>)
	void Commit(D &data)
	{
		std::invoke(Func, data, value);
	}
};

static_assert(HasConstValue<ContextSlot<const NBT_Type::Compound, CompoundCommit<MU8RAW("test")>{}>>);
static_assert(HasConstValue<ContextSlot<NBT_Type::Compound, CompoundCommit<MU8RAW("test")>{}>>);

static_assert(!HasMutableValue<ContextSlot<const NBT_Type::Compound, CompoundCommit<MU8RAW("test")>{}>>);
static_assert(HasMutableValue<ContextSlot<NBT_Type::Compound, CompoundCommit<MU8RAW("test")>{}>>);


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
	requires(std::is_constructible_v<StorageType, Args&&...> && (!IsStorageSlotType<Bare_T<Args>> && ...))
	explicit MappingContext(Args&&... args)//万能无损转发构造
		: storage(std::forward<Args>(args)...)
	{}

	MappingContext(typename Types::Storage... args)//从包装器原始值直接构造，引用无损转发，裸值转为右值
		: storage(Types{ std::forward<typename Types::Storage>(args) }...)
	{}

	MappingContext(const Types&... args)//直接从包装器构造
		: storage(args...)
	{}

	MappingContext(Types&&... args)//直接从包装器构造
		: storage(std::move(args)...)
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


template<typename F>
struct ProcessTraits;

template<typename F>
requires(requires(F f) { &F::operator(); })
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
	(std::is_void_v<R> || std::same_as<R, bool>) &&
	(std::same_as<In, NBT_Node> || NBT_Type::IsValidType_V<In>) &&
	(sizeof...(Args) > 0 && std::same_as<Bare_T<TL::Back<TypeList<Args...>>>, NBT_Type::Int>)//至少有一个，也就是末尾Int
)
struct ProcessTraits<R(*)(In &tagIn, Args...)>//普通函数指针
{
	using InType = In;
	using ArgList = TL::PopBack<TypeList<Args...>>;//去除末尾Int
	static constexpr NBT_TAG tag = TypeToTagSafe_V<In>;
	static constexpr bool IsLegacy = std::is_void_v<R>;

	static constexpr bool IsNoexcept = false;
	static constexpr bool IsLambda = false;
	static constexpr bool IsMemberFunc = false;
	static constexpr bool IsConstMember = false;
};

}//---------------- Impl ----------------//

template <typename T>
using ProcessTraits = Impl::ProcessTraits<T>;

template <typename T>
concept ValidMappingContext = Impl::ValidMappingContextImpl<T>::value;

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

template<typename F>
concept ProcessFunc = requires { typename ProcessTraits<F>::InType; };

template<typename T>
struct RWTypeImpl
{
	using Type = T;
};

template<typename T>
requires(requires { typename T::Type; })
struct RWTypeImpl<T>
{
	using Type = Bare_T<typename T::Type>;
};

template<typename T>
using RWType = typename RWTypeImpl<T>::Type;

template<typename T>
concept IsConstV = std::is_const_v<T>;

namespace Impl
{
template<typename Arg, typename Cap, typename Site>
concept CapArgMatch =
IsRW<Cap, Site> && IsLvalueRef<Arg> &&
std::same_as<Bare_T<Arg>, Bare_T<RWRetType<Cap, Site>>> &&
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
concept IsUniqueCaps = TL::IsTypeList<T> && TL::IsUniqueTypes<TL::Transform<RWType, T>>;
}//---------------- Impl ----------------//

template<typename ArgList, typename CapList, typename Site>
concept ArgsCapsMatch =
TL::IsTypeList<ArgList> && TL::IsTypeList<CapList> &&
ArgList::TypeSize == CapList::TypeSize &&
Impl::CapsArgListMatchImpl<ArgList, CapList, Site>::value &&
Impl::IsUniqueCaps<CapList>;

//Transfer首个其余参数必须是NBT_Node&，去掉后才是Caps
template<typename F>
concept TransferFunc = ProcessFunc<F> &&
ProcessTraits<F>::ArgList::TypeSize > 0 &&
std::same_as<TL::Front<typename ProcessTraits<F>::ArgList>, NBT_Node &>;

template<TransferFunc F>
using TransferCaps = TL::PopFront<typename ProcessTraits<F>::ArgList>;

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

struct RKeyV7//默认使用自身去重
{
	template<typename S>
	static const NBT_Type::String &Value(S &site)
	{
		return site.strV7Key;
	}
};

struct RRunner
{
	template<typename S>
	static const auto &Value(S &site)
	{
		return std::as_const(site.GetRunner());
	}
};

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

		Runner &GetRunner(void)
		{
			return *this;
		}

		Context &GetContext(void)
		{
			return ctx;
		}
	};

	template<auto Func, IsRW<Site>... Capacity, typename... Front>
	static bool InvokeProcessFunc(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer, Front&... front)
	{
		using PT = ProcessTraits<FuncType_T<Func>>;

		Site site{ strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer };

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
	template<IsDest<Site> Dest, FuncPointer Inner>
	requires(Inner != nullptr)
	static void Into(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)
	{
		Site site{ strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer };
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
		(!std::same_as<Capacity, WV6Parent> && ...) &&//禁止写入parent，使用Capacity或注入，而不是Transfer
		TransferFunc<FuncType_T<Func>> && ArgsCapsMatch<TransferCaps<FuncType_T<Func>>, TypeList<Capacity...>, Site>
	)
	static void RenameTransfer(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)//void/bool Func(NBT_Type_Any V7Val, NBT_Node V6Out, CapStorage..., NBT_Int McVer)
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
	static void Inject(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)//void Func(NBT_Type_Any V7Val, CapStorage..., NBT_Int McVer)
	{
		(void)InvokeProcessFunc<Func, Capacity...>(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer);
	}

	template<void(*Func)(const NBT_Type::String &strV7TagKey, NBT_Node &nodeV7TagVal, NBT_Type::Compound &cpdV6TagData, const NBT_Type::Int iV7McDataVersion)>
	static void Legacy(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)//void Func(NBT_Str V7Key, NBT_Node V7Val, NBT_Cpd V6Val, NBT_Int McVer)
	{
		(void)Func(strV7Key, nodeV7Val, cpdV6Val, iMcVer);
	}

	template<FuncPointer... FuncList>
	requires(sizeof...(FuncList) > 0)
	static void Sequence(const NBT_Type::String &strV7Key, NBT_Node &nodeV7Val, NBT_Type::Compound &cpdV6Val, Context &ctx, const NBT_Type::Int iMcVer)//void Func(NBT_Str V7Key, NBT_Node V7Val, NBT_Cpd V6Val, Context ctx, NBT_Int McVer)...
	{
		((void)FuncList(strV7Key, nodeV7Val, cpdV6Val, ctx, iMcVer), ...);//顺序执行
	}
};

/*0
//----------------映射系统整体执行流程----------------//
输入 Compound
	│
	▼
TagMapping::DoMapping()
	│
	├── Key 未注册 ───────────────> 原样移动到输出 ────────────────┐
	│                                                            │
	└── Key 已注册                                                │
		   │                                                     │
		   ▼                                                     │
	   Rules API                                                 │
		   │                                                     │
		   ├── MappingContext 规则                               │
		   │       │                                             │
		   │       ├── RenameMove ────────┐                      │
		   │       ├── RenameCast ────────┤                      │
		   │       ├── RenameTransfer ────┤                      │
		   │       └── Inject ────────────┤                      │
		   │                              │                      │
		   │                              ▼                      │
		   │                        MappingContext               │
		   │                              │                      │
		   │                              ▼                      │
		   │                         ContextSlot                 │
		   │                              │                      │
		   │                              ▼                      │
		   │                      处理数据 / 更新状态 ────────────┤
		   │                                                     │
		   └── 直通规则                                           │
				  │                                              │
				  ├── Legacy ────────────────────────────────────┤
				  │                                              │
				  └── Sequence ──────────────────────────────────┤
																 │
																 ▼
														     提交前回调
																 │
																 ▼
														Context::Commit(out)
																 │
																 ▼
														  最终输出 Compound
*/

/*1
//----------------Rules 规则系统与规则类型----------------//
Rules<Context>
	│
	├── 定义统一规则函数签名
	│       │
	│       ├── strV7Key
	│       ├── nodeV7Val
	│       ├── cpdV6Val
	│       ├── Context&
	│       └── iMcVer
	│
	├── 创建 Site
	│       │
	│       ├── ctx
	│       ├── cpdV6Parent
	│       └── strV7Key
	│
	└── 执行具体规则
			│
			├── RenameMove
			│       └── 不需要 Context
			│
			├── RenameCast
			│       └── 使用内部 CastFunc
			│
			├── RenameTransfer
			│       │
			│       └── InvokeProcessFunc
			│               │
			│               ├── 原始 NBT 数据
			│               ├── Context 参数注入
			│               └── 输出 NBT_Node
			│
			├── Inject
			│       │
			│       └── InvokeProcessFunc
			│               │
			│               ├── 原始 NBT 数据
			│               └── Context 参数注入
			│
			├── Into
			│     └── 重定向目标 Compound
			│
            ├── Legacy
            │     └── 适配旧版处理函数
            │
            └── Sequence<Func...>
                    │
                    └── 顺序直接调用 Func...
*/

/*2
//----------------规则函数参数注入流程----------------//
Rules<Context>
	│
	├── RenameTransfer<Func, Capacity...>
	│				│
	│				▼
	│		ProcessTraits<Func>
	│				│
	│				▼
	│		   TransferCaps
	│				│
	│				├── 第一个参数：NBT_Node&
	│				│
	│				└── 后续参数：Capacity...
	│							│
	│							▼
	│					  ArgsCapsMatch
	│							│
	│							▼
	│					InvokeProcessFunc
	│							│
	│							▼
	│						  Site
	│							│
	│							▼
	│				  Capacity::Value(site)...
	│							│
	│							▼
	│						调用 Func
	│
	│
	└── Inject<Func, Capacity...>
					│
					▼
			ProcessTraits<Func>
					│
					▼
				InjectCaps
					│
					▼
			  ArgsCapsMatch
					│
					▼
			InvokeProcessFunc
					│
					▼
				  Site
					│
					▼
		  Capacity::Value(site)...
					│
					▼
				调用 Func
*/

/*3
//----------------规则参数访问接口----------------//
Read<T>
	│
	└── site.ctx.Value<T>()
			│
			└── const T&

Write<T>
	│
	└── site.ctx.Value<T>()
			│
			└── T&


RV6Parent
	│
	└── site.cpdV6Parent
			│
			└── const Compound&

WV6Parent
	│
	└── site.cpdV6Parent
			│
			└── Compound&

RKeyV7
	│
	└── site.strV7Key
			│
			└── const String&
*/

/*4
//----------------MappingContext 与 ContextSlot 结构----------------//
MappingContext<Slot1, Slot2, Slot3...>
	│
	▼
StorageType = std::tuple<Slot1, Slot2, Slot3...>
	│
	├── ContextSlot<T1, Func1>
	│       │
	│       ├── value
	│       │     └── 实际存储的数据
	│       │
	│       ├── Value()
	│       │     └── 读写访问（取决于 const）
	│       │
	│       └── Commit(data)
	│             └── 可选提交函数
	│
	├── ContextSlot<T2, Func2>
	│       │
	│       ├── value
	│       ├── Value()
	│       └── Commit(data)
	│
	├── ContextSlot<T3, Func3>
	│		│
	│		├── value
	│		├── Value()
	│		└── Commit(data)
	│
	├── Value<T>()
	│      └── 按类型获取对应 ContextSlot 的 Value()
	│
	├── Storage()
	│      └── 获取底层 tuple
	│
	└── Commit(data)
		   │
		   ├── 遍历 Slot1
		   ├── 遍历 Slot2
		   ├── 遍历 Slot3
		   │
		   ▼
	   分别检查是否存在 Commit(data)
		   │
		   ├── 存在 → 执行
		   └── 不存在 → 忽略
*/

/*5
//----------------ContextSlot 提交机制----------------//
ContextSlot<T, Func>
	   │
	   ├── Func = NoneValue
	   │       └── 不执行提交
	   │
	   └── Func = 自定义提交函数
			   │
			   ▼
		   Func(data, value)
*/

/*6
//----------------规则参数访问范围与数据来源----------------//
规则参数访问范围
	│
	├── MappingContext
	│       │
	│       ├── Read<T>
	│       │       └── 只读访问 ContextSlot<T>
	│       │
	│       └── Write<T>
	│               └── 可读写访问 ContextSlot<T>
	│
	└── Site
			│
			├── RV6Parent
			│       └── 只读访问 V6 父级 Compound
			│
			├── WV6Parent
			│       └── 可读写访问 V6 父级 Compound
			│
			└── RKeyV7
					└── 只读访问当前 V7 Key
*/


/*7
//----------------Capacity 参数约束----------------//
Capacity...
	│
	▼
ArgsCapsMatch
	│
	├── 参数数量一致
	│
	├── 参数类型匹配
	│
	├── 必须返回左值引用
	│
	└── 对应的 RWType 不能重复
*/

/*8
//----------------映射系统整体架构关系----------------//
					 映射系统
						│
		  ┌─────────────┴─────────────┐
		  │                           │
		  ▼                           ▼
	 TagMapping                    Context
		  │                           │
		  ▼                           ▼
	 DoMapping()                MappingContext
		  │                           │
   ┌──────┴──────┐                    ▼
   │             │              ContextSlot...
   ▼             ▼                    │
Key 未注册    Key 已注册               ├── Value()
   │             │                    │
   ▼             ▼                    └── Commit()
原样移动    Rules<Context>
				 │
    ┌────────────┼───────────────┬──────────────┬──────────────┐
    │            │               │              │              │
    ▼            ▼               ▼              ▼              ▼
RenameMove   RenameCast    RenameTransfer    Inject         Legacy
    │            │               │              │              │
    │            ▼               │              │              ▼
    │    RenameTransfer ◄────────┘              │			Sequence
    │            │                              │		   (带ctx直通)
    │            └──────────────┬───────────────┘			   │
    │                           ▼							   │
    │					InvokeProcessFunc					   │
    │                           │							   │
    │                           ▼							   │
    │						  Site							   │
    │                           │							   │
    │                           ▼							   │
    │					Capacity 参数注入					   │ 
    │                           │							   │
    │                           ▼							   │
    │                   数据处理 / 状态修改					   │ 
    │                           │							   │
    │                           ▼							   │
	│				   成功:Put / 失败:OnFail				   │
	└───────────────────────────┬──────────────────────────────┘
								│
								▼
							DoMapping
								│
								▼
							Commit(out)
								│
								▼
							 最终输出
*/
