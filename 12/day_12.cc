//
// int2str's Advent of Code 2026 - Day 12: Unfathomable Workshop
// https://adventofcode.com/2026/day/12
//

#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
#include <inplace_vector>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/coordinate.hh"
#include "utils/dijkstra.hh"
#include "utils/grid.hh"
#include "utils/input.hh"

namespace Day12 {

enum class Side : std::uint8_t { North, East, South, West };

inline constexpr auto ALL_SIDES =
    std::array{Side::North, Side::East, Side::South, Side::West};

[[nodiscard]] constexpr auto side_index(Side side) noexcept -> std::size_t {
  return static_cast<std::size_t>(std::to_underlying(side));
}

[[nodiscard]] constexpr auto opposite_side(Side side) noexcept -> Side {
  switch (side) {
    case Side::North:
      return Side::South;
    case Side::East:
      return Side::West;
    case Side::South:
      return Side::North;
    case Side::West:
      return Side::East;
  }
  std::unreachable();
}

[[nodiscard]] constexpr auto side_direction(Side side) noexcept
    -> Utils::Coordinate {
  switch (side) {
    case Side::North:
      return Utils::Direction::UP;
    case Side::East:
      return Utils::Direction::RIGHT;
    case Side::South:
      return Utils::Direction::DOWN;
    case Side::West:
      return Utils::Direction::LEFT;
  }
  std::unreachable();
}

[[nodiscard]] constexpr auto portal_coordinate(const Utils::Grid<char>& grid,
                                               Side side) noexcept
    -> Utils::Coordinate {
  switch (side) {
    case Side::North:
      return {grid.width() / 2, 0};
    case Side::East:
      return {grid.width() - 1, grid.height() / 2};
    case Side::South:
      return {grid.width() / 2, grid.height() - 1};
    case Side::West:
      return {0, grid.height() / 2};
  }
  std::unreachable();
}

struct Room {
  Utils::Grid<char> recursive;
  Utils::Grid<char> mundane;
};

using Rooms = std::unordered_map<char, Room>;

struct PortalDistances {
  std::array<std::array<std::optional<std::int64_t>, 4>, 4> matrix{};

  [[nodiscard]] constexpr auto operator[](Side from, Side to) const noexcept
      -> std::optional<std::int64_t> {
    return matrix[side_index(from)][side_index(to)];
  }

  [[nodiscard]] constexpr auto operator[](Side from, Side to) noexcept
      -> std::optional<std::int64_t>& {
    return matrix[side_index(from)][side_index(to)];
  }
};

using LayerDistances = std::unordered_map<char, PortalDistances>;

struct PortalNode {
  Utils::Coordinate coordinate;
  Side side;

  [[nodiscard]] constexpr auto operator==(const PortalNode&) const
      -> bool = default;
};

}  // namespace Day12

template <>
struct std::hash<Day12::PortalNode> {
  [[nodiscard]] constexpr auto operator()(
      const Day12::PortalNode& node) const noexcept -> std::size_t {
    const auto coordinate_hash =
        std::hash<Utils::Coordinate>{}(node.coordinate);
    const auto side_hash = Day12::side_index(node.side);
    return coordinate_hash ^
           (side_hash + 0x9e3779b97f4a7c15UZ + (coordinate_hash << 6U) +
            (coordinate_hash >> 2U));
  }
};

