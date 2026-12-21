//
// int2str's Advent of Code 2026 - Day 8: Word Pass
// https://adventofcode.com/2026/day/8
//

#include <algorithm>
#include <cstddef>
#include <format>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/input.hh"

namespace Day08 {

struct Parameters {
  std::string_view seed;
  std::size_t start{};
  std::size_t length{};

  [[nodiscard]] constexpr auto operator==(const Parameters&) const
      -> bool = default;
};

[[nodiscard]] constexpr auto strip_prefix(std::string_view line,
                                          std::string_view prefix)
    -> std::string_view {
  if (not line.starts_with(prefix)) {
    throw std::invalid_argument(
        std::format("Expected prefix '{}' in '{}'", prefix, line));
  }
  line.remove_prefix(prefix.size());
  return line;
}

[[nodiscard]] constexpr auto parse_parameters(std::string_view input)
    -> Parameters {
  const auto lines = Utils::lines(input);
  if (lines.size() != 3) {
    throw std::invalid_argument(
        std::format("Expected 3 lines, got {}", lines.size()));
  }

  return {
      .seed  = strip_prefix(lines[0], "Seed: "),
      .start = Utils::to_number<std::size_t>(
          strip_prefix(lines[1], "Password start: ")),
      .length = Utils::to_number<std::size_t>(
          strip_prefix(lines[2], "Password length: ")),
  };
}

[[nodiscard]] constexpr auto triangular(std::size_t n) -> std::size_t {
  return (n * (n + 1)) / 2;
}

[[nodiscard]] constexpr auto step_for_offset(std::size_t offset)
    -> std::size_t {
  auto high = std::size_t{1};
  while (triangular(high) <= offset) high *= 2;
  return *std::ranges::partition_point(
      std::views::iota(high / 2, high + 1),
      [offset](std::size_t step) { return triangular(step) <= offset; });
}

// After the seed, the text grows in chunks: chunk `step` (1, 2, 3, ...) is the
// text at positions step-1 .. 2*step-2, reversed. So a character in a chunk is
// a copy of an earlier one; follow the copies back until they reach the seed.
[[nodiscard]] constexpr auto character_at(std::string_view seed,
                                          std::size_t index) -> char {
  while (index >= seed.size()) {
    const auto offset            = index - seed.size();
    const auto step              = step_for_offset(offset);
    const auto position_in_chunk = offset - triangular(step - 1);
    index                        = (2 * step) - 2 - position_in_chunk;
  }
  return seed[index];
}

[[nodiscard]] constexpr auto find_password(std::string_view input,
                                           std::size_t adjustment = 0)
    -> std::string {
  const auto parameters = parse_parameters(input);
  contract_assert(parameters.start + adjustment >= 1);
  const auto start = parameters.start + adjustment - 1;
  return std::views::iota(start, start + parameters.length)  //
         | std::views::transform([&](std::size_t index) {
             return character_at(parameters.seed, index);
           })  //
         | std::ranges::to<std::string>();
}

[[nodiscard]] constexpr auto part1(std::string_view input) -> std::string {
  return find_password(input);
}

[[nodiscard]] constexpr auto part2(std::string_view input) -> std::string {
  return find_password(input, 100'000'000'000'000UZ);
}

}  // namespace Day08

namespace Day08::Word_Pass {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = {
  "Seed: abcde\n"
  "Password start: 60\n"
  "Password length: 8\n" };

static_assert(parse_parameters(SAMPLE) ==
              Parameters{.seed = "abcde", .start = 60, .length = 8});

static_assert(part1(SAMPLE) == "dceacbed" and part2(SAMPLE) == "edebcaac");

[[=test]] void sample() {
  expect_eq(part1(SAMPLE), "dceacbed");
  expect_eq(part2(SAMPLE), "edebcaac");
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  expect_eq(part1(INPUT), "rdmrwmhvrwbqhvrd");
  expect_eq(part2(INPUT), "dmbqrvrdmbqhvwrd");
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day08::Word_Pass
