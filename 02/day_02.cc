//
// int2str's Advent of Code 2026 - Day 2: Fulminating Farmland
// https://adventofcode.com/2026/day/2
//

#include <array>
#include <cstdint>
#include <ranges>
#include <string_view>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/algorithm.hh"

namespace Day02 {

constexpr auto COLOR_ORDER = std::string_view{"roygbv"};
constexpr auto COLORS      = static_cast<std::uint8_t>(COLOR_ORDER.size());
constexpr auto START_COLOR = 'r';

[[nodiscard]] constexpr auto is_color(char color) -> bool {
  return COLOR_ORDER.contains(color);
}

[[nodiscard]] constexpr auto color_index(char color) -> std::uint8_t {
  const auto index = COLOR_ORDER.find(color);
  contract_assert(index != std::string_view::npos);
  return static_cast<std::uint8_t>(index);
}

using ColorCounts = std::array<std::int64_t, COLORS>;

[[nodiscard]] constexpr auto color_counts(std::string_view input)
    -> ColorCounts {
  auto counts = ColorCounts{};
  for (const auto color : input                               //
                              | std::views::filter(is_color)  //
                              | std::views::transform(color_index)) {
    ++counts[color];
  }
  return counts;
}

[[nodiscard]] constexpr auto distance(std::uint8_t from, std::uint8_t to)
    -> std::uint8_t {
  if (to <= from) to += COLORS;
  return to - from;
}

[[nodiscard]] constexpr auto part1(std::string_view input) -> std::int64_t {
  return Utils::sum<std::int64_t>(
      std::views::concat(std::views::single(START_COLOR), input)  //
      | std::views::filter(is_color)                              //
      | std::views::transform(color_index)                        //
      | std::views::pairwise_transform(distance));
}

[[nodiscard]] constexpr auto part2(std::string_view input) -> std::int64_t {
  const auto counts = color_counts(input);

  const auto present = [&](std::uint8_t color) { return counts[color] > 0; };

  const auto cost = [&](std::uint8_t from, std::uint8_t to) {
    return distance(from, to) + (COLORS * (counts[to] - 1));
  };

  constexpr auto START_INDEX = color_index(START_COLOR);
  static_assert(START_INDEX == 0);
  const auto visit_order = std::views::concat(
      std::views::single(START_INDEX),
      std::views::iota(std::uint8_t{1}, COLORS) | std::views::reverse);

  return Utils::sum(
      std::views::concat(std::views::single(START_INDEX),
                         visit_order | std::views::filter(present))  //
      | std::views::pairwise_transform(cost));
}

}  // namespace Day02

namespace Day02::Fulminating_Farmland {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

static_assert(part1("obbvb") == 16 and part2("groovyyoyo") == 55);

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
