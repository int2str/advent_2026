//
// int2str's Advent of Code 2026 - Day 9: Peaceful Parlor
// https://adventofcode.com/2026/day/9
//

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <inplace_vector>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/algorithm.hh"
#include "utils/coordinate.hh"
#include "utils/grid.hh"

namespace Day09 {

enum Connector : std::uint8_t {
  Left    = 0x01,
  Right   = 0x02,
  Up      = 0x04,
  Down    = 0x08,
  Open    = 0x0F,
  Blocked = 0x10,
};

struct DirectionBit {
  Utils::Coordinate offset;
  std::uint8_t bit;
  std::uint8_t opposite;
};

inline constexpr auto DIRECTIONS = std::array<DirectionBit, 4>{{
    {Utils::Direction::LEFT, Connector::Left, Connector::Right},
    {Utils::Direction::RIGHT, Connector::Right, Connector::Left},
    {Utils::Direction::UP, Connector::Up, Connector::Down},
    {Utils::Direction::DOWN, Connector::Down, Connector::Up},
}};

struct Shape {
  char symbol;
  std::uint8_t connectors;
  std::int64_t cost;
};

inline constexpr auto SHAPES = std::array<Shape, 6>{{
    {'|', Connector::Up | Connector::Down, 2},
    {'-', Connector::Left | Connector::Right, 3},
    {'F', Connector::Down | Connector::Right, 5},
    {'7', Connector::Down | Connector::Left, 7},
    {'L', Connector::Up | Connector::Right, 11},
    {'J', Connector::Up | Connector::Left, 13},
}};

using ShapeOptions = std::inplace_vector<std::uint8_t, 6>;

[[nodiscard]] constexpr auto from_char(char chr) -> std::uint8_t {
  if (chr == '#') return Connector::Blocked;
  if (chr == '.') return Connector::Open;
  const auto shape = std::ranges::find(SHAPES, chr, &Shape::symbol);
  return shape != SHAPES.end() ? shape->connectors : std::uint8_t{0};
}

[[nodiscard]] constexpr auto cell_cost(std::uint8_t cell) -> std::int64_t {
  const auto shape = std::ranges::find(SHAPES, cell, &Shape::connectors);
  return shape != SHAPES.end() ? shape->cost : std::int64_t{0};
}

using Board = Utils::Grid<std::uint8_t>;

[[nodiscard]] constexpr auto position_factor(Utils::Coordinate at)
    -> std::int64_t {
  return 1 + at.y + (1000 * static_cast<std::int64_t>(at.x));
}

[[nodiscard]] constexpr auto score(const Board& board) -> std::int64_t {
  const auto to_cost = [&](Utils::Coordinate at) {
    return cell_cost(board[at]) * position_factor(at);
  };
  return Utils::sum(board.coordinates() | std::views::transform(to_cost));
}

[[nodiscard]] constexpr auto connectors_where(auto predicate) -> std::uint8_t {
  return std::ranges::fold_left(DIRECTIONS                           //
                                    | std::views::filter(predicate)  //
                                    | std::views::transform(&DirectionBit::bit),
                                std::uint8_t{}, std::bit_or<std::uint8_t>{});
}

[[nodiscard]] constexpr auto is_fixed(std::uint8_t cell) -> bool {
  return std::popcount(cell) == 2;
}

[[nodiscard]] constexpr auto allowed_connectors(const Board& board,
                                                Utils::Coordinate at)
    -> std::uint8_t {
  return connectors_where([&](const DirectionBit& direction) {
    return (board.get(at + direction.offset) & direction.opposite) != 0;
  });
}

[[nodiscard]] constexpr auto forced_connectors(const Board& board,
                                               Utils::Coordinate at)
    -> std::uint8_t {
  return connectors_where([&](const DirectionBit& direction) {
    const auto neighbor = board.get(at + direction.offset);
    return is_fixed(neighbor) and (neighbor & direction.opposite) != 0;
  });
}

[[nodiscard]] constexpr auto valid_shapes(const Board& board,
                                          Utils::Coordinate at)
    -> ShapeOptions {
  const auto cell   = board[at];
  const auto forced = forced_connectors(board, at);
  const auto fits   = [&](std::uint8_t shape) {
    return (shape & cell) == shape and (shape & forced) == forced;
  };
  return SHAPES                                       //
         | std::views::transform(&Shape::connectors)  //
         | std::views::filter(fits)                   //
         | std::ranges::to<ShapeOptions>();
}

[[nodiscard]] constexpr auto is_premature_loop(const Board& board,
                                               Utils::Coordinate start,
                                               std::size_t total_cells)
    -> bool {
  auto current  = start;
  auto previous = Utils::Coordinate{-1, -1};
  auto steps    = std::size_t{};

  while (true) {
    ++steps;
    const auto cell = board[current];
    auto next       = std::optional<Utils::Coordinate>{};
    for (const auto& dir : DIRECTIONS) {
      if ((cell & dir.bit) == 0) continue;
      const auto candidate = current + dir.offset;
      if (candidate == previous) continue;
      if (not board.contains(candidate) or not is_fixed(board[candidate]) or
          (board[candidate] & dir.opposite) == 0) {
        return false;
      }
      next = candidate;
      break;
    }
    if (not next) return false;
    if (*next == start) return steps < total_cells;
    previous = current;
    current  = *next;
  }
}

[[nodiscard]] constexpr auto build_coordinate_queue(
    const Board& board, std::optional<Utils::Coordinate> changed)
    -> std::vector<Utils::Coordinate> {
  if (not changed) {
    return board.coordinates() | std::ranges::to<std::vector>();
  }

  auto coordinates = std::vector<Utils::Coordinate>{*changed};
  for (const auto& dir : DIRECTIONS) {
    const auto neighbor = *changed + dir.offset;
    if (board.contains(neighbor) and board[neighbor] != Connector::Blocked) {
      coordinates.push_back(neighbor);
    }
  }
  return coordinates;
}

[[nodiscard]] constexpr auto propagate(Board board,
                                       std::optional<Utils::Coordinate> changed,
                                       std::size_t total_cells)
    -> std::optional<Board> {
  auto coordinate_queue = build_coordinate_queue(board, changed);
  auto newly_fixed      = std::vector<Utils::Coordinate>{};
  if (changed) newly_fixed.push_back(*changed);

  auto queued = Board{board.width(), board.height()};
  for (const auto at : coordinate_queue) queued[at] = 1;

  while (not coordinate_queue.empty()) {
    const auto at = coordinate_queue.back();
    coordinate_queue.pop_back();
    queued[at] = 0;

    const auto cell = board[at];
    if (cell == Connector::Blocked) continue;

    const auto allowed =
        static_cast<std::uint8_t>(cell & allowed_connectors(board, at));
    if (std::popcount(allowed) < 2) return std::nullopt;

    const auto forced       = forced_connectors(board, at);
    const auto forced_count = std::popcount(forced);
    if (forced_count > 2 or (allowed & forced) != forced) return std::nullopt;

    const auto updated = forced_count == 2 ? forced : allowed;
    if (updated != cell) {
      board[at] = updated;
      if (is_fixed(updated)) newly_fixed.push_back(at);
      for (const auto& dir : DIRECTIONS) {
        const auto neighbor = at + dir.offset;
        if (board.contains(neighbor) and
            board[neighbor] != Connector::Blocked and queued[neighbor] == 0) {
          queued[neighbor] = 1;
          coordinate_queue.push_back(neighbor);
        }
      }
    }
  }

  const auto closes_loop_early = [&](Utils::Coordinate at) {
    return is_premature_loop(board, at, total_cells);
  };
  if (std::ranges::any_of(newly_fixed, closes_loop_early)) return std::nullopt;
  return board;
}

[[nodiscard]] constexpr auto with_cell(Board board, Utils::Coordinate at,
                                       std::uint8_t cell) -> Board {
  board[at] = cell;
  return board;
}

// `open_cells`: the cells that were still undecided when the search started
[[nodiscard]] constexpr auto collapse(
    const Board& board, const std::vector<Utils::Coordinate>& open_cells,
    std::size_t total_cells) -> std::optional<Board> {
  auto best         = std::optional<Utils::Coordinate>{};
  auto best_options = ShapeOptions{};

  for (const auto at : open_cells) {
    const auto cell = board[at];
    if (cell == Connector::Blocked or is_fixed(cell)) continue;
    const auto options = valid_shapes(board, at);
    if (options.empty()) return std::nullopt;
    if (not best or options.size() < best_options.size()) {
      best         = at;
      best_options = options;
      if (best_options.size() == 1) break;
    }
  }

  if (not best) return board;

  for (const auto shape : best_options) {
    const auto propagated =
        propagate(with_cell(board, *best, shape), *best, total_cells);
    if (not propagated) continue;
    if (auto solved = collapse(*propagated, open_cells, total_cells)) {
      return solved;
    }
  }

  return std::nullopt;
}

[[nodiscard]] constexpr auto count_traces(const Board& board) -> std::size_t {
  const auto not_blocked = [](std::uint8_t cell) {
    return cell != Connector::Blocked;
  };
  return static_cast<std::size_t>(
      std::ranges::count_if(board.cells(), not_blocked));
}

[[nodiscard]] constexpr auto initial_board(std::string_view input) -> Board {
  const auto board      = Board::from(input, from_char);
  const auto propagated = propagate(board, std::nullopt, count_traces(board));
  if (not propagated) throw std::runtime_error("Initial propagation failed");
  return *propagated;
}

[[nodiscard]] constexpr auto part1(std::string_view input) -> std::int64_t {
  return score(initial_board(input));
}

[[nodiscard]] constexpr auto part2(std::string_view input) -> std::int64_t {
  const auto board   = initial_board(input);
  const auto is_open = [&](Utils::Coordinate at) {
    return board[at] != Connector::Blocked and not is_fixed(board[at]);
  };
  const auto open_cells = board.coordinates()            //
                          | std::views::filter(is_open)  //
                          | std::ranges::to<std::vector>();
  const auto solved     = collapse(board, open_cells, count_traces(board));
  if (not solved) {
    throw std::runtime_error("No valid solution found");
  }
  return score(*solved);
}

}  // namespace Day09

namespace Day09::Peaceful_Parlor {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = {
  "...#..\n"
  "......\n"
  "F...F.\n"
  "L..7..\n"
  "......\n"
  "...#..\n" };

constexpr char SAMPLE2[] = {
  "..........\n"
  ".|.F..|...\n"
  "..|....-..\n"
  "...L.F-..J\n"
  "L...#...-.\n"
  ".....-...|\n"
  "..7#L..|..\n"
  "|.........\n"
  "..||..-.-.\n"
  "..........\n" };

static_assert(part1(SAMPLE) == 290521 and part1(SAMPLE2) == 1853455 and
              part2(SAMPLE) == 662985 and part2(SAMPLE2) == 2663193);

[[=test]] void sample() {
  expect_eq(part1(SAMPLE), 290521);
  expect_eq(part1(SAMPLE2), 1853455);
  expect_eq(part2(SAMPLE), 662985);
  expect_eq(part2(SAMPLE2), 2663193);
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  expect_eq(part1(INPUT), 7917554176);
  expect_eq(part2(INPUT), 8650695882);
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day09::Peaceful_Parlor
