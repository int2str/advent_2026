//
// int2str's Advent of Code 2026 - Day 11: Sprawling Warehouse
// https://adventofcode.com/2026/day/11
//

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <variant>
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/algorithm.hh"
#include "utils/input.hh"
#include "utils/overloaded.hh"

namespace Day11 {

struct Above {
  std::int64_t value;

  [[nodiscard]] constexpr auto operator()(std::int64_t acc) const noexcept
      -> bool {
    return acc > value;
  }
};

struct Below {
  std::int64_t value;

  [[nodiscard]] constexpr auto operator()(std::int64_t acc) const noexcept
      -> bool {
    return acc < value;
  }
};

struct Noop {
  [[nodiscard]] constexpr auto operator()(
      std::int64_t /*unused*/) const noexcept -> bool {
    return true;
  }
};

using Condition = std::variant<Noop, Above, Below>;

struct Add {
  std::int64_t value;

  [[nodiscard]] constexpr auto operator()(std::int64_t acc) const noexcept
      -> std::int64_t {
    return acc + value;
  }
};

struct Subtract {
  std::int64_t value;

  [[nodiscard]] constexpr auto operator()(std::int64_t acc) const noexcept
      -> std::int64_t {
    return value - acc;
  }
};

using Op = std::variant<Add, Subtract>;

struct Rule {
  Op op;
  Condition condition;
};

[[nodiscard]] constexpr auto apply(std::int64_t acc, const Rule& rule)
    -> std::int64_t {
  const auto matches =
      std::visit([acc](const auto& fn) { return fn(acc); }, rule.condition);
  if (not matches) return acc;
  return std::visit([acc](const auto& fn) { return fn(acc); }, rule.op);
}

[[nodiscard]] constexpr auto parse_rule(std::string_view line) -> Rule {
  const auto tokens = Utils::split(line, " ");
  if (tokens.size() != 5 and tokens.size() != 9) {
    throw std::invalid_argument(std::format("Invalid rule ({})", line));
  }

  const auto op = [&]() -> Op {
    if (tokens[2] == "acc" and tokens[3] == "+") {
      return Add{Utils::toNumber(tokens[4])};
    }
    if (tokens[3] == "-" and tokens[4] == "acc") {
      return Subtract{Utils::toNumber(tokens[2])};
    }
    throw std::invalid_argument(std::format("Invalid operation ({})", line));
  }();

  const auto condition = [&]() -> Condition {
    if (tokens.size() == 5) return Noop{};
    const auto compare = Utils::toNumber(tokens[8]);
    if (tokens[7] == "<") return Below{compare};
    if (tokens[7] == ">") return Above{compare};
    throw std::invalid_argument(std::format("Invalid condition ({})", line));
  }();

  return {.op = op, .condition = condition};
}

[[nodiscard]] constexpr auto parse_rules(std::string_view input)
    -> std::vector<Rule> {
  return Utils::lines(input)                  //
         | std::views::transform(parse_rule)  //
         | std::ranges::to<std::vector>();
}

struct Range {
  std::int64_t low{};
  std::int64_t high{};

