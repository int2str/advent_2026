//
// int2str's Advent of Code 2026 - Day 1: Dusty Shed
// https://adventofcode.com/2026/day/1
//

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <ranges>
#include <span>
#include <string_view>
#include <vector>

#include "testrunner/testrunner.hh"  // IWYU pragma: keep
#include "utils/algorithm.hh"
#include "utils/input.hh"

namespace Day01 {

struct Container {
  std::int64_t id{};
  std::int64_t count{};

  [[nodiscard]] static constexpr auto from_same_ids(
      std::span<const std::int64_t> same_ids) -> Container {
    return {.id = same_ids.front(), .count = std::ssize(same_ids)};
  }
};

[[nodiscard]] constexpr auto count_ids(std::string_view input)
    -> std::vector<Container> {
  auto container_ids = Utils::numbers(input);
  std::ranges::sort(container_ids);

  return container_ids                                      //
         | std::views::chunk_by(std::ranges::equal_to{})    //
         | std::views::transform(Container::from_same_ids)  //
         | std::ranges::to<std::vector>();
}

[[nodiscard]] constexpr auto product_of_top3_ids(
    const std::vector<Container>& id_counts, auto order) -> std::int64_t {
  auto top3                = std::array<Container, 3>{};
  const auto [_, top3_end] = std::ranges::partial_sort_copy(
      id_counts, top3, order, &Container::count, &Container::count);
  return Utils::product(std::ranges::subrange(top3.begin(), top3_end)  //
                        | std::views::transform(&Container::id));
}

struct Answers {
  std::int64_t part1{};
  std::int64_t part2{};

  [[nodiscard]] constexpr auto operator==(const Answers&) const
      -> bool = default;
};

[[nodiscard]] constexpr auto find_most_and_least_used(std::string_view input)
    -> Answers {
  const auto id_counts = count_ids(input);
  return {
      .part1 = product_of_top3_ids(id_counts, std::ranges::greater{}),
      .part2 = product_of_top3_ids(id_counts, std::ranges::less{}),
  };
}

}  // namespace Day01

namespace Day01::Dusty_Shed {
using namespace testrunner;

// clang-format does not understand C++26 annotations yet.
// clang-format off

constexpr char SAMPLE[] = {
#embed "sample.txt" suffix(, )
    '\0'};

static_assert(find_most_and_least_used(SAMPLE) ==
              Answers{.part1 = 186276, .part2 = 193050});

[[=test]] void sample() {
  const auto [part1, part2] = find_most_and_least_used(SAMPLE);
  expect_eq(part1, 186276);
  expect_eq(part2, 193050);
}

#if __has_embed("input.txt")
constexpr char INPUT[] = {
#embed "input.txt" suffix(, )
    '\0'};

[[=test]] void input() {
  const auto [part1, part2] = find_most_and_least_used(INPUT);
  expect_eq(part1, 64195560);
  expect_eq(part2, 294123312);
}
#endif

consteval { register_tests(); }

// clang-format on

}  // namespace Day01::Dusty_Shed
