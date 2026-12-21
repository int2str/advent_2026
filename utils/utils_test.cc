//
// Self-tests for utils/
//

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
#include <iterator>
#include <optional>
#include <ranges>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "testrunner/testrunner.hh"
#include "utils/algorithm.hh"
#include "utils/astar.hh"
#include "utils/coordinate.hh"
#include "utils/dijkstra.hh"
#include "utils/graph.hh"
#include "utils/grid.hh"
#include "utils/hash.hh"
#include "utils/input.hh"

using namespace std::literals;

// Everything constexpr is checked at compile time ...

static_assert(Utils::trimmed("a\nb\n\n") == "a\nb");
static_assert(Utils::trimmed("\n\na\nb\n") == "a\nb");
static_assert(Utils::lines("").empty());
static_assert(Utils::lines("a\n\nb\n") == std::vector{"a"sv, ""sv, "b"sv});
static_assert(Utils::blocks("a\nb\n\nc\n") == std::vector{"a\nb"sv, "c"sv});
static_assert(Utils::blocks("\na\n\n\nb\n\n\n\nc") ==
              std::vector{"a"sv, "b"sv, "c"sv});
static_assert(Utils::to_number("-42") == -42);
static_assert(Utils::numbers("x=-3, y=14") ==
              std::vector<std::int64_t>{-3, 14});
static_assert(Utils::numbers("2-4,6-8") ==
              std::vector<std::int64_t>{2, 4, 6, 8});
static_assert(Utils::numbers<unsigned>("-7") == std::vector{7U});
static_assert(Utils::sum(std::vector{1, 2, 3}) == 6);
static_assert(Utils::sum<std::int64_t>(std::vector{
                  2'000'000'000, 2'000'000'000}) == 4'000'000'000);
static_assert(std::same_as<decltype(Utils::sum<std::int64_t>(std::vector{1})),
                           std::int64_t>);
static_assert(Utils::product(std::vector{2, 3, 4}) == 24);

static_assert(Utils::Coordinate{1, 2} + Utils::Direction::UP ==
              Utils::Coordinate{1, 1});
static_assert(Utils::Direction::UP.rotated_clockwise() ==
              Utils::Direction::RIGHT);
static_assert(Utils::Coordinate{1, 1}.manhattan_distance({-2, 3}) == 5);

static_assert(Utils::Grid<>::from("").empty());
static_assert(Utils::Grid<int>{2, 3, 7}[1, 2] == 7);
static_assert(Utils::Grid<>::from("ab\ncd\n").find('c') ==
              Utils::Coordinate{0, 1});
static_assert(not Utils::Grid<>::from("ab\ncd\n").find('z').has_value());
static_assert(Utils::Grid<>::from("ab\naa\n").find_all('a') ==
              std::vector<Utils::Coordinate>{{0, 0}, {0, 1}, {1, 1}});
static_assert(Utils::Grid<>::from("ab\ncd\n").get({1, 0}, '#') == 'b');
static_assert(Utils::Grid<>::from("ab\ncd\n").get({5, 5}, '#') == '#');
static_assert(Utils::Grid<>::from("ab\ncd\n")[1, 0] == 'b');
static_assert((Utils::Grid<>::from("#.\n..\n").walkable_neighbors({1, 1}, '#') |
               std::ranges::to<std::vector>()) ==
              std::vector<Utils::Coordinate>{{1, 0}, {0, 1}});
static_assert((Utils::Grid<>::from("#.\n..\n").walkable_neighbors({0, 1}, '#') |
               std::ranges::to<std::vector>()) ==
              std::vector<Utils::Coordinate>{{1, 1}});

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
  expect_eq(testrunner::detail::describe(Coordinate{-1, 2}), "(-1,2)"sv);
}

