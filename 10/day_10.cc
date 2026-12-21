//
// int2str's Advent of Code 2026 - Day 10: Icy Expanse
// https://adventofcode.com/2026/day/10
//

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <inplace_vector>
#include <limits>
#include <optional>
#include <queue>
#include <ranges>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/algorithm.hh"
#include "utils/astar.hh"
#include "utils/coordinate.hh"
#include "utils/dijkstra.hh"
#include "utils/grid.hh"
#include "utils/hash.hh"
#include "utils/input.hh"

namespace Day10 {

inline constexpr auto MAX_ROBOTS      = std::size_t{16};
inline constexpr auto MAX_PAIR_STATES = std::size_t{25'000};
inline constexpr auto UNREACHABLE = std::numeric_limits<std::uint16_t>::max();

struct State {
  std::array<std::uint16_t, MAX_ROBOTS> positions{};

  [[nodiscard]] constexpr auto operator==(const State&) const -> bool = default;
};

}  // namespace Day10

template <>
struct std::hash<Day10::State> {
  [[nodiscard]] auto operator()(const Day10::State& state) const noexcept
      -> std::size_t {
    return std::ranges::fold_left(state.positions, std::size_t{},
                                  Utils::hash_combine);
  }
};

namespace Day10 {

using Predecessors = std::inplace_vector<std::uint16_t, 2>;

struct Maze {
  std::uint16_t start{};
  std::uint16_t goal{};
  std::vector<std::array<std::uint16_t, 4>> step;
  std::vector<std::array<Predecessors, 4>> predecessors;
  std::vector<std::uint16_t> distance_to_goal;

  [[nodiscard]] auto size() const -> std::size_t { return step.size(); }
};

struct PairTable {
  std::size_t first{};
  std::size_t second{};
  std::size_t second_size{};
  std::vector<std::uint16_t> distances;

