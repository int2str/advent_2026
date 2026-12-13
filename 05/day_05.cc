//
// int2str's Advent of Code 2026 - Day 5: Rhythmic Factory
// https://adventofcode.com/2026/day/5
//

#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/algorithm.hh"
#include "utils/input.hh"

namespace Day05 {

enum class OpCode : uint8_t {
  Append,
  Multiply,
  Divide,
  Replace,
  Octal,
  Backspace,
};

struct Button {
  OpCode opcode;
  uint8_t a{};
  uint8_t b{};

  [[nodiscard]] constexpr auto operator==(const Button&) const
      -> bool = default;
};

}  // namespace Day05

template <>
struct std::formatter<Day05::Button> {
  static constexpr auto parse(std::format_parse_context& context) {
    return context.begin();
  }

  static auto format(const Day05::Button& button,
                     std::format_context& context) {
    switch (button.opcode) {
      case Day05::OpCode::Append:
        return std::format_to(context.out(), "[{}]", button.a);
      case Day05::OpCode::Multiply:
        return std::format_to(context.out(), "[*{}]", button.a);
      case Day05::OpCode::Divide:
        return std::format_to(context.out(), "[/{}]", button.a);
      case Day05::OpCode::Replace:
        return std::format_to(context.out(), "[{}->{}]", button.a, button.b);
      case Day05::OpCode::Octal:
        return std::format_to(context.out(), "[oct]");
      case Day05::OpCode::Backspace:
        return std::format_to(context.out(), "[bksp]");
    }
    std::unreachable();
  }
};

namespace Day05 {

[[nodiscard]] constexpr auto replace_digits(uint64_t value, uint8_t find,
                                            uint8_t replace) -> uint64_t {
  auto new_value = uint64_t{};
  auto decade    = uint64_t{1};

  do {
    auto digit = value % 10;
    if (digit == find) digit = replace;

    new_value += digit * decade;
    decade *= 10;

    value /= 10;
  } while (value != 0);

  return new_value;
}

[[nodiscard]] constexpr auto octal(uint64_t value) -> uint64_t {
  auto new_value = uint64_t{};
  auto decade    = uint64_t{1};

  while (value != 0) {
    new_value += (value % 8) * decade;
    decade *= 10;

    value /= 8;
  }

  return new_value;
}

[[nodiscard]] constexpr auto press(Button button, uint64_t value) -> uint64_t {
  switch (button.opcode) {
    case OpCode::Append:
      return (value * 10) + static_cast<uint64_t>(button.a);
    case OpCode::Multiply:
      return value * static_cast<uint64_t>(button.a);
    case OpCode::Divide:
      // We're going to make a big assumption here, which is that no Button
      // will be created that would cause a divide by 0...
      // Assumptions have NEVER hurt anyone!
      return value / static_cast<uint64_t>(button.a);
    case OpCode::Replace:
      return replace_digits(value, button.a, button.b);
    case OpCode::Octal:
      return octal(value);
    case OpCode::Backspace:
      return value /= 10;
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
      buttons.push_back(Button{.opcode = OpCode::Append,
                               .a = static_cast<uint8_t>(inner.front() - '0')});
      continue;
    }

    if (inner.length() == 2       //
        and inner.front() == '*'  //
        and is_digit(inner.back())) {
      buttons.push_back(Button{.opcode = OpCode::Multiply,
                               .a = static_cast<uint8_t>(inner.back() - '0')});
      continue;
    }

    if (inner.length() == 2       //
        and inner.front() == '/'  //
        and is_digit(inner.back())) {
      buttons.push_back(Button{.opcode = OpCode::Divide,
                               .a = static_cast<uint8_t>(inner.back() - '0')});
      continue;
    }

    if (inner.length() == 4          //
        and is_digit(inner.front())  //
        and inner[1] == '-'          //
        and inner[2] == '>'          //
        and is_digit(inner.back())) {
      buttons.push_back(Button{.opcode = OpCode::Replace,
                               .a = static_cast<uint8_t>(inner.front() - '0'),
                               .b = static_cast<uint8_t>(inner.back() - '0')});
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

using Transition = std::tuple<uint64_t, Button>;

struct TransitionHash {
  [[nodiscard]] constexpr auto operator()(
      const Transition& transition) const noexcept -> std::size_t {
    const auto& [value, button] = transition;
    const auto hash_value       = std::hash<uint64_t>{}(value);
    const auto packed_button =
        (static_cast<std::size_t>(button.opcode) << 16U) |
        (static_cast<std::size_t>(button.a) << 8U) |
        static_cast<std::size_t>(button.b);
    return hash_value ^ (packed_button + 0x9e3779b97f4a7c15UZ +
                         (hash_value << 6U) + (hash_value >> 2U));
  }
};

constexpr auto MAX_VALUE = uint64_t{10000};

void explore(
    const std::vector<Button>& buttons, uint64_t value, std::size_t depth,
    std::optional<std::size_t> max_depth, std::unordered_set<uint64_t>& states,
    std::unordered_map<Transition, std::size_t, TransitionHash>& seen) {
  if (value >= MAX_VALUE) return;
  const auto is_new = states.insert(value).second;
  if (not is_new and not max_depth) return;
  if (max_depth and depth == *max_depth) return;

  const auto effective_depth = max_depth ? depth : std::size_t{0};

  for (const auto& button : buttons) {
    const auto key              = Transition{value, button};
    const auto [iter, inserted] = seen.try_emplace(key, effective_depth);
    if (not inserted and iter->second <= effective_depth) continue;

    const auto next_value = press(button, value);
    if (next_value >= MAX_VALUE) {
      iter->second = 0;
      continue;
    }

    iter->second = effective_depth;
    explore(buttons, next_value, depth + 1, max_depth, states, seen);
  }
}

[[nodiscard]] auto solve(std::string_view input,
                         std::optional<std::size_t> max_depth) -> std::int64_t {
  const auto buttons = parse(input);
  auto states        = std::unordered_set<uint64_t>{};
  auto seen = std::unordered_map<Transition, std::size_t, TransitionHash>{};

  explore(buttons, 0, 0, max_depth, states, seen);

  return static_cast<std::int64_t>(Utils::sum(states));
}

[[nodiscard]] auto part1(std::string_view input) -> std::int64_t {
  return solve(input, 3);
}

[[nodiscard]] auto part2(std::string_view input) -> std::int64_t {
  return solve(input, std::nullopt);
}

}  // namespace Day05

namespace Day05::Rhythmic_Factory {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = { "[9] [*9] [/2] [1->9] [oct] [bksp]" };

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
