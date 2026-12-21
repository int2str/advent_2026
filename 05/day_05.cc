//
// int2str's Advent of Code 2026 - Day 5: Rhythmic Factory
// https://adventofcode.com/2026/day/5
//

#include <bitset>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/algorithm.hh"
#include "utils/input.hh"

namespace Day05 {

[[nodiscard]] constexpr auto replace_digits(std::uint64_t value,
                                            std::uint8_t find,
                                            std::uint8_t replace) noexcept
    -> std::uint64_t {
  auto new_value = std::uint64_t{};
  auto decade    = std::uint64_t{1};

  do {
    auto digit = value % 10;
    if (digit == find) digit = replace;

    new_value += digit * decade;
    decade *= 10;

    value /= 10;
  } while (value != 0);

  return new_value;
}

[[nodiscard]] constexpr auto to_octal(std::uint64_t value) noexcept
    -> std::uint64_t {
  auto new_value = std::uint64_t{};
  auto decade    = std::uint64_t{1};

  while (value != 0) {
    new_value += (value % 8) * decade;
    decade *= 10;

    value /= 8;
  }

  return new_value;
}

struct Append {
  std::uint8_t digit;

  [[nodiscard]] constexpr auto operator()(std::uint64_t value) const noexcept
      -> std::uint64_t {
    return (value * 10) + digit;
  }
};

struct Multiply {
  std::uint8_t factor;

  [[nodiscard]] constexpr auto operator()(std::uint64_t value) const noexcept
      -> std::uint64_t {
    return value * factor;
  }
};

struct Divide {
  std::uint8_t divisor;

  [[nodiscard]] constexpr auto operator()(std::uint64_t value) const noexcept
      -> std::uint64_t {
    return value / divisor;
  }
};

struct Replace {
  std::uint8_t from;
  std::uint8_t to;

  [[nodiscard]] constexpr auto operator()(std::uint64_t value) const noexcept
      -> std::uint64_t {
    return replace_digits(value, from, to);
  }
};

struct Octal {
  [[nodiscard]] constexpr auto operator()(std::uint64_t value) const noexcept
      -> std::uint64_t {
    return to_octal(value);
  }
};

struct Backspace {
  [[nodiscard]] constexpr auto operator()(std::uint64_t value) const noexcept
      -> std::uint64_t {
    return value / 10;
  }
};

using Button =
    std::variant<Append, Multiply, Divide, Replace, Octal, Backspace>;

[[nodiscard]] constexpr auto press(const Button& button,
                                   std::uint64_t value) noexcept
    -> std::uint64_t {
  return button.visit([value](const auto& op) { return op(value); });
}

[[nodiscard]] constexpr auto is_digit(char chr) noexcept -> bool {
  return chr >= '0' and chr <= '9';
}

[[nodiscard]] constexpr auto digit_value(char chr) noexcept -> std::uint8_t {
  return static_cast<std::uint8_t>(chr - '0');
}

[[nodiscard]] constexpr auto parse_button(std::string_view token) -> Button {
  if (token.size() < 3 or not token.starts_with('[') or
      not token.ends_with(']')) {
    throw std::invalid_argument(std::format("Invalid button ({})", token));
  }

  const auto inner = token.substr(1, token.size() - 2);

  if (inner.size() == 1 and is_digit(inner.front())) {
    return Append{digit_value(inner.front())};
  }

  if (inner.size() == 2 and inner.starts_with('*') and is_digit(inner.back())) {
    return Multiply{digit_value(inner.back())};
  }

  if (inner.size() == 2 and inner.starts_with('/') and is_digit(inner.back())) {
    if (inner.back() == '0') {
      throw std::invalid_argument(std::format("Division by zero ({})", token));
    }
    return Divide{digit_value(inner.back())};
  }

  if (inner.size() == 4 and is_digit(inner.front()) and inner[1] == '-' and
      inner[2] == '>' and is_digit(inner.back())) {
    return Replace{.from = digit_value(inner.front()),
                   .to   = digit_value(inner.back())};
  }

  if (inner == "oct") return Octal{};
  if (inner == "bksp") return Backspace{};

  throw std::invalid_argument(std::format("Unhandled button type ({})", token));
}

[[nodiscard]] constexpr auto parse(std::string_view button_map)
    -> std::vector<Button> {
  return Utils::split(Utils::trimmed(button_map), " ")  //
         | std::views::transform(parse_button)          //
         | std::ranges::to<std::vector>();
}

constexpr auto MAX_VALUE = std::size_t{10'000};
constexpr auto UNLIMITED = std::numeric_limits<std::size_t>::max();

[[nodiscard]] constexpr auto reachable_values(
    const std::vector<Button>& buttons, std::size_t max_presses)
    -> std::bitset<MAX_VALUE> {
  auto reached  = std::bitset<MAX_VALUE>{};
  auto frontier = std::vector<std::uint64_t>{0};
  reached.set(0);

  for (auto presses = 0UZ; presses < max_presses and not frontier.empty();
       ++presses) {
    auto next_frontier = std::vector<std::uint64_t>{};
    for (const auto& [value, button] :
         std::views::cartesian_product(frontier, buttons)) {
      const auto pressed = press(button, value);
      if (pressed < MAX_VALUE and not reached.test(pressed)) {
        reached.set(pressed);
        next_frontier.push_back(pressed);
      }
    }
    frontier = std::move(next_frontier);
  }

  return reached;
}

[[nodiscard]] constexpr auto solve(std::string_view input,
                                   std::size_t max_presses) -> std::int64_t {
  const auto reached    = reachable_values(parse(input), max_presses);
  const auto is_reached = [&](std::size_t value) {
    return reached.test(value);
  };
  return Utils::sum<std::int64_t>(std::views::indices(MAX_VALUE) |
                                  std::views::filter(is_reached));
}

[[nodiscard]] constexpr auto part1(std::string_view input) -> std::int64_t {
  return solve(input, 3);
}

[[nodiscard]] constexpr auto part2(std::string_view input) -> std::int64_t {
  return solve(input, UNLIMITED);
}

}  // namespace Day05

namespace Day05::Rhythmic_Factory {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = { "[9] [*9] [/2] [1->9] [oct] [bksp]" };

static_assert(part1(SAMPLE) == 4268);

[[=test]] void sample() {
  expect_eq(part1(SAMPLE), 4268);
  expect_eq(part2(SAMPLE), 35332647);
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  expect_eq(part1(INPUT), 17816);
  expect_eq(part2(INPUT), 39998223);
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day05::Rhythmic_Factory
