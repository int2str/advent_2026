//
// int2str's Advent of Code 2026 - Day 4: Perilous Pier
// https://adventofcode.com/2026/day/4
//

#include <algorithm>
#include <cstdint>
#include <numeric>
#include <ranges>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/algorithm.hh"
#include "utils/input.hh"

namespace Day04 {

[[nodiscard]] constexpr auto expand(std::string_view part, size_t target)
    -> std::string {
  return std::views::repeat(part)    //
         | std::views::join          //
         | std::views::take(target)  //
         | std::ranges::to<std::string>();
}

// A barcode can be printed with k instructions exactly when no residue class
// modulo k holds two different known colors; an all-'?' class accepts any
// color.
[[nodiscard]] constexpr auto reproducible(std::string_view barcode, size_t k)
    -> bool {
  auto forced = std::vector<char>(k, '\0');

  for (const auto [index, color] :
       barcode                      //
           | std::views::enumerate  //
           | std::views::filter(
                 [](const auto& entry) { return std::get<1>(entry) != '?'; })) {
    auto& slot = forced[index % k];
    if (slot != '\0' and slot != color) return false;
    slot = color;
  }

  return true;
}

[[nodiscard]] constexpr auto shortest_instructions(std::string_view barcode)
    -> size_t {
  return *std::ranges::find_if(std::views::iota(1uz), [barcode](size_t k) {
    return reproducible(barcode, k);
  });
}

[[nodiscard]] constexpr auto part1(std::string_view input) -> std::int64_t {
  return Utils::sum(Utils::lines(input)  //
                    | std::views::transform(shortest_instructions));
}

[[nodiscard]] constexpr auto part2(std::string_view input) -> std::int64_t {
  const auto& barcode = Utils::lines(input)  //
                        | std::views::join   //
                        | std::ranges::to<std::string>();
  return part1(barcode);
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
