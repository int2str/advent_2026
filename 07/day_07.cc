//
// int2str's Advent of Code 2026 - Day 7: Lava Flows
// https://adventofcode.com/2026/day/7
//

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <utility>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/coordinate.hh"
#include "utils/input.hh"

namespace Day07 {

constexpr auto EPSILON = 1e-9;

struct Equation {
  std::unordered_map<std::string_view, double> terms;
  double x{};
  double y{};

  void add_term(std::string_view node, double coefficient) {
    const auto value = (terms[node] += coefficient);
    if (std::abs(value) < EPSILON) terms.erase(node);
  }

  void subtract_scaled(const Equation& pivot, double factor) {
    for (const auto& [node, coefficient] : pivot.terms) {
      add_term(node, -factor * coefficient);
    }
    x -= factor * pivot.x;
    y -= factor * pivot.y;
  }

  void scale_by(double divisor) {
    for (auto& coefficient : terms | std::views::values) {
      coefficient /= divisor;
    }
    x /= divisor;
    y /= divisor;
  }
};

[[nodiscard]] constexpr auto parse_integer(std::string_view text) -> int {
  const auto original = text;
  if (text.starts_with('+')) {
    text.remove_prefix(1);
    if (text.empty() or text.front() == '-') {
      throw std::invalid_argument(
          std::format("Invalid integer ({})", original));
    }
  }

  auto value        = int{};
  const auto* begin = text.data();
  const auto* end   = text.data() + text.size();
  const auto result = std::from_chars(begin, end, value);
  if (result.ec != std::errc{} or result.ptr != end) {
    throw std::invalid_argument(std::format("Invalid integer ({})", original));
  }

  return value;
}

[[nodiscard]] constexpr auto parse_coordinate(std::string_view text)
    -> Utils::Coordinate {
  const auto parts = Utils::split(text, ",");
  if (parts.size() != 2) {
    throw std::invalid_argument(std::format("Invalid coordinate ({})", text));
  }
  return {parse_integer(parts[0]), parse_integer(parts[1])};
}

[[nodiscard]] auto parse_equation(std::string_view line) -> Equation {
  const auto tokens = Utils::split(line, " ");
  if (tokens.size() < 4 or
      std::ranges::any_of(tokens, &std::string_view::empty) or
      tokens[1] != "is") {
    throw std::invalid_argument(std::format("Invalid rule ({})", line));
  }

  const auto node = tokens[0];
  auto equation   = Equation{};

  if (tokens.size() == 4 and tokens[2] == "at") {
    const auto position = parse_coordinate(tokens[3]);
    equation.add_term(node, 1.0);
    equation.x = static_cast<double>(position.x);
    equation.y = static_cast<double>(position.y);
    return equation;
  }

  if (tokens.size() == 5 and tokens[3] == "from") {
    const auto offset = parse_coordinate(tokens[2]);
    equation.add_term(node, 1.0);
    equation.add_term(tokens[4], -1.0);
    equation.x = static_cast<double>(offset.x);
    equation.y = static_cast<double>(offset.y);
    return equation;
  }

  if (tokens.size() == 6 and tokens[2] == "between" and tokens[4] == "and") {
    equation.add_term(node, 2.0);
    equation.add_term(tokens[3], -1.0);
    equation.add_term(tokens[5], -1.0);
    return equation;
  }

  throw std::invalid_argument(std::format("Invalid rule ({})", line));
}

[[nodiscard]] auto solve_for(std::string_view input, std::string_view target)
    -> Utils::Coordinate {
  const auto pivot_order = [target](std::string_view lhs,
                                    std::string_view rhs) {
    return lhs != target and (rhs == target or lhs < rhs);
  };

  auto pivots = std::unordered_map<std::string_view, Equation>{};

  for (auto equation :
       Utils::lines(input) | std::views::transform(parse_equation)) {
    while (not equation.terms.empty()) {
      const auto pivot_node =
          std::ranges::min(equation.terms | std::views::keys, pivot_order);
      const auto factor = equation.terms.extract(pivot_node).mapped();

      if (const auto existing = pivots.find(pivot_node);
          existing != pivots.end()) {
        equation.subtract_scaled(existing->second, factor);
        continue;
      }

      equation.scale_by(factor);
      pivots.emplace(pivot_node, std::move(equation));
      break;
    }
  }

  const auto resolved = pivots.find(target);
  if (resolved == pivots.end() or not resolved->second.terms.empty()) {
    throw std::runtime_error(
        std::format("Could not uniquely resolve {}", target));
  }

  return {static_cast<int>(std::lround(resolved->second.x)),
          static_cast<int>(std::lround(resolved->second.y))};
}

[[nodiscard]] auto part1(std::string_view input) -> Utils::Coordinate {
  return solve_for(input, "SHOVEL");
}

[[nodiscard]] auto part2(std::string_view input) -> Utils::Coordinate {
  return solve_for(input, "X");
}

}  // namespace Day07

namespace Day07::Lava_Flows {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = {
  "A is at 10606,13707\n"
  "B is +17,-161 from A\n"
  "C is -91,+60 from D\n"
  "E is at 10379,13888\n"
  "G is +0,-0 from H\n"
  "SHOVEL is between F and C\n"
  "F is at 9960,13817\n"
  "D is between E and B\n"};

[[=test]] void sample() {
  expect_eq(part1(SAMPLE), Utils::Coordinate{.x = 10185, .y = 13797});
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  expect_eq(part1(INPUT), Utils::Coordinate{.x = 17946, .y = 15472});
  expect_eq(part2(INPUT), Utils::Coordinate{.x = 10489, .y = 10328});
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day07::Lava_Flows
