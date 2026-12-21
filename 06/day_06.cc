//
// int2str's Advent of Code 2026 - Day 6: Obscured Airfield
// https://adventofcode.com/2026/day/6
//

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/coordinate.hh"
#include "utils/grid.hh"
#include "utils/input.hh"

namespace Day06 {

using Connections = std::unordered_map<int64_t, std::unordered_set<int64_t>>;

[[nodiscard]] auto parse_connections(std::string_view input) -> Connections {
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

[[nodiscard]] auto find_corners(const Connections& connections)
    -> std::vector<int64_t> {
  const auto two_connections = [](const auto& entry) {
    return entry.second.size() == 2;
  };
  return connections                            //
         | std::views::filter(two_connections)  //
         | std::views::keys                     //
         | std::ranges::to<std::vector>();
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
[[nodiscard]] auto trace_edge(const Connections& connections,
                              std::int64_t corner, std::int64_t first_step)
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

[[nodiscard]] auto find_common_unplaced(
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

[[nodiscard]] auto build_grid(const Connections& connections)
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

[[nodiscard]] auto part1(std::string_view input) -> std::int64_t {
  const auto grid = build_grid(parse_connections(input));
  contract_assert(grid.width() % 2 == 1 and grid.height() % 2 == 1);
  return grid[grid.width() / 2, grid.height() / 2];
}

struct Orientation {
  bool mirrored{};
  int quarter_turns{};

  [[nodiscard]] constexpr auto apply(Utils::Coordinate delta) const
      -> Utils::Coordinate {
    if (mirrored) delta.x = -delta.x;
    for ([[maybe_unused]] const auto turn :
         std::views::iota(0, quarter_turns)) {
      delta = delta.rotated_clockwise();
    }
    return delta;
  }
};

[[nodiscard]] constexpr auto find_orientation(Calibration grid_lights,
                                              Calibration calibration)
    -> Orientation {
  const auto maps_onto_calibration = [&](Orientation orientation) {
    return orientation.apply(grid_lights.light_2 - grid_lights.light_1) ==
               calibration.light_2 - calibration.light_1 and
           orientation.apply(grid_lights.light_3 - grid_lights.light_1) ==
               calibration.light_3 - calibration.light_1;
  };
  const auto to_orientation = [](const auto& mirrored_and_turns) {
    return std::make_from_tuple<Orientation>(mirrored_and_turns);
  };

  const auto orientations =
      std::views::cartesian_product(std::array{false, true},
                                    std::views::iota(0, 4))  //
      | std::views::transform(to_orientation);
  const auto match = std::ranges::find_if(orientations, maps_onto_calibration);
  if (match == orientations.end()) {
    throw std::runtime_error("No valid grid orientation found");
  }
  return *match;
}

[[nodiscard]] auto part2(std::string_view input,
                         Calibration calibration = INPUT_CALIBRATION,
                         std::int64_t target     = 2026) -> Utils::Coordinate {
  const auto grid        = build_grid(parse_connections(input));
  const auto position_of = [&](std::int64_t node) {
    return grid.find(node).value();
  };

  const auto grid_lights = Calibration{
      .light_1 = position_of(1),
      .light_2 = position_of(2),
      .light_3 = position_of(3),
  };
  const auto orientation = find_orientation(grid_lights, calibration);
  return calibration.light_1 +
         orientation.apply(position_of(target) - grid_lights.light_1);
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
