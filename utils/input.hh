#ifndef UTILS_INPUT_HH
#define UTILS_INPUT_HH

// Helpers for puzzle text embedded with #embed. Everything except stream() is
// constexpr, so parsing (and whole solutions) can run inside static_assert.

#include <charconv>
#include <concepts>
#include <cstdint>
#include <ranges>
#include <span>
#include <spanstream>
#include <string_view>
#include <system_error>
#include <vector>

namespace Utils {

// Pasted text often starts or ends with blank lines; drop them.
[[nodiscard]] constexpr auto trimmed(std::string_view text)
    -> std::string_view {
  while (text.starts_with('\n') or text.starts_with('\r')) {
    text.remove_prefix(1);
  }
  while (text.ends_with('\n') or text.ends_with('\r')) {
    text.remove_suffix(1);
  }
  return text;
}

[[nodiscard]] constexpr auto split(std::string_view text,
                                   std::string_view delimiter)
    -> std::vector<std::string_view> {
  if (text.empty()) return {};
  return text                            //
         | std::views::split(delimiter)  //
         | std::views::transform(
               [](auto part) { return std::string_view{part}; })  //
         | std::ranges::to<std::vector>();
}

[[nodiscard]] constexpr auto lines(std::string_view text)
    -> std::vector<std::string_view> {
  return split(trimmed(text), "\n");
}

// Sections separated by one or more blank lines.
[[nodiscard]] constexpr auto blocks(std::string_view text)
    -> std::vector<std::string_view> {
  const auto not_empty = [](std::string_view block) {
    return not block.empty();
  };
  return split(text, "\n\n")               //
         | std::views::transform(trimmed)  //
         | std::views::filter(not_empty)   //
         | std::ranges::to<std::vector>();
}

template <std::integral T = std::int64_t>
[[nodiscard]] constexpr auto to_number(std::string_view chars) -> T {
  auto value        = T{};
  const auto* end   = chars.data() + chars.size();
  const auto result = std::from_chars(chars.data(), end, value);
  contract_assert(result.ec == std::errc{} and result.ptr == end);
  return value;
}

// Every integer in the text, ignoring whatever surrounds them:
// "x=-3, y=14" -> {-3, 14}. A '-' directly after a digit is a separator,
// so "2-4" -> {2, 4}.
template <std::integral T = std::int64_t>
[[nodiscard]] constexpr auto numbers(std::string_view text) -> std::vector<T> {
  constexpr auto is_digit = [](char chr) { return chr >= '0' and chr <= '9'; };

  auto values         = std::vector<T>{};
  const auto* current = text.data();
  const auto* end     = text.data() + text.size();

  while (current != end) {
    const auto is_sign = std::signed_integral<T> and *current == '-' and
                         current + 1 != end and is_digit(current[1]) and
                         (current == text.data() or not is_digit(current[-1]));
    if (is_sign or is_digit(*current)) {
      auto value           = T{};
      const auto [ptr, ec] = std::from_chars(current, end, value);
      contract_assert(ec == std::errc{});
      current = ptr;
      values.push_back(value);
    } else {
      ++current;
    }
  }
  return values;
}

// For iterator / operator>> based parsing:
//   auto in = Utils::stream(INPUT);
//   for (auto value : std::views::istream<int>(in)) ...
[[nodiscard]] inline auto stream(std::string_view text) -> std::ispanstream {
  return std::ispanstream{std::span{text}};
}

}  // namespace Utils

#endif  // UTILS_INPUT_HH
