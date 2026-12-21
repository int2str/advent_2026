#ifndef UTILS_ALGORITHM_HH
#define UTILS_ALGORITHM_HH

#include <algorithm>
#include <functional>
#include <ranges>
#include <tuple>
#include <utility>

namespace Utils {

// sum<std::int64_t>(ints) adds in 64 bits; sum(ints) in the range's own type.
template <typename TOTAL, std::ranges::input_range RANGE>
[[nodiscard]] constexpr auto sum(RANGE&& range) {
  return std::ranges::fold_left(std::forward<RANGE>(range), TOTAL{},
                                std::plus{});
}

template <std::ranges::input_range RANGE>
[[nodiscard]] constexpr auto sum(RANGE&& range) {
  return sum<std::ranges::range_value_t<RANGE>>(std::forward<RANGE>(range));
}

template <typename TOTAL, std::ranges::input_range RANGE>
[[nodiscard]] constexpr auto product(RANGE&& range) {
  return std::ranges::fold_left(std::forward<RANGE>(range), TOTAL{1},
                                std::multiplies{});
}

template <std::ranges::input_range RANGE>
[[nodiscard]] constexpr auto product(RANGE&& range) {
  return product<std::ranges::range_value_t<RANGE>>(std::forward<RANGE>(range));
}

template <typename FUNCTION>
[[nodiscard]] constexpr auto uncurry(FUNCTION function) {
  return [function = std::move(function)](auto&& tuple) {
    return std::apply(function, std::forward<decltype(tuple)>(tuple));
  };
}

}  // namespace Utils

#endif  // UTILS_ALGORITHM_HH
