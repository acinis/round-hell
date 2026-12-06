#ifndef ROUNDHELL_CONCEPTS_HPP
#define ROUNDHELL_CONCEPTS_HPP

/**
 * @file src/concepts.hpp
 * @brief Project's concept library.
 */

#include <concepts>
#include <type_traits>

#include <SDL3/SDL_render.h>

#include "utils.hpp"

/** @cond INTERNAL */
namespace rh::internal {

/**
 * @brief Satisfied when `T` is same as `U` or `T` is a reference to `U`.
 * @tparam T Type to check.
 * @tparam U Type to check against.
 */
template<typename T, typename U>
concept SameAsOrReferenceTo = std::is_same_v<std::remove_reference_t<T>, U>;

} // namespace rh::internal
/** @endcond */

namespace rh {

/**
 * @brief Satisfied when `P` is a pointer or type usable like a pointer.
 * @tparam P Type to check.
 */
template<typename P>
concept PointerLike = std::is_pointer_v<P> || requires (P p)
{
	{ static_cast<bool>(p) };
	{ p.operator*() };
	{ p.operator->() } -> std::same_as<decltype(&*p)>;
};

/**
 * @brief Satisfied when `P` is `PointerLike` and can be dereferenced to `U` type (no conversion allowed).
 * @tparam P Type to check.
 * @tparam U Underlying type to check against.
 */
template<typename P, typename U>
concept ConcretePointerLike =
	(std::is_pointer_v<P> && std::is_same_v<std::remove_pointer_t<P>, U>) ||
	requires(P p, U u) {
		requires PointerLike<P>;
		{ p.operator*() } -> internal::SameAsOrReferenceTo<U>;
		{ p.operator->() } -> std::same_as<decltype(&u)>;
	}
;

/**
 * @brief Satisfied if `T` can be used as pointer to `SDL_Texture`.
 * @tparam T Type to check.
 */
template<typename T>
concept SdlTexturePointerLike = ConcretePointerLike<T, SDL_Texture>;

/**
 * @brief Satisfied if type `T` is in parameter pack `Us`.
 *
 * @note In case of empty pack concept is always *not* satisfied (evaluates to `false`).
 *
 * @tparam T Type to check.
 * @tparam Us Parameter pack to check against.
 */
template<typename T, typename... Us>
concept IsPresent = (std::same_as<T, Us> || ...);

/** @internal */

namespace internal {

/**
 * @brief `IsPresentInAlias` helper's base case - always false.
 * @tparam T Type to check.
 * @tparam Us Parameter pack to check against.
 */
template<typename T, typename... Us>
struct IsPresentInAliasHelper final : std::false_type
{
};

/**
 * @brief `IsPresentInAlias` helper's specialization for `Pack` type - true only if `T` is present in `Us`.
 * @tparam T Type to check.
 * @tparam Us Parameter pack to check against.
 */
template<typename T, typename... Us>
	requires IsPresent<T, Us...>
struct IsPresentInAliasHelper<T, Pack<Us...>> final : std::true_type
{
};

} // namespace internal

/** @endinternal */

/**
 * @brief Satisfied if given type `T` is present in `Pack` type alias `U`.
 *
 * For example:
 *
 * @code
 * template<typename... Types>
 * struct Foo {
 *     using Packed = rh::Pack<Types...>;
 * };
 * static_assert(  rh::IsPresentInAlias<bool, Foo<int, bool, float>::Packed>);
 * static_assert(! rh::IsPresentInAlias<void, Foo<int, bool, float>::Packed>);
 * @endcode
 *
 * @tparam T Type to check.
 * @tparam U Parameter pack alias (created with `Pack` helper).
 */
template<typename T, typename U>
concept IsPresentInAlias = internal::IsPresentInAliasHelper<T, U>::value;

/**
 * @brief Satisfied if parameter pack `Ts` is empty (has no elements).
 * @tparam Ts Parameter pack to check.
 */
template<typename... Ts>
concept IsPackEmpty = sizeof...(Ts) == 0;

template<typename T>
concept IsStdHashable = requires(T a)
{
	{ std::hash<T>{}(a) } -> std::same_as<std::size_t>;
};

} // namespace rh

#endif // ROUNDHELL_CONCEPTS_HPP