namespace Day12 {

using PortalEdge  = Utils::WeightedEdge<PortalNode, std::int64_t>;
using PortalEdges = std::inplace_vector<PortalEdge, 4>;

[[nodiscard]] constexpr auto parse_room_name(std::string_view header) -> char {
  constexpr auto PREFIX = std::string_view{"Room \""};
  constexpr auto SUFFIX = std::string_view{"\":"};
  if (header.size() != PREFIX.size() + 1 + SUFFIX.size() or
      not header.starts_with(PREFIX) or not header.ends_with(SUFFIX)) {
    throw std::invalid_argument(
        std::format("Invalid room header ({})", header));
  }
  return header[PREFIX.size()];
}

[[nodiscard]] auto parse_rooms(std::string_view input) -> Rooms {
  const auto trim_newlines = [](std::string_view text) {
    while (text.starts_with('\n') or text.starts_with('\r')) {
      text.remove_prefix(1);
    }
    return Utils::trimmed(text);
  };
  const auto non_empty = [](std::string_view text) { return not text.empty(); };

  const auto sections = Utils::blocks(input)                    //
                        | std::views::transform(trim_newlines)  //
                        | std::views::filter(non_empty)         //
                        | std::ranges::to<std::vector>();

  if (sections.size() % 3 != 0) {
    throw std::invalid_argument(std::format(
        "Expected multiples of 3 sections, got {}", sections.size()));
  }

  const auto to_entry = [](auto chunk) {
    return std::pair{
        parse_room_name(chunk[0]),
        Room{
            .recursive = Utils::Grid<>::from(chunk[1]),
            .mundane   = Utils::Grid<>::from(chunk[2]),
        },
    };
  };

  return sections                           //
         | std::views::chunk(3)             //
         | std::views::transform(to_entry)  //
         | std::ranges::to<Rooms>();
}

[[nodiscard]] auto compute_mundane_distances(const Room& room)
    -> PortalDistances {
  const auto& grid    = room.mundane;
  const auto walkable = [&](Utils::Coordinate position) {
    return position.neighbors4()  //
           | std::views::filter([&](Utils::Coordinate next) {
               return grid.get(next, '#') != '#';
             });
  };

  auto distances = PortalDistances{};
  for (const auto start_side : ALL_SIDES) {
    const auto start_position = portal_coordinate(grid, start_side);
    const auto result         = Utils::dijkstra(start_position, walkable);
    for (const auto end_side : ALL_SIDES) {
      distances[start_side, end_side] =
          result.distanceTo(portal_coordinate(grid, end_side));
    }
  }
  return distances;
}

[[nodiscard]] auto compute_expanded_distances(
    const Room& room, const LayerDistances& inner_distances)
    -> PortalDistances {
  const auto& grid = room.recursive;

  const auto adjacent = [&](const PortalNode& node) -> PortalEdges {
    auto edges = PortalEdges{};

    const auto& room_distances = inner_distances.at(grid[node.coordinate]);
    for (const auto exit_side : ALL_SIDES) {
      if (exit_side == node.side) continue;
      if (const auto travel = room_distances[node.side, exit_side]) {
        edges.push_back(PortalEdge{
            .target =
                PortalNode{.coordinate = node.coordinate, .side = exit_side},
            .weight = *travel,
        });
      }
    }

    const auto neighbor_coordinate =
        node.coordinate + side_direction(node.side);
    if (grid.contains(neighbor_coordinate)) {
      edges.push_back(PortalEdge{
          .target = PortalNode{.coordinate = neighbor_coordinate,
                               .side       = opposite_side(node.side)},
          .weight = 1,
      });
    }

    return edges;
  };

  auto distances = PortalDistances{};
  for (const auto start_side : ALL_SIDES) {
    const auto start_node = PortalNode{
        .coordinate = portal_coordinate(grid, start_side),
        .side       = start_side,
    };
    const auto result = Utils::dijkstra(start_node, adjacent);
    for (const auto end_side : ALL_SIDES) {
      const auto end_node = PortalNode{
          .coordinate = portal_coordinate(grid, end_side),
          .side       = end_side,
      };
      distances[start_side, end_side] = result.distanceTo(end_node);
    }
  }
  return distances;
}

[[nodiscard]] auto compute_layer_distances(const Rooms& rooms, int depth)
    -> LayerDistances {
  auto current_layer = LayerDistances{};
  for (const auto& [room_name, room] : rooms) {
    current_layer.emplace(room_name, compute_mundane_distances(room));
  }

  for ([[maybe_unused]] const auto layer : std::views::iota(0, depth)) {
    auto next_layer = LayerDistances{};
    for (const auto& [room_name, room] : rooms) {
      next_layer.emplace(room_name,
                         compute_expanded_distances(room, current_layer));
    }
    current_layer = std::move(next_layer);
  }

  return current_layer;
}

[[nodiscard]] auto part1(std::string_view input, int depth = 9)
    -> std::int64_t {
  const auto rooms     = parse_rooms(input);
  const auto distances = compute_layer_distances(rooms, depth);
  return distances.at('T')[Side::West, Side::East].value();
}

}  // namespace Day12

namespace Day12::Unfathomable_Workshop {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = {
#embed "sample.txt" suffix(, )
    '\0'};

[[=test]] void sample() {
  expect_eq(part1(SAMPLE), 19472200);
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  expect_eq(part1(INPUT), 856517188256424);
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day12::Unfathomable_Workshop
