//
// int2str's Advent of Code 2026 - {{HEADING}}
// https://adventofcode.com/2026/day/{{DAY}}
//

#include <cstdint>
#include <ranges>
#include <string_view>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/input.hh"

namespace Day{{DD}} {

[[nodiscard]] constexpr auto part1(std::string_view input) -> std::int64_t {
  return std::ranges::ssize(Utils::lines(input));
}

[[nodiscard]] constexpr auto part2(std::string_view input) -> std::int64_t {
  return std::ranges::ssize(Utils::lines(input));
}

}  // namespace Day{{DD}}

namespace Day{{DD}}::{{TESTS}} {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = {
#embed "sample.txt" suffix(, )
    '\0'};

[[=test]] void sample() {
  expect_eq(part1(SAMPLE), 0);
  expect_eq(part2(SAMPLE), 0);
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  expect_eq(part1(INPUT), 0);
  expect_eq(part2(INPUT), 0);
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day{{DD}}::{{TESTS}}
