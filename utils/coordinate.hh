#ifndef UTILS_COORDINATE_HH
#define UTILS_COORDINATE_HH

#include <array>
#include <compare>  // IWYU pragma: keep
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
#include <iterator>
#include <string>

namespace Utils {

template <std::signed_integral T>
struct CoordinateBase {
  T x{};
  T y{};

  [[nodiscard]] constexpr auto operator<=>(const CoordinateBase&) const =
      default;

  [[nodiscard]] friend constexpr auto operator+(CoordinateBase lhs,
                                                CoordinateBase rhs)
      -> CoordinateBase {
    return {lhs.x + rhs.x, lhs.y + rhs.y};
  }

  [[nodiscard]] friend constexpr auto operator-(CoordinateBase lhs,
                                                CoordinateBase rhs)
      -> CoordinateBase {
    return {lhs.x - rhs.x, lhs.y - rhs.y};
  }

  [[nodiscard]] friend constexpr auto operator*(CoordinateBase lhs, T factor)
      -> CoordinateBase {
    return {lhs.x * factor, lhs.y * factor};
  }

  constexpr auto operator+=(CoordinateBase other) -> CoordinateBase& {
    return *this = *this + other;
  }

  constexpr auto operator-=(CoordinateBase other) -> CoordinateBase& {
    return *this = *this - other;
  }

  // Screen coordinates: y grows downwards.
  [[nodiscard]] constexpr auto rotatedClockwise() const -> CoordinateBase {
    return {-y, x};
  }

  [[nodiscard]] constexpr auto rotatedCounterClockwise() const
      -> CoordinateBase {
    return {y, -x};
  }

  [[nodiscard]] constexpr auto manhattanDistance(CoordinateBase other) const
      -> T {
    const auto distance = [](T a, T b) { return a < b ? b - a : a - b; };
    return distance(x, other.x) + distance(y, other.y);
  }

  [[nodiscard]] constexpr auto neighbors4() const
      -> std::array<CoordinateBase, 4> {
    return {{{x, y - 1}, {x + 1, y}, {x, y + 1}, {x - 1, y}}};
  }

  [[nodiscard]] constexpr auto neighbors8() const
      -> std::array<CoordinateBase, 8> {
    return {{{x - 1, y - 1},
             {x, y - 1},
             {x + 1, y - 1},
             {x + 1, y},
             {x + 1, y + 1},
             {x, y + 1},
             {x - 1, y + 1},
             {x - 1, y}}};
  }
};

using Coordinate   = CoordinateBase<int>;
using Coordinate64 = CoordinateBase<std::int64_t>;

namespace Direction {
inline constexpr auto UP    = Coordinate{0, -1};
inline constexpr auto RIGHT = Coordinate{1, 0};
inline constexpr auto DOWN  = Coordinate{0, 1};
inline constexpr auto LEFT  = Coordinate{-1, 0};
inline constexpr auto ALL   = std::array{UP, RIGHT, DOWN, LEFT};
}  // namespace Direction

}  // namespace Utils

template <typename T>
struct std::hash<Utils::CoordinateBase<T>> {
  [[nodiscard]] constexpr auto operator()(
      const Utils::CoordinateBase<T>& coordinate) const noexcept
      -> std::size_t {
    const auto hash_x = std::hash<T>{}(coordinate.x);
    const auto hash_y = std::hash<T>{}(coordinate.y);
    return hash_x ^
           (hash_y + 0x9e3779b97f4a7c15UZ + (hash_x << 6U) + (hash_x >> 2U));
  }
};

template <typename T>
struct std::formatter<Utils::CoordinateBase<T>> {
  constexpr auto parse(std::format_parse_context& context) {
    return context.begin();
  }

  auto format(const Utils::CoordinateBase<T>& coordinate,
              std::format_context& context) const {
    return std::format_to(context.out(), "({},{})", coordinate.x, coordinate.y);
  }
};

namespace Utils {

template <typename T>
void testrunner_print(std::string& out, const CoordinateBase<T>& coordinate) {
  std::format_to(std::back_inserter(out), "{}", coordinate);
}

}  // namespace Utils

#endif  // UTILS_COORDINATE_HH
