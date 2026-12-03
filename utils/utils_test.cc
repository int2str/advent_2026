//
// Self-tests for utils/
//

#include <cstdint>
#include <format>
#include <functional>
#include <iterator>
#include <ranges>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#include "testrunner/testrunner.hh"
#include "utils/algorithm.hh"
#include "utils/coordinate.hh"
#include "utils/grid.hh"
#include "utils/input.hh"

using namespace std::literals;

// Everything constexpr is checked at compile time ...

static_assert(Utils::trimmed("a\nb\n\n") == "a\nb");
static_assert(Utils::lines("").empty());
static_assert(Utils::lines("a\n\nb\n") == std::vector{"a"sv, ""sv, "b"sv});
static_assert(Utils::blocks("a\nb\n\nc\n") == std::vector{"a\nb"sv, "c"sv});
static_assert(Utils::toNumber("-42") == -42);
static_assert(Utils::numbers("x=-3, y=14") ==
              std::vector<std::int64_t>{-3, 14});
static_assert(Utils::numbers("2-4,6-8") ==
              std::vector<std::int64_t>{2, 4, 6, 8});
static_assert(Utils::numbers<unsigned>("-7") == std::vector{7U});
static_assert(Utils::sum(std::vector{1, 2, 3}) == 6);
static_assert(Utils::product(std::vector{2, 3, 4}) == 24);

static_assert(Utils::Coordinate{1, 2} + Utils::Direction::UP ==
              Utils::Coordinate{1, 1});
static_assert(Utils::Direction::UP.rotatedClockwise() ==
              Utils::Direction::RIGHT);
static_assert(Utils::Coordinate{1, 1}.manhattanDistance({-2, 3}) == 5);

static_assert(Utils::Grid<>::from("").empty());
static_assert(Utils::Grid<int>{2, 3, 7}[1, 2] == 7);
static_assert(Utils::Grid<>::from("ab\ncd\n").find('c') ==
              Utils::Coordinate{0, 1});
static_assert(not Utils::Grid<>::from("ab\ncd\n").find('z').has_value());
static_assert(Utils::Grid<>::from("ab\naa\n").findAll('a') ==
              std::vector<Utils::Coordinate>{{0, 0}, {0, 1}, {1, 1}});
static_assert(Utils::Grid<>::from("ab\ncd\n").get({5, 5}, '#') == '#');
static_assert(Utils::Grid<>::from("ab\ncd\n")[1, 0] == 'b');

// ... and the parts that are not are tested at runtime.

namespace Utils::Tests {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

[[=test]] void stream() {
  auto in = Utils::stream("1 2\n3\n");
  expect_eq(std::views::istream<int>(in) | std::ranges::to<std::vector>(),
            std::vector{1, 2, 3});
}

[[=test]] void coordinate_hash_and_format() {
  const auto seen = std::unordered_set<Coordinate>{{1, 2}, {1, 2}};
  expect_eq(seen.size(), 1UZ);
  expect_eq(std::format("{}", Coordinate{-1, 2}), "(-1,2)"sv);
}

[[=test]] void grid_convert_and_format() {
  auto grid = Grid<int>::from("12\n34", [](char chr) { return chr - '0'; });
  expect_eq(sum(grid.cells()), 10);
  grid[1, 1] = 0;
  expect_eq(std::format("{}", grid), "12\n30\n"sv);
  expect_eq(testrunner::detail::describe(grid), "12\n30\n"sv);
}

[[=test]] void uncurry_tuple_arguments() {
  const auto pairs = std::vector<std::pair<int, int>>{{1, 2}, {3, 4}};
  expect_eq(sum(pairs | std::views::transform(uncurry(std::multiplies{}))), 14);
}

consteval { register_tests(); }

// clang-format on

}  // namespace Utils::Tests
