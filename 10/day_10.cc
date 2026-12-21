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
#include <mdspan>
#include <optional>
#include <queue>
#include <ranges>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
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

inline constexpr auto DIRECTIONS      = Utils::Direction::ALL.size();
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

using StepTable        = std::vector<std::array<std::uint16_t, DIRECTIONS>>;
using PredecessorTable = std::vector<std::array<Predecessors, DIRECTIONS>>;

struct Maze {
  std::uint16_t start{};
  std::uint16_t goal{};
  StepTable step;
  PredecessorTable predecessors;
  std::vector<std::uint16_t> distance_to_goal;

  [[nodiscard]] auto size() const -> std::size_t { return step.size(); }
};

struct PairTable {
  std::size_t first{};
  std::size_t second{};
  std::size_t first_size{};
  std::size_t second_size{};
  std::vector<std::uint16_t> distances;

  [[nodiscard]] auto distance(const State& state) const -> std::uint16_t {
    const auto table = std::mdspan{distances.data(), first_size, second_size};
    return table[state.positions[first], state.positions[second]];
  }
};

using NeighborStates = std::inplace_vector<State, DIRECTIONS>;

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

// In breadth-first order from the robot, so the robot's cell is number 0
[[nodiscard]] auto reachable_cells(const Utils::Grid<char>& grid,
                                   Utils::Coordinate robot)
    -> std::vector<Utils::Coordinate> {
  auto cells = std::vector<Utils::Coordinate>{robot};
  auto seen  = std::unordered_set<Utils::Coordinate>{robot};
  for (auto index = std::size_t{}; index < cells.size(); ++index) {
    for (const auto next : grid.walkable_neighbors(cells[index], '#')) {
      if (seen.insert(next).second) cells.push_back(next);
    }
  }
  return cells;
}

// The cell each move leads to; a robot facing a wall stays where it is
[[nodiscard]] auto step_table(const std::vector<Utils::Coordinate>& cells)
    -> StepTable {
  auto cell_ids = std::unordered_map<Utils::Coordinate, std::uint16_t>{};
  for (const auto index : std::views::indices(cells.size())) {
    cell_ids.emplace(cells[index], static_cast<std::uint16_t>(index));
  }

  auto steps = StepTable(cells.size());
  for (const auto index : std::views::indices(cells.size())) {
    for (auto&& [target, offset] :
         std::views::zip(steps[index], Utils::Direction::ALL)) {
      const auto found = cell_ids.find(cells[index] + offset);
      target = found != cell_ids.end() ? found->second
                                       : static_cast<std::uint16_t>(index);
    }
  }
  return steps;
}

[[nodiscard]] auto predecessor_table(const StepTable& steps)
    -> PredecessorTable {
  auto predecessors = PredecessorTable(steps.size());
  for (const auto cell : std::views::indices(steps.size())) {
    for (const auto direction : std::views::indices(DIRECTIONS)) {
      predecessors[steps[cell][direction]][direction].push_back(
          static_cast<std::uint16_t>(cell));
    }
  }
  return predecessors;
}

[[nodiscard]] auto distances_to(std::uint16_t goal,
                                const PredecessorTable& predecessors)
    -> std::vector<std::uint16_t> {
  auto distances = std::vector<std::uint16_t>(predecessors.size(), UNREACHABLE);
  auto queue     = std::queue<std::uint16_t>{};
  distances[goal] = 0;
  queue.push(goal);
  while (not queue.empty()) {
    const auto current = queue.front();
    queue.pop();
    const auto next_distance =
        static_cast<std::uint16_t>(distances[current] + 1);
    for (const auto& predecessors_in_direction : predecessors[current]) {
      for (const auto predecessor : predecessors_in_direction) {
        if (distances[predecessor] == UNREACHABLE) {
          distances[predecessor] = next_distance;
          queue.push(predecessor);
        }
      }
    }
  }
  return distances;
}

