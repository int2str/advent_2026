//
// int2str's Advent of Code 2026 - Day 6: Obscured Airfield
// https://adventofcode.com/2026/day/6
//

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/coordinate.hh"
#include "utils/dijkstra.hh"
#include "utils/grid.hh"
#include "utils/input.hh"

namespace Day06 {

using Connections = std::unordered_map<int64_t, std::unordered_set<int64_t>>;

[[nodiscard]] constexpr auto parse_connections(std::string_view input)
    -> Connections {
  auto connections = std::unordered_map<int64_t, std::unordered_set<int64_t>>{};

  for (const auto line : Utils::lines(input)) {
    const auto values = Utils::numbers<int64_t>(line);
    if (values.size() < 2) {
      throw std::invalid_argument("Expected at least two numbers per line");
    }

    const auto from = values.front();
    for (const auto to : values | std::views::drop(1)) {
      connections[from].insert(to);
      connections[to].insert(from);
    }
  }

  return connections;
}

[[nodiscard]] constexpr auto find_corners(const Connections& connections)
    -> std::vector<int64_t> {
  const auto two_connections = [](const auto& entry) {
    return entry.second.size() == 2;
  };
  return connections                            //
         | std::views::filter(two_connections)  //
         | std::views::keys                     //
         | std::ranges::to<std::vector>();
}

[[nodiscard]] constexpr auto find_center(const Connections& connections)
    -> std::int64_t {
  const auto neighbors = [&](std::int64_t node) -> const auto& {
    return connections.at(node);
  };

  const auto corners = find_corners(connections);

  const auto corner_distances =
      corners  //
      | std::views::transform([&](std::int64_t corner) {
          return Utils::dijkstra(corner, neighbors).distances;
        })  //
      | std::ranges::to<std::vector>();

  const auto is_center = [&](std::int64_t node) {
    const auto expected = corner_distances.front().at(node);
    return std::ranges::all_of(corner_distances, [&](const auto& distances) {
      return distances.at(node) == expected;
    });
  };

  const auto nodes  = connections | std::views::keys;
  const auto center = std::ranges::find_if(nodes, is_center);
  if (center == nodes.end()) {
    throw std::runtime_error("No center node found");
  }

  return *center;
}

[[nodiscard]] constexpr auto part1(std::string_view input) -> std::int64_t {
  const auto connections = parse_connections(input);
  return find_center(connections);
}

struct Calibration {
  Utils::Coordinate light_1;
  Utils::Coordinate light_2;
  Utils::Coordinate light_3;
};

inline constexpr auto INPUT_CALIBRATION = Calibration{
    .light_1 = {47, 30},
    .light_2 = {29, 59},
    .light_3 = {56, 35},
};

// This heavily relies on the fact that the grid we're building is a rectangle
// and is fully connected (not sparse).
[[nodiscard]] constexpr auto trace_edge(const Connections& connections,
                                        std::int64_t corner,
                                        std::int64_t first_step)
    -> std::vector<std::int64_t> {
  auto edge = std::vector<std::int64_t>{corner, first_step};
  while (connections.at(edge.back()).size() != 2) {
    const auto previous   = edge[edge.size() - 2];
    const auto& neighbors = connections.at(edge.back());
    const auto next = std::ranges::find_if(neighbors, [&](std::int64_t node) {
      return node != previous and connections.at(node).size() <= 3;
    });
    if (next == neighbors.end()) {
      throw std::runtime_error("Broken grid edge");
    }
    edge.push_back(*next);
  }
  return edge;
}

[[nodiscard]] constexpr auto find_common_unplaced(
    const Connections& connections, std::int64_t left, std::int64_t above,
    const std::unordered_set<std::int64_t>& placed) -> std::int64_t {
  const auto& left_neighbors  = connections.at(left);
  const auto& above_neighbors = connections.at(above);
  const auto match =
      std::ranges::find_if(left_neighbors, [&](std::int64_t node) {
        return not placed.contains(node) and above_neighbors.contains(node);
      });
  if (match == left_neighbors.end()) {
    throw std::runtime_error("Missing common grid neighbor");
  }
  return *match;
}

[[nodiscard]] constexpr auto build_grid(const Connections& connections)
    -> Utils::Grid<std::int64_t> {
  const auto corners = find_corners(connections);
  if (corners.empty()) {
    throw std::runtime_error("No corner nodes found");
  }

  const auto origin = corners.front();
  const auto origin_neighbors =
      connections.at(origin) | std::ranges::to<std::vector>();
  const auto top_row     = trace_edge(connections, origin, origin_neighbors[0]);
  const auto left_column = trace_edge(connections, origin, origin_neighbors[1]);

  const auto width  = static_cast<int>(top_row.size());
  const auto height = static_cast<int>(left_column.size());
  auto grid         = Utils::Grid<std::int64_t>{width, height};
  auto placed       = std::unordered_set<std::int64_t>{};

  for (const auto x : std::views::iota(0, width)) {
    grid[x, 0] = top_row[static_cast<std::size_t>(x)];
    placed.insert(grid[x, 0]);
  }

  for (const auto y : std::views::iota(1, height)) {
    grid[0, y] = left_column[static_cast<std::size_t>(y)];
    placed.insert(grid[0, y]);
  }

  for (const auto y : std::views::iota(1, height)) {
    for (const auto x : std::views::iota(1, width)) {
      const auto node = find_common_unplaced(connections, grid[x - 1, y],
                                             grid[x, y - 1], placed);
      grid[x, y]      = node;
      placed.insert(node);
    }
  }

  contract_assert(placed.size() == connections.size());
  return grid;
}

[[nodiscard]] constexpr auto orient(Utils::Coordinate delta, int transform)
    -> Utils::Coordinate {
  if (transform >= 4) delta.x = -delta.x;
  for ([[maybe_unused]] const auto step : std::views::iota(0, transform % 4)) {
    delta = delta.rotatedClockwise();
  }
  return delta;
}

[[nodiscard]] constexpr auto find_orientation(Utils::Coordinate position_1,
                                              Utils::Coordinate position_2,
                                              Utils::Coordinate position_3,
                                              Calibration calibration) -> int {
  const auto delta_12        = position_2 - position_1;
  const auto delta_13        = position_3 - position_1;
  const auto target_delta_12 = calibration.light_2 - calibration.light_1;
  const auto target_delta_13 = calibration.light_3 - calibration.light_1;

  const auto transforms = std::views::iota(0, 8);
  const auto match      = std::ranges::find_if(transforms, [&](int transform) {
    return orient(delta_12, transform) == target_delta_12 and
           orient(delta_13, transform) == target_delta_13;
  });
  if (match == transforms.end()) {
    throw std::runtime_error("No valid grid orientation found");
  }
  return *match;
}

[[nodiscard]] constexpr auto part2(std::string_view input,
                                   Calibration calibration = INPUT_CALIBRATION,
                                   std::int64_t target     = 2026)
    -> Utils::Coordinate {
  const auto connections = parse_connections(input);
  const auto grid        = build_grid(connections);

  const auto position_1      = grid.find(1).value();
  const auto position_2      = grid.find(2).value();
  const auto position_3      = grid.find(3).value();
  const auto target_position = grid.find(target).value();

  const auto transform =
      find_orientation(position_1, position_2, position_3, calibration);
  return calibration.light_1 + orient(target_position - position_1, transform);
}

}  // namespace Day06

namespace Day06::Obscured_Airfield {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = {
  "7-8\n"
  "6-9,8\n"
  "1-4,6\n"
  "5-7,6,2\n"
  "9-2,4\n"
  "3-1\n"
  "8-3\n"};

[[=test]] void sample() {
  constexpr auto SAMPLE_CALIBRATION = Calibration{
      .light_1 = {11, 20},
      .light_2 = {10, 22},
      .light_3 = {12, 20},
  };
  expect_eq(part1(SAMPLE), 6);
  expect_eq(part2(SAMPLE, SAMPLE_CALIBRATION, 7), (Utils::Coordinate{12, 22}));
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  expect_eq(part1(INPUT), 551);
  expect_eq(part2(INPUT), (Utils::Coordinate{41,53}));
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day06::Obscured_Airfield
