#pragma once
#include <cstddef>
#include <type_traits>
#include <utility>
#include <concepts>

template<typename... Ts>
struct TypeList
{
	static constexpr size_t TypeSize = sizeof...(Ts);

	template<typename... A, typename... B>
	friend TypeList<A..., B...> operator+(TypeList<A...>, TypeList<B...>);
};

namespace TL
{

namespace Impl
{
template<typename U, typename T>
struct TypeListContains;

template<typename U, typename... Ts>
struct TypeListContains<U, TypeList<Ts...>>
	: public std::bool_constant<(std::same_as<U, Ts> || ...)>
{};


template<typename T>
struct IsTypeList : public std::false_type
{};

template<typename... Ts>
struct IsTypeList<TypeList<Ts...>> : public std::true_type
{};


template<typename T, typename... Ts>
std::type_identity<T> TypeListFrontImpl(TypeList<T, Ts...>);

template<typename... Ts>
requires(sizeof...(Ts) > 0)
auto TypeListFront(TypeList<Ts...>) -> decltype(TypeListFrontImpl(TypeList<Ts...>{}));

template<typename... Ts>
requires(sizeof...(Ts) > 0)
auto TypeListBack(TypeList<Ts...>) -> decltype((std::type_identity<Ts>{}, ...));

template<typename... Ts, size_t... I>
auto TypeListPopBack(TypeList<Ts...>, std::index_sequence<I...>)
-> decltype((TypeList<>{} + ... + std::conditional_t<(I + 1 < sizeof...(Ts)), TypeList<Ts>, TypeList<>>{}));

template<typename... Ts>
requires(sizeof...(Ts) > 1)
auto TypeListPopBack(TypeList<Ts...> l) -> decltype(TypeListPopBack(l, std::index_sequence_for<Ts...>{}));

template<typename... Ts>
requires(sizeof...(Ts) == 0 || sizeof...(Ts) == 1)
auto TypeListPopBack(TypeList<Ts...>) -> decltype(TypeList<>{});

template<typename = void>
TypeList<> TypeListPopFront(TypeList<>);

template<typename T, typename... Ts>
TypeList<Ts...> TypeListPopFront(TypeList<T, Ts...>);

template<size_t At, typename... Ts, size_t... I>
auto TypeListAt(TypeList<Ts...>, std::index_sequence<I...>)
-> decltype(TypeListFront(decltype((TypeList<>{} + ... + std::conditional_t<(I == At), TypeList<Ts>, TypeList<>>{})){}));

template<size_t At, typename... Ts>
requires(sizeof...(Ts) > 0 && At < sizeof...(Ts))
auto TypeListAt(TypeList<Ts...> l) -> decltype(TypeListAt<At>(l, std::index_sequence_for<Ts...>{}));


template<size_t At, typename... Ts, size_t... I>
auto TypeListRemove(TypeList<Ts...>, std::index_sequence<I...>)
-> decltype((TypeList<>{} + ... + std::conditional_t<(I == At), TypeList<>, TypeList<Ts>>{}));

template<size_t At, typename... Ts>
requires(sizeof...(Ts) > 0 && At < sizeof...(Ts))
auto TypeListRemove(TypeList<Ts...> l) -> decltype(TypeListRemove<At>(l, std::index_sequence_for<Ts...>{}));


template<size_t B, size_t E, typename... Ts, std::size_t... I>
auto TypeListSlice(TypeList<Ts...>, std::index_sequence<I...>)
-> decltype((TypeList<>{} + ... + std::conditional_t<(I >= B) && (I < E), TypeList<Ts>, TypeList<>>{}));

template<size_t B, size_t E, typename... Ts>
requires(B <= E && E <= sizeof...(Ts))
auto TypeListSlice(TypeList<Ts...> l) -> decltype(TypeListSlice<B, E>(l, std::make_index_sequence<sizeof...(Ts)>{}));

template<size_t B, size_t E, typename... Ts, std::size_t... I>
auto TypeListErase(TypeList<Ts...>, std::index_sequence<I...>)
-> decltype((TypeList<>{} + ... + std::conditional_t<(I >= B) && (I < E), TypeList<>, TypeList<Ts>>{}));

template<size_t B, size_t E, typename... Ts>
requires(B <= E && E <= sizeof...(Ts))
auto TypeListErase(TypeList<Ts...> l) -> decltype(TypeListErase<B, E>(l, std::make_index_sequence<sizeof...(Ts)>{}));

static inline constexpr size_t NoFoundIndex = (size_t)-1;

template<typename U, typename T>
struct TypeListIndexOf;

template<typename U, typename... Ts>
struct TypeListIndexOf<U, TypeList<Ts...>>
{
	static inline constexpr size_t value = 
	[]
	{
		size_t index = 0;
		bool bFound = ((std::same_as<Ts, U> ? true : (++index, false)) || ...);
		return bFound ? index : NoFoundIndex;
	}();
};

template<typename U, typename T>
struct TypeListCount;

template<typename U, typename... Ts>
struct TypeListCount<U, TypeList<Ts...>>
{
	static inline constexpr size_t value =
		(size_t{ 0 } + ... + (std::same_as<U, Ts> ? size_t{ 1 } : size_t{ 0 }));
};


template<template<typename> typename F, typename T>
struct TypeListTransform;

template<template<typename> typename F, typename... Ts>
struct TypeListTransform<F, TypeList<Ts...>>
{
	using type = TypeList<F<Ts>...>;
};

template<template<typename> typename P, typename T>
struct TypeListAllOf;

template<template<typename> typename P, typename... Ts>
struct TypeListAllOf<P, TypeList<Ts...>>
	: public std::bool_constant<(P<Ts>::value && ...)>
{};

template<template<typename> typename P, typename T>
struct TypeListAnyOf;

template<template<typename> typename P, typename... Ts>
struct TypeListAnyOf<P, TypeList<Ts...>>
	: public std::bool_constant<(P<Ts>::value || ...)>
{};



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

template<typename T>
struct TypeListIsAllUniqueTypes;

template<typename... Ts>
struct TypeListIsAllUniqueTypes<TypeList<Ts...>>
	: public std::bool_constant<(std::is_convertible_v<UniqueChecker<Ts...> *, TypeBase<Ts> *> && ...)>
{};

template<template<typename...> typename F, typename T>
struct TypeListApply;

template<template<typename...> typename F, typename... Ts>
struct TypeListApply<F, TypeList<Ts...>>
{
	using type = F<Ts...>;
};


template<typename T, size_t... I>
auto TypeListRepeat(std::index_sequence<I...>) -> decltype(TypeList<std::conditional_t<((void)I, true), T, T>...>{});

template<template<typename> typename P, typename... Ts>
auto TypeListFilter(TypeList<Ts...>)
-> decltype((TypeList<>{} + ... + std::conditional_t<P<Ts>::value, TypeList<Ts>, TypeList<>>{}));



template<size_t L, size_t R, typename LT, typename RT, typename... Ts, size_t... I>
auto TypeListSwapImpl(TypeList<Ts...>, std::index_sequence<I...>)
-> decltype((TypeList<>{} + ... + TypeList<std::conditional_t<(I != L && I != R), Ts, std::conditional_t<(I == L), RT, LT>>>{}));

template<size_t L, size_t R, typename T>
struct TypeListSwap;

template<size_t L, size_t R, typename... Ts>
requires(L < sizeof...(Ts) && R < sizeof...(Ts))
struct TypeListSwap<L, R, TypeList<Ts...>>
{
	using type = decltype(TypeListSwapImpl<L, R, typename decltype(TypeListAt<L>(TypeList<Ts...>{}))::type, typename decltype(TypeListAt<R>(TypeList<Ts...>{}))::type >(TypeList<Ts...>{}, std::index_sequence_for<Ts...>{}));
};


template<std::size_t At, typename... Us, typename... Ts, std::size_t... I>
auto TypeListInsert(TypeList<Us...>, TypeList<Ts...>, std::index_sequence<I...>)
-> decltype((TypeList<>{} + ... + std::conditional_t<(I == At), TypeList<Us..., Ts>, TypeList<Ts>>{}) + std::conditional_t<(At == sizeof...(Ts)), TypeList<Us...>, TypeList<>>{});

template<std::size_t At, typename U, typename... Ts>
auto TypeListInsert(std::type_identity<U>, TypeList<Ts...>) -> decltype(TypeListInsert<At>(TypeList<U>{}, TypeList<Ts...>{}, std::index_sequence_for<Ts...>{}));

template<std::size_t At, typename... Us, typename... Ts>
auto TypeListInsert(TypeList<Us...>, TypeList<Ts...>) -> decltype(TypeListInsert<At>(TypeList<Us...>{}, TypeList<Ts...>{}, std::index_sequence_for<Ts...>{}));


template<size_t I, typename T>
struct RevLeaf
{};

template<typename Seq, typename... Ts>
struct RevMap;

template<size_t... I, typename... Ts>
struct RevMap<std::index_sequence<I...>, Ts...>
	: RevLeaf<sizeof...(Ts) - 1 - I, Ts>...
{};

template<size_t I, typename T>
std::type_identity<T> RevGet(const RevLeaf<I, T> *);

template<typename... Ts, size_t... I>
auto TypeListReverse(TypeList<Ts...>, std::index_sequence<I...>)
-> TypeList<typename decltype(RevGet<I>((RevMap<std::index_sequence<I...>, Ts...> *)nullptr))::type...>;

template<typename... Ts>
auto TypeListReverse(TypeList<Ts...> l) -> decltype(TypeListReverse(l, std::index_sequence_for<Ts...>{}));

}//---------------- Impl ----------------//

template<typename T>
concept IsTypeList = Impl::IsTypeList<T>::value;


template<IsTypeList LT, IsTypeList RT>
using Merge = decltype(LT{} + RT{});

template<IsTypeList... Ls>
using Concat = decltype((TypeList<>{} + ... + Ls{}));

template<IsTypeList T>
using PopFront = decltype(Impl::TypeListPopFront(T{}));

template<IsTypeList T>
using PopBack = decltype(Impl::TypeListPopBack(T{}));

template<IsTypeList T>
requires(T::TypeSize > 0)
using Back = typename decltype(Impl::TypeListBack(T{}))::type;

template<IsTypeList T>
requires(T::TypeSize > 0)
using Front = typename decltype(Impl::TypeListFront(T{}))::type;

template<size_t I, IsTypeList T>
requires(T::TypeSize > 0 && I < T::TypeSize)
using At = typename decltype(Impl::TypeListAt<I>(T{}))::type;

template<typename U, IsTypeList T>
static inline constexpr bool Contains = Impl::TypeListContains<U, T>::value;

template<IsTypeList T>
static inline constexpr bool IsEmpty = T::TypeSize == 0;

template<IsTypeList T>
static inline constexpr bool IsSingle = T::TypeSize == 1;

template<typename U, IsTypeList T>
using PushFront = decltype(TypeList<U>{} + T{});

template<typename U, IsTypeList T>
using PushBack = decltype(T{} + TypeList<U>{});

template<typename U, IsTypeList T>
static inline constexpr size_t IndexOf = Impl::TypeListIndexOf<U, T>::value;

static inline constexpr size_t NoFoundIndex = Impl::NoFoundIndex;

template<typename U, IsTypeList T>
static inline constexpr size_t Count = Impl::TypeListCount<U, T>::value;

template<template<typename> typename F, IsTypeList T>
using Transform = typename Impl::TypeListTransform<F, T>::type;

template<size_t I, IsTypeList T>
requires(T::TypeSize > 0 && I < T::TypeSize)
using Remove = decltype(Impl::TypeListRemove<I>(T{}));

template<template<typename> typename P, IsTypeList T>
static inline constexpr bool AllOf = Impl::TypeListAllOf<P, T>::value;

template<template<typename> typename P, IsTypeList T>
static inline constexpr bool AnyOf = Impl::TypeListAnyOf<P, T>::value;

template<IsTypeList T>
static inline constexpr bool IsUniqueTypes = Impl::TypeListIsAllUniqueTypes<T>::value;

template<template<typename...> typename F, IsTypeList T>
using Apply = typename Impl::TypeListApply<F, T>::type;

template<typename T, size_t N>
using Repeat = decltype(Impl::TypeListRepeat<T>(std::make_index_sequence<N>{}));

template<size_t Beg,size_t End, IsTypeList T>
requires(Beg <= End && End <= T::TypeSize)
using Slice = decltype(Impl::TypeListSlice<Beg, End>(T{}));

template<size_t Beg, size_t End, IsTypeList T>
requires(Beg <= End && End <= T::TypeSize)
using Erase = decltype(Impl::TypeListErase<Beg, End>(T{}));

template<template<typename> typename P, IsTypeList T>
using Filter = decltype(Impl::TypeListFilter<P>(T{}));

template<size_t Left, size_t Right, IsTypeList T>
requires(Left < T::TypeSize && Right < T::TypeSize)
using Swap = Impl::TypeListSwap<Left, Right, T>::type;


template<std::size_t I, typename U, IsTypeList T>
requires(I <= T::TypeSize)
using InsertOnce = decltype(Impl::TypeListInsert<I>(std::type_identity<U>{}, T{}));

template<std::size_t I, IsTypeList U, IsTypeList T>
requires(I <= T::TypeSize)
using InsertMany = decltype(Impl::TypeListInsert<I>(U{}, T{}));

template<IsTypeList T>
using Reverse = decltype(Impl::TypeListReverse(T{}));

}

