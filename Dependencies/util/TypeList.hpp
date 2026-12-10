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
auto TypeListRepeat(std::index_sequence<I...>) -> decltype(TypeList<std::conditional_t<I == I, T, T>...>{});

template<template<typename> typename P, typename... Ts>
auto TypeListFilter(TypeList<Ts...>)
-> decltype((TypeList<>{} + ... + std::conditional_t<P<Ts>::value, TypeList<Ts>, TypeList<>>{}));



template<size_t L, size_t R, typename T>
struct TypeListSwap;

template<size_t L, size_t R, typename... Ts>
requires(L < sizeof...(Ts) && R < sizeof...(Ts))
struct TypeListSwap<L, R, TypeList<Ts...>>
{
	using TL = decltype(TypeListAt<L>(TypeList<Ts...>{}))::type;
	using TR = decltype(TypeListAt<R>(TypeList<Ts...>{}))::type;

	template<size_t... I>
	static auto TypeListSwapImpl(std::index_sequence<I...>)
	-> decltype((TypeList<>{} + ... + TypeList<std::conditional_t<(I != L && I != R), Ts, std::conditional_t<(I == L), TR, TL>>>{}));

	using type = decltype(TypeListSwapImpl(std::index_sequence_for<Ts...>{}));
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


template<IsTypeList TL, IsTypeList TR>
using Merge = decltype(TL{} + TR{});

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

template<size_t At, IsTypeList T>
requires(T::TypeSize > 0 && At < T::TypeSize)
using At = typename decltype(Impl::TypeListAt<At>(T{}))::type;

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

template<size_t At, IsTypeList T>
requires(T::TypeSize > 0 && At < T::TypeSize)
using Remove = decltype(Impl::TypeListRemove<At>(T{}));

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


template<std::size_t At, typename U, IsTypeList T>
requires(At <= T::TypeSize)
using InsertOnce = decltype(Impl::TypeListInsert<At>(std::type_identity<U>{}, T{}));

template<std::size_t At, IsTypeList U, IsTypeList T>
requires(At <= T::TypeSize)
using InsertMany = decltype(Impl::TypeListInsert<At>(U{}, T{}));

template<IsTypeList T>
using Reverse = decltype(Impl::TypeListReverse(T{}));

}
