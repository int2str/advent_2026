//
// int2str's Advent of Code 2026 - Day 3: Foggy Forest
// https://adventofcode.com/2026/day/3
//

#include <algorithm>
#include <cstdint>
#include <ranges>
#include <string_view>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/algorithm.hh"
#include "utils/coordinate.hh"
#include "utils/grid.hh"

namespace Day03 {

[[nodiscard]] constexpr auto count_squares(std::string_view input,
                                           auto valid_edge) -> std::int64_t {
  const auto grid      = Utils::Grid<>::from(input);
  const auto locations = grid.find_all('#');

  const auto completes_square = [&grid](Utils::Coordinate a,
                                        Utils::Coordinate b) {
    const auto offset = (b - a).rotated_clockwise();
    return grid.get(a + offset) == '#' and grid.get(b + offset) == '#';
  };

  const auto squares_from = [&](auto index, Utils::Coordinate a) {
    return std::ranges::count_if(
        locations | std::views::drop(index + 1),
        [&](auto b) { return valid_edge(a, b) and completes_square(a, b); });
  };

  return Utils::sum(std::views::enumerate(locations)  //
                    | std::views::transform(Utils::uncurry(squares_from)));
}

[[nodiscard]] constexpr auto part1(std::string_view input) -> std::int64_t {
  return count_squares(input, [](Utils::Coordinate a, Utils::Coordinate b) {
    return b.y == a.y;
  });
}

// `locations` is in row-major order, so `b.x > a.x` picks each tilted square's
// unique topmost-leftmost edge once.
[[nodiscard]] constexpr auto part2(std::string_view input) -> std::int64_t {
  return count_squares(input, [](Utils::Coordinate a, Utils::Coordinate b) {
    return b.x > a.x;
  });
}

}  // namespace Day03

namespace Day03::Foggy_Forest {
using namespace testrunner;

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

constexpr char SAMPLE3[] = {
  "#.###\n"
  ".##.#\n"
  "##.##\n"
  ".#.#.\n"
  ".##.#\n"};

constexpr char SAMPLE4[] = {
  "#######\n"
  "#######\n"
  "#######\n"
  "#######\n"
  "#######\n"
  "#######\n"
  "#######\n"};

static_assert(part1(SAMPLE) == 5 and part2(SAMPLE) == 6 and
              part2(SAMPLE2) == 6 and part2(SAMPLE3) == 5 and
              part2(SAMPLE4) == 196);

[[=test]] void sample() {
  expect_eq(part1(SAMPLE), 5);
  expect_eq(part2(SAMPLE), 6);
  expect_eq(part2(SAMPLE2), 6);
  expect_eq(part2(SAMPLE3), 5);
  expect_eq(part2(SAMPLE4), 196);
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  expect_eq(part1(INPUT), 288);
  expect_eq(part2(INPUT), 1164);
}
#endif

consteval { register_tests(); }

// clang-format on
}  // namespace Day03::Foggy_Forest