  [[nodiscard]] constexpr auto size() const noexcept -> std::int64_t {
    return high - low + 1;
  }
};

[[nodiscard]] constexpr auto make_range(std::int64_t low, std::int64_t high)
    -> std::optional<Range> {
  if (low > high) return std::nullopt;
  return Range{low, high};
}

[[nodiscard]] constexpr auto invert_op(Range range, const Op& op) -> Range {
  return std::visit(Utils::overloaded{
                        [range](const Add& add) {
                          return Range{range.low - add.value,
                                       range.high - add.value};
                        },
                        [range](const Subtract& subtract) {
                          return Range{subtract.value - range.high,
                                       subtract.value - range.low};
                        },
                    },
                    op);
}

[[nodiscard]] constexpr auto clip_matching(Range range,
                                           const Condition& condition)
    -> std::optional<Range> {
  return std::visit(
      Utils::overloaded{
          [range](const Noop&) -> std::optional<Range> { return range; },
          [range](const Above& above) {
            return make_range(std::max(range.low, above.value + 1), range.high);
          },
          [range](const Below& below) {
            return make_range(range.low, std::min(range.high, below.value - 1));
          },
      },
      condition);
}

[[nodiscard]] constexpr auto clip_non_matching(Range range,
                                               const Condition& condition)
    -> std::optional<Range> {
  return std::visit(
      Utils::overloaded{
          [](const Noop&) -> std::optional<Range> { return std::nullopt; },
          [range](const Above& above) {
            return make_range(range.low, std::min(range.high, above.value));
          },
          [range](const Below& below) {
            return make_range(std::max(range.low, below.value), range.high);
          },
      },
      condition);
}

constexpr void append_merged(std::vector<Range>& out, Range range) {
  if (not out.empty() and range.low <= out.back().high + 1) {
    out.back().high = std::max(out.back().high, range.high);
  } else {
    out.push_back(range);
  }
}

[[nodiscard]] constexpr auto merge_sorted(const std::vector<Range>& first,
                                          const std::vector<Range>& second)
    -> std::vector<Range> {
  auto merged = std::vector<Range>{};
  merged.reserve(first.size() + second.size());

  auto i = std::size_t{};
  auto j = std::size_t{};
  while (i < first.size() and j < second.size()) {
    if (first[i].low <= second[j].low) {
      append_merged(merged, first[i++]);
    } else {
      append_merged(merged, second[j++]);
    }
  }
  for (; i < first.size(); ++i) append_merged(merged, first[i]);
  for (; j < second.size(); ++j) append_merged(merged, second[j]);
  return merged;
}

[[nodiscard]] constexpr auto invert_rule(std::vector<Range> ranges,
                                         const Rule& rule)
    -> std::vector<Range> {
  if (std::holds_alternative<Noop>(rule.condition)) {
    for (auto& range : ranges) range = invert_op(range, rule.op);
    if (std::holds_alternative<Subtract>(rule.op)) {
      std::ranges::reverse(ranges);
    }
    return ranges;
  }

  auto skipped  = std::vector<Range>{};
  auto executed = std::vector<Range>{};
  skipped.reserve(ranges.size());
  executed.reserve(ranges.size());

  for (const auto range : ranges) {
    if (const auto kept = clip_non_matching(range, rule.condition)) {
      skipped.push_back(*kept);
    }
    if (const auto kept =
            clip_matching(invert_op(range, rule.op), rule.condition)) {
      executed.push_back(*kept);
    }
  }

  if (std::holds_alternative<Subtract>(rule.op)) {
    std::ranges::reverse(executed);
  }
  return merge_sorted(skipped, executed);
}

[[nodiscard]] constexpr auto part1(std::string_view input) -> std::int64_t {
  return std::ranges::fold_left(
      Utils::lines(input) | std::views::transform(parse_rule),
      std::int64_t{2026}, apply);
}

[[nodiscard]] constexpr auto part2(std::string_view input) -> std::int64_t {
  const auto rules = parse_rules(input);
  const auto valid_inputs =
      std::ranges::fold_left(rules | std::views::reverse,
                             std::vector<Range>{{2026, 2026}}, invert_rule);
  return Utils::sum(valid_inputs | std::views::transform(&Range::size));
}

}  // namespace Day11

namespace Day11::Sprawling_Warehouse {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = {
  "acc = acc + 48 if acc < 460\n"
  "acc = 1538 - acc\n"
  "acc = 2109 - acc if acc > 1055\n"
  "acc = acc + 513\n"
  "acc = acc + -8 if acc > 1554\n"
  "acc = 3937 - acc\n"
  "acc = 4773 - acc if acc > 2385\n"
  "acc = acc + 1 if acc > 2380\n"
  "acc = 4765 - acc if acc < 2382\n"
  "acc = acc + -1 if acc < 2384\n"
  "acc = 4769 - acc if acc < 2385\n"
  "acc = acc + -359\n" };

static_assert(part1(SAMPLE) == 3545 and part2(SAMPLE) == 40);

[[=test]] void sample() {
  expect_eq(part1(SAMPLE), 3545);
  expect_eq(part2(SAMPLE), 40);
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  expect_eq(part1(INPUT), 3046569031);
  expect_eq(part2(INPUT), 180502422585730);
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day11::Sprawling_Warehouse