#ifdef TL_TEST
#include <tuple>

namespace TypeListTest
{
using std::same_as;

using E = TypeList<>;
using L1 = TypeList<int>;
using L3 = TypeList<int, char, double>;
using Dup = TypeList<int, char, int, double>;

// 约束探测：用来确认越界/非法参数会被 requires 拦住，而不是硬错误
template<typename T>                   concept HasFront = requires { typename TL::Front<T>; };
template<typename T>                   concept HasBack = requires { typename TL::Back<T>; };
template<size_t I, typename T>         concept HasAt = requires { typename TL::At<I, T>; };
template<size_t I, typename T>         concept HasRemove = requires { typename TL::Remove<I, T>; };
template<size_t B, size_t E_, typename T> concept HasSlice = requires { typename TL::Slice<B, E_, T>; };
template<size_t B, size_t E_, typename T> concept HasErase = requires { typename TL::Erase<B, E_, T>; };
template<size_t L, size_t R, typename T>  concept HasSwap = requires { typename TL::Swap<L, R, T>; };
template<size_t I, typename U, typename T> concept HasInsertOnce = requires { typename TL::InsertOnce<I, U, T>; };

// ---------- IsTypeList / TypeSize ----------
static_assert(TL::IsTypeList<E> &&TL::IsTypeList<L3>);
static_assert(!TL::IsTypeList<int> && !TL::IsTypeList<std::tuple<int>>);
static_assert(E::TypeSize == 0 && L3::TypeSize == 3);

// ---------- Merge / Concat ----------
static_assert(same_as<TL::Merge<E, E>, E>);
static_assert(same_as<TL::Merge<L1, L3>, TypeList<int, int, char, double>>);
static_assert(same_as<TL::Concat<>, E>);
static_assert(same_as<TL::Concat<L1>, L1>);
static_assert(same_as<TL::Concat<L1, E, L3, L1>, TypeList<int, int, char, double, int>>);

// ---------- PopFront / PopBack ----------
static_assert(same_as<TL::PopFront<E>, E>);
static_assert(same_as<TL::PopFront<L1>, E>);
static_assert(same_as<TL::PopFront<L3>, TypeList<char, double>>);
static_assert(same_as<TL::PopBack<E>, E>);
static_assert(same_as<TL::PopBack<L1>, E>);
static_assert(same_as<TL::PopBack<L3>, TypeList<int, char>>);
static_assert(same_as<TL::PopBack<Dup>, TypeList<int, char, int>>);

// ---------- Front / Back ----------
static_assert(same_as<TL::Front<L1>, int> &&same_as<TL::Back<L1>, int>);
static_assert(same_as<TL::Front<L3>, int> &&same_as<TL::Back<L3>, double>);
static_assert(!HasFront<E> && !HasBack<E>);

// ---------- At ----------
static_assert(same_as<TL::At<0, L3>, int>);
static_assert(same_as<TL::At<1, L3>, char>);
static_assert(same_as<TL::At<2, L3>, double>);
static_assert(same_as<TL::At<2, Dup>, int>);
static_assert(!HasAt<3, L3> && !HasAt<0, E>);

// ---------- Contains / IsEmpty / IsSingle ----------
static_assert(TL::Contains<char, L3> && !TL::Contains<float, L3> && !TL::Contains<int, E>);
static_assert(TL::IsEmpty<E> && !TL::IsEmpty<L1>);
static_assert(TL::IsSingle<L1> && !TL::IsSingle<E> && !TL::IsSingle<L3>);

// ---------- PushFront / PushBack ----------
static_assert(same_as<TL::PushFront<float, E>, TypeList<float>>);
static_assert(same_as<TL::PushFront<float, L3>, TypeList<float, int, char, double>>);
static_assert(same_as<TL::PushBack<float, E>, TypeList<float>>);
static_assert(same_as<TL::PushBack<float, L3>, TypeList<int, char, double, float>>);

// ---------- IndexOf / Count ----------
static_assert(TL::IndexOf<int, L3> == 0 && TL::IndexOf<double, L3> == 2);
static_assert(TL::IndexOf<int, Dup> == 0);              // 取第一个
static_assert(TL::IndexOf<float, L3> == TL::NoFoundIndex);
static_assert(TL::IndexOf<int, E> == TL::NoFoundIndex);
static_assert(TL::Count<int, Dup> == 2 && TL::Count<float, Dup> == 0 && TL::Count<int, E> == 0);

// ---------- Transform ----------
static_assert(same_as<TL::Transform<std::add_pointer_t, E>, E>);
static_assert(same_as<TL::Transform<std::add_pointer_t, L3>, TypeList<int *, char *, double *>>);

// ---------- Remove ----------
static_assert(same_as<TL::Remove<0, L3>, TypeList<char, double>>);
static_assert(same_as<TL::Remove<2, L3>, TypeList<int, char>>);
static_assert(same_as<TL::Remove<0, L1>, E>);
static_assert(same_as<TL::Remove<2, Dup>, TypeList<int, char, double>>);  // 只删该位置
static_assert(!HasRemove<3, L3> && !HasRemove<0, E>);

// ---------- AllOf / AnyOf ----------
static_assert(TL::AllOf<std::is_arithmetic, L3> && !TL::AllOf<std::is_integral, L3>);
static_assert(TL::AnyOf<std::is_floating_point, L3> && !TL::AnyOf<std::is_pointer, L3>);
static_assert(TL::AllOf<std::is_pointer, E> && !TL::AnyOf<std::is_pointer, E>);   // 空集语义

// ---------- IsUniqueTypes ----------
static_assert(TL::IsUniqueTypes<E> &&TL::IsUniqueTypes<L1> &&TL::IsUniqueTypes<L3>);
static_assert(!TL::IsUniqueTypes<Dup>);
static_assert(TL::IsUniqueTypes<TypeList<int, const int, int &, int *>>);

// ---------- Apply ----------
static_assert(same_as<TL::Apply<std::tuple, E>, std::tuple<>>);
static_assert(same_as<TL::Apply<std::tuple, L3>, std::tuple<int, char, double>>);

// ---------- Repeat ----------
static_assert(same_as<TL::Repeat<int, 0>, E>);
static_assert(same_as<TL::Repeat<int, 1>, L1>);
static_assert(same_as<TL::Repeat<char, 3>, TypeList<char, char, char>>);

// ---------- Slice / Erase ----------
static_assert(same_as<TL::Slice<0, 0, E>, E>);
static_assert(same_as<TL::Slice<0, 3, L3>, L3>);
static_assert(same_as<TL::Slice<1, 3, L3>, TypeList<char, double>>);
static_assert(same_as<TL::Slice<1, 1, L3>, E>);
static_assert(same_as<TL::Erase<0, 0, E>, E>);
static_assert(same_as<TL::Erase<0, 3, L3>, E>);
static_assert(same_as<TL::Erase<1, 2, L3>, TypeList<int, double>>);
static_assert(same_as<TL::Erase<2, 2, L3>, L3>);
static_assert(!HasSlice<2, 1, L3> && !HasSlice<0, 4, L3>);
static_assert(!HasErase<2, 1, L3> && !HasErase<0, 4, L3>);

// ---------- Filter ----------
static_assert(same_as<TL::Filter<std::is_integral, E>, E>);
static_assert(same_as<TL::Filter<std::is_integral, Dup>, TypeList<int, char, int>>);
static_assert(same_as<TL::Filter<std::is_pointer, L3>, E>);

// ---------- Swap ----------
static_assert(same_as<TL::Swap<0, 2, L3>, TypeList<double, char, int>>);
static_assert(same_as<TL::Swap<2, 0, L3>, TypeList<double, char, int>>);   // L > R
static_assert(same_as<TL::Swap<1, 1, L3>, L3>);                            // L == R
static_assert(same_as<TL::Swap<0, 0, L1>, L1>);
static_assert(same_as<TL::Swap<0, 2, Dup>, Dup>);                          // 交换两个相同类型
static_assert(same_as<TL::Swap<1, 3, Dup>, TypeList<int, double, int, char>>);
static_assert(!HasSwap<0, 3, L3> && !HasSwap<0, 0, E>);

// ---------- InsertOnce / InsertMany ----------
static_assert(same_as<TL::InsertOnce<0, float, E>, TypeList<float>>);
static_assert(same_as<TL::InsertOnce<0, float, L3>, TypeList<float, int, char, double>>);
static_assert(same_as<TL::InsertOnce<1, float, L3>, TypeList<int, float, char, double>>);
static_assert(same_as<TL::InsertOnce<3, float, L3>, TypeList<int, char, double, float>>);  // 尾部
static_assert(!HasInsertOnce<4, float, L3>);
static_assert(same_as<TL::InsertMany<0, E, E>, E>);
static_assert(same_as<TL::InsertMany<1, E, L3>, L3>);
static_assert(same_as<TL::InsertMany<0, TypeList<float, long>, E>, TypeList<float, long>>);
static_assert(same_as<TL::InsertMany<2, TypeList<float, long>, L3>, TypeList<int, char, float, long, double>>);
static_assert(same_as<TL::InsertMany<3, TypeList<float, long>, L3>, TypeList<int, char, double, float, long>>);

// ---------- Reverse ----------
static_assert(same_as<TL::Reverse<E>, E>);
static_assert(same_as<TL::Reverse<L1>, L1>);
static_assert(same_as<TL::Reverse<L3>, TypeList<double, char, int>>);
static_assert(same_as<TL::Reverse<Dup>, TypeList<double, int, char, int>>);
static_assert(same_as<TL::Reverse<TL::Reverse<Dup>>, Dup>);

// ---------- 组合与大列表（顺便测编译器承受力） ----------
using Big = TL::Repeat<int, 200>;
static_assert(Big::TypeSize == 200);
static_assert(same_as<TL::Reverse<TL::PushBack<char, Big>>, TL::PushFront<char, Big>>);
static_assert(same_as<TL::At<150, TL::InsertOnce<150, char, Big>>, char>);
static_assert(TL::IndexOf<char, TL::PushBack<char, Big>> == 200);
}
#endif // TL_TEST
