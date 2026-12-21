#ifndef UTILS_HASH_HH
#define UTILS_HASH_HH

#include <cstddef>
#include <functional>

namespace Utils {

// Mixes the hash of `value` into `seed` (the boost::hash_combine formula).
// A function object, so it folds: fold_left(values, std::size_t{}, hashCombine)
inline constexpr auto hashCombine =
    []<typename VALUE>(std::size_t seed, const VALUE& value) -> std::size_t {
  return seed ^ (std::hash<VALUE>{}(value) + 0x9e3779b97f4a7c15UZ +
                 (seed << 6U) + (seed >> 2U));
};

[[nodiscard]] constexpr auto hashValues(const auto&... values) -> std::size_t {
  auto seed = std::size_t{};
  ((seed = hashCombine(seed, values)), ...);
  return seed;
}

}  // namespace Utils

#endif  // UTILS_HASH_HH