  [[nodiscard]] auto distance(const State& state) const -> std::uint16_t {
    return distances[(static_cast<std::size_t>(state.positions[first]) *
                      second_size) +
                     static_cast<std::size_t>(state.positions[second])];
  }
};

using NeighborStates = std::inplace_vector<State, 4>;

[[nodiscard]] constexpr auto parse_grids(std::string_view input)
    -> std::vector<Utils::Grid<char>> {
  const auto to_grid = [](std::string_view block) {
    return Utils::Grid<>::from(block);
  };
  return Utils::blocks(input)              //
         | std::views::transform(to_grid)  //
         | std::ranges::to<std::vector>();
}

[[nodiscard]] auto minimum_moves(const Utils::Grid<char>& grid)
    -> std::int64_t {
  const auto walkable = [&](Utils::Coordinate at) {
    return grid.walkable_neighbors(at, '#');
  };
  const auto is_shelter = [&](Utils::Coordinate at) { return grid[at] == 'S'; };

  return Utils::sum(
      grid.find_all('@')  //
      | std::views::transform([&](Utils::Coordinate robot) {
          return Utils::dijkstra(robot, is_shelter, walkable).value();
        }));
}

[[nodiscard]] auto build_maze(const Utils::Grid<char>& grid,
                              Utils::Coordinate robot) -> Maze {
  auto cells    = std::vector<Utils::Coordinate>{robot};
  auto cell_ids = std::unordered_map<Utils::Coordinate, std::uint16_t>{
      {robot, std::uint16_t{0}},
  };

  auto goal = UNREACHABLE;
  for (auto index = std::size_t{}; index < cells.size(); ++index) {
    const auto at = cells[index];
    if (grid[at] == 'S') goal = static_cast<std::uint16_t>(index);
    for (const auto next : grid.walkable_neighbors(at, '#')) {
      if (cell_ids.try_emplace(next, static_cast<std::uint16_t>(cells.size()))
              .second) {
        cells.push_back(next);
      }
    }
  }
  contract_assert(goal != UNREACHABLE);

  const auto cell_count = cells.size();
  auto maze             = Maze{
      .start            = 0,
      .goal             = goal,
      .step             = std::vector<std::array<std::uint16_t, 4>>(cell_count),
      .predecessors     = std::vector<std::array<Predecessors, 4>>(cell_count),
      .distance_to_goal = std::vector<std::uint16_t>(cell_count, UNREACHABLE),
  };

  for (const auto [index, at] : std::views::enumerate(cells)) {
    const auto id = static_cast<std::uint16_t>(index);
    for (const auto [direction, offset] :
         std::views::enumerate(Utils::Direction::ALL)) {
      const auto found = cell_ids.find(at + offset);
      const auto next  = found != cell_ids.end() ? found->second : id;
      maze.step[static_cast<std::size_t>(id)]
               [static_cast<std::size_t>(direction)] = next;
      maze.predecessors[next][static_cast<std::size_t>(direction)].push_back(
          id);
    }
  }

  auto queue                  = std::queue<std::uint16_t>{};
  maze.distance_to_goal[goal] = 0;
  queue.push(goal);
  while (not queue.empty()) {
    const auto current = queue.front();
    queue.pop();
    const auto next_distance =
        static_cast<std::uint16_t>(maze.distance_to_goal[current] + 1);
    for (const auto& predecessors : maze.predecessors[current]) {
      for (const auto predecessor : predecessors) {
        if (maze.distance_to_goal[predecessor] == UNREACHABLE) {
          maze.distance_to_goal[predecessor] = next_distance;
          queue.push(predecessor);
        }
      }
    }
  }

  return maze;
}

[[nodiscard]] auto build_pair_table(std::size_t first_index,
                                    std::size_t second_index, const Maze& first,
                                    const Maze& second) -> PairTable {
  const auto second_size = second.size();
  auto distances =
      std::vector<std::uint16_t>(first.size() * second_size, UNREACHABLE);

  const auto index_of = [second_size](std::uint16_t first_cell,
                                      std::uint16_t second_cell) {
    return (static_cast<std::size_t>(first_cell) * second_size) +
           static_cast<std::size_t>(second_cell);
  };

  auto queue = std::queue<std::pair<std::uint16_t, std::uint16_t>>{};
  distances[index_of(first.goal, second.goal)] = 0;
  queue.emplace(first.goal, second.goal);

  while (not queue.empty()) {
    const auto [first_cell, second_cell] = queue.front();
    queue.pop();
    const auto next_distance = static_cast<std::uint16_t>(
        distances[index_of(first_cell, second_cell)] + 1);

    for (const auto direction : std::views::iota(0UZ, 4UZ)) {
      for (const auto first_predecessor :
           first.predecessors[first_cell][direction]) {
        for (const auto second_predecessor :
             second.predecessors[second_cell][direction]) {
          const auto index = index_of(first_predecessor, second_predecessor);
          if (distances[index] == UNREACHABLE) {
            distances[index] = next_distance;
            queue.emplace(first_predecessor, second_predecessor);
          }
        }
      }
    }
  }

  return PairTable{
      .first       = first_index,
      .second      = second_index,
      .second_size = second_size,
      .distances   = distances,
  };
}

[[nodiscard]] auto minimum_synchronized_moves(const Utils::Grid<char>& grid)
    -> std::int64_t {
  const auto robots = grid.find_all('@');
  contract_assert(robots.size() <= MAX_ROBOTS);

  const auto mazes = robots  //
                     | std::views::transform([&](Utils::Coordinate robot) {
                         return build_maze(grid, robot);
                       })  //
                     | std::ranges::to<std::vector>();

  auto start = State{};
  auto goal  = State{};
  for (const auto [index, maze] : std::views::enumerate(mazes)) {
    start.positions[static_cast<std::size_t>(index)] = maze.start;
    goal.positions[static_cast<std::size_t>(index)]  = maze.goal;
  }

  auto pair_tables = std::vector<PairTable>{};
  if (mazes.size() > 2) {
    for (const auto first : std::views::iota(0UZ, mazes.size())) {
      for (const auto second : std::views::iota(first + 1, mazes.size())) {
        if (mazes[first].size() * mazes[second].size() <= MAX_PAIR_STATES) {
          pair_tables.push_back(
              build_pair_table(first, second, mazes[first], mazes[second]));
        }
      }
    }
  }

  const auto adjacent = [&](const State& state) -> NeighborStates {
    auto neighbors = NeighborStates{};
    for (const auto direction : std::views::iota(0UZ, 4UZ)) {
      auto next = state;
      for (const auto robot : std::views::iota(0UZ, mazes.size())) {
        next.positions[robot] =
            mazes[robot].step[state.positions[robot]][direction];
      }
      if (next != state) neighbors.push_back(next);
    }
    return neighbors;
  };

  const auto heuristic =
      [&](const State& state) -> std::optional<std::int64_t> {
    auto bound = std::int64_t{};
    if (not pair_tables.empty()) {
      for (const auto& table : pair_tables) {
        const auto distance = table.distance(state);
        if (distance == UNREACHABLE) return std::nullopt;
        bound = std::max(bound, static_cast<std::int64_t>(distance));
      }
      return bound;
    }

    for (const auto robot : std::views::iota(0UZ, mazes.size())) {
      const auto distance =
          mazes[robot].distance_to_goal[state.positions[robot]];
      if (distance == UNREACHABLE) return std::nullopt;
      bound = std::max(bound, static_cast<std::int64_t>(distance));
    }
    return bound;
  };

  return Utils::astar(start, goal, adjacent, heuristic).value();
}

[[nodiscard]] auto part1(std::string_view input) -> std::int64_t {
  return Utils::product(parse_grids(input)  //
                        | std::views::transform(minimum_moves));
}

[[nodiscard]] auto part2(std::string_view input) -> std::int64_t {
  return Utils::product(parse_grids(input)  //
                        | std::views::transform(minimum_synchronized_moves));
}

}  // namespace Day10

namespace Day10::Icy_Expanse {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = {
  "###################\n"
  "#@#...#@....#@....#\n"
  "#.#.#.#.###.#.#####\n"
  "#...#.#.#.#.#.#...#\n"
  "#.#####.#.#.#.#.#.#\n"
  "#....S#...#S#...#S#\n"
  "###################\n" 
  "\n"
  "#########################\n"
  "#@..#.#@....#@..#.#@....#\n"
  "#.###.#.#####.#.#.#####.#\n"
  "#.....#.#...#.#.#.#.#...#\n"
  "#####.#.#.###.###.#.#.###\n"
  "#....S#....S#....S#....S#\n"
  "#########################\n"
  "\n"
  "#########################\n"
  "#@..#...#@....#.#@......#\n"
  "#.#.#.#.#.#####.#.#.#####\n"
  "#.#...#.#.#.....#.#.....#\n"
  "#.#######.#.###.#.#####.#\n"
  "#...#...#.#...#.#.#...#.#\n"
  "#.#.#.###.###.#.#.###.#.#\n"
  "#.#....S#.....#S#...#..S#\n"
  "#########################\n" };

static_assert(parse_grids(SAMPLE).size() == 3UZ and
              parse_grids(SAMPLE)[0].width() == 19 and
              parse_grids(SAMPLE)[0].height() == 7 and
              parse_grids(SAMPLE)[2].width() == 25 and
              parse_grids(SAMPLE)[2].height() == 9);

[[=test]] void sample() {
  expect_eq(part1(SAMPLE), 48384);
  expect_eq(part2(SAMPLE), 11424);
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  expect_eq(part1(INPUT), 30594170880);
  expect_eq(part2(INPUT), 594958000);
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day10::Icy_Expanse