[[=test]] void hash_combine_and_values() {
  const auto values = std::vector{3, 1, 4};
  expect_eq(hash_values(3, 1, 4),
            std::ranges::fold_left(values, std::size_t{}, hash_combine));
  expect_ne(hash_values(1, 2), hash_values(2, 1));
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

[[=test]] void dijkstra_weighted_graph() {
  using Edge = WeightedEdge<char, int>;
  const auto graph = std::unordered_map<char, std::vector<Edge>>{
      {'A', {{'B', 10}, {'C', 2}, {'D', 5}}},
      {'B', {{'E', 1}}},
      {'C', {{'B', 3}, {'D', 3}}},
      {'D', {{'E', 1}, {'A', 1}}},
      {'E', {}},
  };
  const auto adjacent = [&](char node) -> const auto& { return graph.at(node); };

  const auto result = dijkstra('A', adjacent);
  expect_eq(result.distance_to('A'), std::optional{0});
  expect_eq(result.distance_to('B'), std::optional{5});
  expect_eq(result.distance_to('C'), std::optional{2});
  expect_eq(result.distance_to('D'), std::optional{5});
  expect_eq(result.distance_to('E'), std::optional{6});
  expect_eq(result.distance_to('Z'), std::optional<int>{std::nullopt});

  // Suboptimal A->B (10) must be replaced by A->C->B (5);
  // tied shortest paths to D (A->D, A->C->D) and E (B->E, D->E) must both stay.
  const auto& [distances, previous] = result;
  assert_false(previous.contains('A'));
  expect_eq(previous.at('B'), std::unordered_set<char>{'C'});
  expect_eq(previous.at('D'), (std::unordered_set<char>{'A', 'C'}));
  expect_eq(previous.at('E'), (std::unordered_set<char>{'B', 'D'}));
  expect_eq(distances.at('E'), 6);

  expect_eq(result.path_to('A'), (std::vector<char>{'A'}));
  expect_eq(result.path_to('B'), (std::vector<char>{'A', 'C', 'B'}));
  expect_eq(result.path_to('Z'), std::vector<char>{});
}

[[=test]] void dijkstra_target_and_goal() {
  using Edge = WeightedEdge<int, int>;
  const auto graph = std::unordered_map<int, std::vector<Edge>>{
      {0, {{1, 4}, {2, 1}}},
      {1, {{3, 1}}},
      {2, {{1, 2}, {3, 5}}},
      {3, {}},
  };
  const auto adjacent = [&](int node) -> const auto& { return graph.at(node); };

  expect_eq(dijkstra(0, 0, adjacent), std::optional{0});
  expect_eq(dijkstra(0, 3, adjacent), std::optional{4});
  expect_eq(dijkstra(0, 99, adjacent), std::optional<int>{std::nullopt});

  expect_eq(dijkstra(0, [](int node) { return node >= 2; }, adjacent),
            std::optional{1});
  expect_eq(dijkstra(0, [](int node) { return node < 0; }, adjacent),
            std::optional<int>{std::nullopt});
}

[[=test]] void dijkstra_unweighted_and_grid() {
  const auto connections =
      std::unordered_map<std::int64_t, std::unordered_set<std::int64_t>>{
          {1, {2, 3}},
          {2, {1, 4}},
          {3, {1, 4}},
          {4, {2, 3, 5}},
          {5, {4}},
      };
  const auto neighbors = [&](std::int64_t node) -> const auto& {
    return connections.at(node);
  };
  expect_eq(dijkstra(std::int64_t{1}, 5, neighbors),
            std::optional<std::int64_t>{3});

  const auto grid = Grid<>::from("S.#..\n"
                                 "..#..\n"
                                 ".###.\n"
                                 "....E\n");
  const auto walkable = [&](Coordinate at) {
    return grid.walkable_neighbors(at, '#');
  };
  expect_eq(dijkstra(*grid.find('S'), *grid.find('E'), walkable),
            std::optional<std::int64_t>{7});
}

[[=test]] void dijkstra_zero_weight_and_unsigned() {
  using Edge = WeightedEdge<int, std::size_t>;
  const auto graph = std::unordered_map<int, std::vector<Edge>>{
      {0, {{0, 0UZ}, {1, 0UZ}}},
      {1, {{0, 0UZ}, {2, 0UZ}}},
      {2, {{1, 0UZ}, {3, 2UZ}}},
      {3, {}},
  };
  const auto adjacent = [&](int node) -> const auto& { return graph.at(node); };

  const auto result = dijkstra(0, adjacent);
  expect_eq(result.distance_to(3), std::optional{2UZ});
  assert_false(result.previous.contains(0));
  expect_eq(result.previous.at(1), std::unordered_set<int>{0});
  expect_eq(result.previous.at(2), std::unordered_set<int>{1});
  expect_eq(result.path_to(3), (std::vector<int>{0, 1, 2, 3}));

  const auto diamond = std::unordered_map<int, std::vector<Edge>>{
      {0, {{1, 0UZ}, {2, 0UZ}}},
      {1, {{3, 0UZ}}},
      {2, {{3, 0UZ}}},
      {3, {}},
  };
  const auto diamond_result =
      dijkstra(0, [&](int node) -> const auto& { return diamond.at(node); });
  expect_eq(diamond_result.previous.at(3), (std::unordered_set<int>{1, 2}));

  // Either 0->1->3 or 0->2->3: both are shortest.
  const auto diamond_path = diamond_result.path_to(3);
  expect_eq(diamond_path.size(), 3UZ);
  expect_eq(diamond_path.front(), 0);
  expect_eq(diamond_path.back(), 3);
}

[[=test]] void astar_grid_and_weighted() {
  const auto grid = Grid<>::from("S.#..\n"
                                 "..#..\n"
                                 ".###.\n"
                                 "....E\n");
  const auto start = *grid.find('S');
  const auto goal  = *grid.find('E');
  const auto walkable = [&](Coordinate at) {
    return grid.walkable_neighbors(at, '#');
  };
  const auto manhattan = [&](Coordinate at) {
    return at.manhattan_distance(goal);
  };
  expect_eq(astar(start, goal, walkable, manhattan),
            std::optional<std::int64_t>{7});
  expect_eq(astar(start, [&](Coordinate at) { return at == goal; }, walkable,
                  manhattan),
            std::optional<std::int64_t>{7});

  using Edge = WeightedEdge<int, int>;
  const auto graph = std::unordered_map<int, std::vector<Edge>>{
      {0, {{1, 4}, {2, 1}}},
      {1, {{3, 1}}},
      {2, {{1, 2}, {3, 5}}},
      {3, {}},
  };
  const auto adjacent = [&](int node) -> const auto& { return graph.at(node); };
  const auto zero_h   = [](int /*node*/) { return 0; };
  expect_eq(astar(0, 3, adjacent, zero_h), std::optional{4});
  expect_eq(astar(0, 99, adjacent, zero_h), std::optional<int>{std::nullopt});

  // Optional heuristic returning nullopt prunes nodes.
  const auto prune_node_2 = [](int node) -> std::optional<int> {
    if (node == 2) return std::nullopt;
    return 0;
  };
  expect_eq(astar(0, 3, adjacent, prune_node_2), std::optional{5});
}

consteval { register_tests(); }

// clang-format on

}  // namespace Utils::Tests
