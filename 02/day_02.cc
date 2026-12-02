//
// int2str's Advent of Code 2026 - Day 2: Fulminating Farmland
// https://adventofcode.com/2026/day/2
//

#include <algorithm>
#include <cstdint>
#include <functional>
#include <ranges>
#include <string_view>
#include <unordered_map>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep

namespace Day02 {

constexpr auto COLOR_ORDER = std::string_view{"roygbv"};
constexpr auto COLORS      = static_cast<uint8_t>(COLOR_ORDER.size());
constexpr auto START_COLOR = 'r';

[[nodiscard]] constexpr auto is_color(char color) -> bool {
  return COLOR_ORDER.contains(color);
};

[[nodiscard]] constexpr auto color_index(char color) -> uint8_t {
  return static_cast<uint8_t>(COLOR_ORDER.find(color));
};

[[nodiscard]] constexpr auto color_counts(std::string_view input)
    -> std::unordered_map<uint8_t, std::int64_t> {
  auto counts = std::unordered_map<uint8_t, std::int64_t>{};
  for (const auto color : input                               //
                              | std::views::filter(is_color)  //
                              | std::views::transform(color_index)) {
    ++counts[color];
  }
  return counts;
}

[[nodiscard]] constexpr auto distance(uint8_t from, uint8_t to) -> uint8_t {
  if (to <= from) to += COLORS;
  return to - from;
}

[[nodiscard]] constexpr auto part1(std::string_view input) -> std::int64_t {
  return std::ranges::fold_left(
      std::views::concat(std::views::single(START_COLOR), input)  //
          | std::views::filter(is_color)                          //
          | std::views::transform(color_index)                    //
          | std::views::pairwise_transform(distance),
      std::int64_t{}, std::plus{});
}

[[nodiscard]] constexpr auto part2(std::string_view input) -> std::int64_t {
  const auto counts = color_counts(input);

  const auto present = [&](uint8_t color) { return counts.contains(color); };

  const auto cost = [&](uint8_t from, uint8_t to) {
    return distance(from, to) + (COLORS * (counts.at(to) - 1));
  };

  // This assumption makes the code simpler ...
  static_assert(color_index(START_COLOR) == 0);
  const auto backwards_from_start = std::views::concat(
      std::views::single(uint8_t{0}),
      std::views::iota(uint8_t{1}, COLORS) | std::views::reverse);

  return std::ranges::fold_left(
      std::views::concat(std::views::single(uint8_t{0}),
                         backwards_from_start | std::views::filter(present))  //
          | std::views::pairwise_transform(cost),
      std::int64_t{}, std::plus{});
}

}  // namespace Day02

namespace Day02::Fulminating_Farmland {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

[[=test]] void sample() {
  expect_eq(part1("obbvb"), 16);
  expect_eq(part1("roygbv"), 11);
  expect_eq(part1("vbgyor"), 30);
  expect_eq(part1("vvvvvv"), 35);

  expect_eq(part2("rybryb"), 32);
  expect_eq(part2("vrvbvg"), 33);
  expect_eq(part2("groovyyoyo"), 55);
  expect_eq(part2("roygbvroygbvroygbv"), 103);
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  expect_eq(part1(INPUT), 3672);
  expect_eq(part2(INPUT), 5959);
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day02::Fulminating_Farmland
