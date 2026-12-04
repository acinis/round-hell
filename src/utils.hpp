#ifndef ROUNDHELL_UTILS_HPP
#define ROUNDHELL_UTILS_HPP

#include <bit>
#include <concepts>
#include <cstddef>
#include <functional>
#include <optional>
#include <source_location>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include <SDL3/SDL_rect.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

/**
 * @brief Silence compiler error about unused variable.
 *
 * @param x Unused variable.
 */
#define RH_UNUSED(x) (void)(x)

#define RH_MAKE_SCOPED_ENUM_STD_HASHABLE(T) \
	template<> \
	struct std::hash<T> { \
		auto operator()(const T& k) const noexcept -> std::size_t { \
			return static_cast<std::underlying_type_t<std::remove_cvref_t<decltype(k)>>>(k); \
		} \
	}

namespace rh {

/**
 * @brief Format SDL (and it's satellite extensions) version into string.
 *
 * Returned version string will be in format 'vX.Y.Z'. If linked version is provided and varies from
 * compiled one then format will be 'vX.Y.Z (vA.B.C)', the latter is linked version.
 *
 * @param compiled Version you compiled against (eg. from `SDL_VERSION` macro).
 * @param linked Version you linked with (eg. from `SDL_GetVersion()` function) (optional).
 * @return Formatted version string.
 */
[[nodiscard]] auto format_sdl_version(int compiled, std::optional<int> linked = {}) noexcept -> std::string;

// TODO Report error instead of returning malformed path (bare '?').
/**
 * @brief Remove project directory prefix from given path.
 * @param path Path.
 * @return Path relative to project directory, or "?" in case of error.
 */
[[nodiscard]] auto project_relative_path(const std::string_view path) -> std::string;

// Make `vector` of `string_view`s with command line arguments.
[[nodiscard]] auto make_args(int argc, char *argv[]) -> std::vector<std::string_view>;

/**
 * @brief Convert standard's source location to string.
 * @param location `std::source_location` instance to convert.
 * @return Source location formatted as string.
 */
[[nodiscard]] auto to_string(const std::source_location& location) -> std::string;

template<class T>
auto iround(T v) -> int;

/**
 * @brief Round floating point value to *unsigned* integral type.
 * @tparam R Return type (must be unsigned integral type).
 * @tparam T Rounded value type (must be floating point type).
 * @param T Value to be rounded.
 * @return Rounded value, zero if result will be negative.
 */
template<std::unsigned_integral R, std::floating_point T>
constexpr auto uround(T value) -> R;

template<typename T>
	requires std::is_arithmetic_v<T>
auto smooth(T value, T prev_value, float smoothing) -> T;

template<class T>
auto default_if_nullptr(const T* what, const T& default_value) -> const T&;

// Prohibit passing a temporary as a default value.
template<class T>
auto default_if_nullptr(const T* what, const T&& default_value) -> const T& = delete;

auto to_rect(SDL_FRect rect) -> SDL_Rect;
auto to_frect(SDL_Rect rect) -> SDL_FRect;

auto transform_point(glm::mat4 m) -> glm::vec4;
auto transform_point(glm::mat4 m, int x, int y, int z = 0) -> glm::vec4;
auto transform_point(glm::mat4 m, float x, float y, float z = 0.0f) -> glm::vec4;
auto transform_point(glm::mat4 m, SDL_Point p) -> glm::vec4;
auto transform_point(glm::mat4 m, SDL_FPoint p) -> glm::vec4;
auto transform_point(glm::mat4 m, glm::vec4 v) -> glm::vec4;

template<class X, class Y, class Z>
inline auto to_mat4(X x, Y y, Z z) -> glm::mat4
{
	return glm::translate(glm::mat4{1.0f}, glm::vec3{x, y, z});
}

template<class X, class Y>
inline auto to_mat4(X x, Y y) -> glm::mat4
{
	return to_mat4(x, y, 0);
}

// Return random number from closed range [a, b].
// Result is casted to ReturnType.
// Note that generator is created and seeded at first use, and cannot be altered later.
// TODO Add requirements:
// - Requirement from `std::uniform_int_distribution` for `IntType`:
//   `IntType` must be one of: short, int, long, long long, unsigned short, unsigned int, unsigned long, unsigned long long
// - `IntType` must be convertible to `ReturnType`.
template<typename ReturnType = int, typename IntType = int>
auto rand(IntType a, IntType b) -> ReturnType;

// Saturation arithmetic will be available since C++26, for now implement just what we need.
// TODO C++26 Use standard function instead.
template<std::unsigned_integral T>
constexpr auto saturating_sub(T x, T y) noexcept -> T;

// Convert from or to nanoseconds.
constexpr auto from_seconds(Uint64 value) noexcept -> Uint64;
constexpr auto from_milliseconds(Uint64 value) noexcept -> Uint64;
constexpr auto to_seconds(Uint64 value) noexcept -> Uint64;
constexpr auto to_milliseconds(Uint64 value) noexcept -> Uint64;
constexpr auto to_fseconds(Uint64 value) noexcept -> float;
constexpr auto to_fmilliseconds(Uint64 value) noexcept -> float;
constexpr auto to_fminutes(Uint64 value) noexcept -> float;

/*
 * @brief Helper for aliasing parameter packs.
 *
 * @sa IsPresentInAlias
 */
template<typename...>
struct Pack final
{
};

/**
 * @brief Combine two hashes together.
 * @param h1 First hash to combine.
 * @param h2 Second hash to combine.
 * @return New hash created from combining function arguments.
 */
constexpr auto hash_combine(std::size_t h1, std::size_t h2) noexcept -> std::size_t
{
	const auto s = sizeof(std::size_t);

	// Bit rotations are based on size of `std::size_t` type (and will not exceed its maximum bit-width).
	auto r1 = s * 5;
	auto r2 = s * 7;

	// `e` is based on mathematical constant e.
	auto e = std::size_t{0};
	switch (s)
	{
		case 8:
			e = 0x224F'3E07'2828'86CC;
			break;
		case 4:
			e = 0x224F'3E07;
			break;
		default:
			// 16-bit (minimum for `std::size_t`).
			e = 0x224F;
			break;
	}

	auto result = std::rotl(h1, r1) ^ std::rotr(h2, r2) ^ e;

	return result;
}

} // namespace rh

#include "utils.ipp"

#endif // ROUNDHELL_UTILS_HPP

