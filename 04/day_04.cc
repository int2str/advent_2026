//
// int2str's Advent of Code 2026 - Day 4: Perilous Pier
// https://adventofcode.com/2026/day/4
//

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/algorithm.hh"
#include "utils/input.hh"

namespace Day04 {

// A barcode can be printed with `period` instructions exactly when no residue
// class modulo `period` holds two different known colors; an all-'?' class
// accepts any color.
[[nodiscard]] constexpr auto reproducible(std::string_view barcode,
                                          std::size_t period) -> bool {
  auto forced = std::vector<char>(period, '?');

  for (const auto [index, color] : std::views::enumerate(barcode)) {
    if (color == '?') continue;
    auto& slot = forced[index % period];
    if (slot != '?' and slot != color) return false;
    slot = color;
  }

  return true;
}

[[nodiscard]] constexpr auto shortest_instructions(std::string_view barcode)
    -> std::int64_t {
  return static_cast<std::int64_t>(*std::ranges::find_if(
      std::views::iota(1UZ),
      [barcode](std::size_t period) { return reproducible(barcode, period); }));
}

[[nodiscard]] constexpr auto part1(std::string_view input) -> std::int64_t {
  return Utils::sum(Utils::lines(input)  //
                    | std::views::transform(shortest_instructions));
}

[[nodiscard]] constexpr auto part2(std::string_view input) -> std::int64_t {
  const auto barcode = Utils::lines(input)  //
                       | std::views::join   //
                       | std::ranges::to<std::string>();
  return shortest_instructions(barcode);
}

}  // namespace Day04

namespace Day04::Perilous_Pier {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = {
  "rgbrgbrgbr\n"
  "?rv\n"
  "o??v???y\n"
  "??bg?v??\n"
  "??b?????\n"
  "???\n"};

constexpr char SAMPLE2[] = {
  "rro??\n"
  "?g\n"
  "?g???\n"
  "??r?????\n"
  "??g?\n"
  "??\n"
  "yy?v?o\n"
  "???v\n"
  "b?g??\n"
  "?y??v?or\n"
  "????r?o\n"
  "??\n"
  "?????\n"
  "?r??v?r\n"};

static_assert(part1(SAMPLE) == 16 and part2(SAMPLE2) == 16);

[[=test]] void sample() {
  expect_eq(part1(SAMPLE), 16);
  expect_eq(part2(SAMPLE2), 16);
}

[[=test]] void barcodes() {
  expect_eq(part1("rgbrgbrgbr"), 3);
  expect_eq(part1("?rv"), 2);
  expect_eq(part1("o??v???y"), 5);
  expect_eq(part1("??bg?v??"), 4);
  expect_eq(part1("??b?????"), 1);
  expect_eq(part1("???"), 1);
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  expect_eq(part1(INPUT), 8001);
  expect_eq(part2(INPUT), 1597);
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day04::Perilous_Pier