[[nodiscard]] auto build_maze(const Utils::Grid<char>& grid,
                              Utils::Coordinate robot) -> Maze {
  const auto cells = reachable_cells(grid, robot);
  contract_assert(cells.size() < UNREACHABLE);
  const auto shelter = std::ranges::find_if(
      cells, [&](Utils::Coordinate at) { return grid[at] == 'S'; });
  contract_assert(shelter != cells.end());

  const auto goal       = static_cast<std::uint16_t>(shelter - cells.begin());
  auto step             = step_table(cells);
  auto predecessors     = predecessor_table(step);
  auto distance_to_goal = distances_to(goal, predecessors);
  return Maze{
      .start            = 0,
      .goal             = goal,
      .step             = std::move(step),
      .predecessors     = std::move(predecessors),
      .distance_to_goal = std::move(distance_to_goal),
  };
}

[[nodiscard]] auto build_pair_table(std::size_t first_index,
                                    std::size_t second_index, const Maze& first,
                                    const Maze& second) -> PairTable {
  auto distances =
      std::vector<std::uint16_t>(first.size() * second.size(), UNREACHABLE);
  const auto table = std::mdspan{distances.data(), first.size(), second.size()};

  auto queue = std::queue<std::pair<std::uint16_t, std::uint16_t>>{};
  table[first.goal, second.goal] = 0;
  queue.emplace(first.goal, second.goal);

  while (not queue.empty()) {
    const auto [first_cell, second_cell] = queue.front();
    queue.pop();
    const auto next_distance =
        static_cast<std::uint16_t>(table[first_cell, second_cell] + 1);

    for (const auto direction : std::views::indices(DIRECTIONS)) {
      for (const auto first_predecessor :
           first.predecessors[first_cell][direction]) {
        for (const auto second_predecessor :
             second.predecessors[second_cell][direction]) {
          auto& cell = table[first_predecessor, second_predecessor];
          if (cell == UNREACHABLE) {
            cell = next_distance;
            queue.emplace(first_predecessor, second_predecessor);
          }
        }
      }
    }
  }

  return PairTable{
      .first       = first_index,
      .second      = second_index,
      .first_size  = first.size(),
      .second_size = second.size(),
      .distances   = std::move(distances),
  };
}

[[nodiscard]] auto build_pair_tables(const std::vector<Maze>& mazes)
    -> std::vector<PairTable> {
  auto pair_tables = std::vector<PairTable>{};
  for (const auto first : std::views::indices(mazes.size())) {
    for (const auto second : std::views::iota(first + 1, mazes.size())) {
      if (mazes[first].size() * mazes[second].size() <= MAX_PAIR_STATES) {
        pair_tables.push_back(
            build_pair_table(first, second, mazes[first], mazes[second]));
      }
    }
  }
  return pair_tables;
}

[[nodiscard]] auto minimum_synchronized_moves(const Utils::Grid<char>& grid)
    -> std::int64_t {
  const auto robots = grid.find_all('@');
  contract_assert(not robots.empty() and robots.size() <= MAX_ROBOTS);

  const auto mazes = robots  //
                     | std::views::transform([&](Utils::Coordinate robot) {
                         return build_maze(grid, robot);
                       })  //
                     | std::ranges::to<std::vector>();

  auto start = State{};
  auto goal  = State{};
  for (auto&& [start_pos, goal_pos, maze] :
       std::views::zip(start.positions, goal.positions, mazes)) {
    start_pos = maze.start;
    goal_pos  = maze.goal;
  }

  const auto pair_tables = build_pair_tables(mazes);

  const auto adjacent = [&](const State& state) -> NeighborStates {
    auto neighbors = NeighborStates{};
    for (const auto direction : std::views::indices(DIRECTIONS)) {
      auto next = state;
      for (auto&& [next_pos, current_pos, maze] :
           std::views::zip(next.positions, state.positions, mazes)) {
        next_pos = maze.step[current_pos][direction];
      }
      if (next != state) neighbors.push_back(next);
    }
    return neighbors;
  };

  // Each robot alone, and each pair with a table, needs at least this many
  // moves
  const auto heuristic =
      [&](const State& state) -> std::optional<std::int64_t> {
    const auto robot_distances =
        std::views::zip(mazes, state.positions)  //
        | std::views::transform(
              Utils::uncurry([](const Maze& maze, std::uint16_t position) {
                return maze.distance_to_goal[position];
              }));
    const auto pair_distances =
        pair_tables  //
        | std::views::transform(
              [&](const PairTable& table) { return table.distance(state); });

    const auto max_distance =
        std::ranges::max(std::views::concat(robot_distances, pair_distances));
    if (max_distance == UNREACHABLE) return std::nullopt;
    return max_distance;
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
