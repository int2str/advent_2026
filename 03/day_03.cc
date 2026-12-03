//
// int2str's Advent of Code 2026 - Day 3: Foggy Forest
// https://adventofcode.com/2026/day/3
//

#include <bitset>
#include <cstdint>
#include <ranges>
#include <string_view>
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/algorithm.hh"
#include "utils/input.hh"

namespace Day03 {

template <size_t WIDTH>
[[nodiscard]] constexpr auto bits_for(std::string_view data)
    -> std::vector<std::bitset<WIDTH>> {
  const auto to_bitset = [](std::string_view line) {
    return std::bitset<WIDTH>{line, 0, WIDTH, '.', '#'};
  };
  return Utils::lines(data)                  //
         | std::views::transform(to_bitset)  //
         | std::ranges::to<std::vector>();
}

template <size_t WIDTH>
[[nodiscard]] auto part1(std::string_view data) -> int64_t {
  const auto bits = bits_for<WIDTH>(data);
  const auto rows = std::views::iota(size_t{}, bits.size());

  return Utils::sum(
      std::views::cartesian_product(rows, rows)                           //
      | std::views::filter(Utils::uncurry(std::ranges::less{}))           //
      | std::views::transform(Utils::uncurry([&bits](auto y1, auto y2) {  //
          const auto combined = bits[y1] & bits[y2];
          return static_cast<int64_t>(
              (combined & (combined >> (y2 - y1))).count());
        })));
}

[[nodiscard]] constexpr auto part2(std::string_view input) -> std::int64_t {
  return std::ranges::ssize(Utils::lines(input));
}

}  // namespace Day03

namespace Day03::Foggy_Forest {
using namespace testrunner;

[[nodiscard]] consteval auto line_width(std::string_view data) -> size_t {
  return data.find_first_of("\r\n");
}

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = {
  "#.#.#\n"
  ".....\n"
  "#.#.#\n"
  ".....\n"
  "#.#.#\n"};

constexpr char SAMPLE2[] = {
  "..#....\n"
  "....#..\n"
  ".#....#\n"
  "...#...\n"
  "#....#.\n"
  "..#....\n"
  "....#..\n"};

[[=test]] void sample() {
  expect_eq(part1<5>(SAMPLE), 5);
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

constexpr auto INPUT_WIDTH = line_width(INPUT);

[[=test]] void input() {
  expect_eq(part1<INPUT_WIDTH>(INPUT), 288);
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day03::Foggy_Forest
