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
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/algorithm.hh"
#include "utils/input.hh"

namespace Day05 {

enum class OpCode : std::uint8_t {
  Append,
  Multiply,
  Divide,
  Replace,
  Octal,
  Backspace,
};

struct Button {
  OpCode opcode;
  std::uint8_t a{};
  std::uint8_t b{};
};

[[nodiscard]] constexpr auto replace_digits(std::uint64_t value,
                                            std::uint8_t find,
                                            std::uint8_t replace)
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

[[nodiscard]] constexpr auto octal(std::uint64_t value) -> std::uint64_t {
  auto new_value = std::uint64_t{};
  auto decade    = std::uint64_t{1};

  while (value != 0) {
    new_value += (value % 8) * decade;
    decade *= 10;

    value /= 8;
  }

  return new_value;
}

[[nodiscard]] constexpr auto press(Button button, std::uint64_t value)
    -> std::uint64_t {
  switch (button.opcode) {
    case OpCode::Append:
      return (value * 10) + static_cast<std::uint64_t>(button.a);
    case OpCode::Multiply:
      return value * static_cast<std::uint64_t>(button.a);
    case OpCode::Divide:
      return value / static_cast<std::uint64_t>(button.a);
    case OpCode::Replace:
      return replace_digits(value, button.a, button.b);
    case OpCode::Octal:
      return octal(value);
    case OpCode::Backspace:
      return value / 10;
  }

  std::unreachable();
}

[[nodiscard]] constexpr auto is_digit(char chr) noexcept -> bool {
  return chr >= '0' and chr <= '9';
}

[[nodiscard]] constexpr auto parse(std::string_view button_map)
    -> std::vector<Button> {
  auto buttons = std::vector<Button>{};

  for (const auto token : Utils::split(Utils::trimmed(button_map), " ")) {
    if (token.length() < 3) {
      throw std::invalid_argument(
          std::format("Invalid token length <3 ({})", token));
    }

    if (token.front() != '[' or token.back() != ']') {
      throw std::invalid_argument(
          std::format("Invalid button framing ({})", token));
    }

    const auto inner = token.substr(1, token.length() - 2);

    if (inner.length() == 1  //
        and is_digit(inner.front())) {
      buttons.push_back(
          Button{.opcode = OpCode::Append,
                 .a      = static_cast<std::uint8_t>(inner.front() - '0')});
      continue;
    }

    if (inner.length() == 2       //
        and inner.front() == '*'  //
        and is_digit(inner.back())) {
      buttons.push_back(
          Button{.opcode = OpCode::Multiply,
                 .a      = static_cast<std::uint8_t>(inner.back() - '0')});
      continue;
    }

    if (inner.length() == 2       //
        and inner.front() == '/'  //
        and is_digit(inner.back())) {
      if (inner.back() == '0') {
        throw std::invalid_argument(
            std::format("Division by zero ({})", token));
      }
      buttons.push_back(
          Button{.opcode = OpCode::Divide,
                 .a      = static_cast<std::uint8_t>(inner.back() - '0')});
      continue;
    }

    if (inner.length() == 4          //
        and is_digit(inner.front())  //
        and inner[1] == '-'          //
        and inner[2] == '>'          //
        and is_digit(inner.back())) {
      buttons.push_back(
          Button{.opcode = OpCode::Replace,
                 .a      = static_cast<std::uint8_t>(inner.front() - '0'),
                 .b      = static_cast<std::uint8_t>(inner.back() - '0')});
      continue;
    }

    if (inner == "oct") {
      buttons.push_back(Button{.opcode = OpCode::Octal});
      continue;
    }

    if (inner == "bksp") {
      buttons.push_back(Button{.opcode = OpCode::Backspace});
      continue;
    }

    throw std::invalid_argument(
        std::format("Unhandled button type ({})", token));
  }

  return buttons;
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
    for (const auto [value, button] :
         std::views::cartesian_product(frontier, buttons)) {
      const auto pressed = press(button, value);
      if (pressed < MAX_VALUE and not reached.test(pressed)) {
        reached.set(pressed);
        next_frontier.push_back(pressed);
      }
    }
    frontier = next_frontier;
  }

  return reached;
}

[[nodiscard]] constexpr auto solve(std::string_view input,
                                   std::size_t max_presses) -> std::int64_t {
  const auto reached    = reachable_values(parse(input), max_presses);
  const auto is_reached = [&](std::size_t value) {
    return reached.test(value);
  };
  return static_cast<std::int64_t>(Utils::sum(std::views::iota(0UZ, MAX_VALUE) |
                                              std::views::filter(is_reached)));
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
