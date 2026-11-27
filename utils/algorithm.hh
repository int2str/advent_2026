#ifndef UTILS_ALGORITHM_HH
#define UTILS_ALGORITHM_HH

#include <algorithm>
#include <functional>
#include <ranges>
#include <utility>

namespace Utils {

template <std::ranges::input_range RANGE>
[[nodiscard]] constexpr auto sum(RANGE&& range) {
  return std::ranges::fold_left(std::forward<RANGE>(range),
                                std::ranges::range_value_t<RANGE>{},
                                std::plus{});
}

template <std::ranges::input_range RANGE>
[[nodiscard]] constexpr auto product(RANGE&& range) {
  return std::ranges::fold_left(std::forward<RANGE>(range),
                                std::ranges::range_value_t<RANGE>{1},
                                std::multiplies{});
}

}  // namespace Utils

#endif  // UTILS_ALGORITHM_HH
