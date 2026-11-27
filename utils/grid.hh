#ifndef UTILS_GRID_HH
#define UTILS_GRID_HH

#include <algorithm>
#include <cstddef>
#include <format>
#include <functional>
#include <optional>
#include <ranges>
#include <string_view>
#include <vector>

#include "utils/coordinate.hh"
#include "utils/input.hh"

namespace Utils {

template <typename T = char>
class Grid {
  int width_{};
  int height_{};
  std::vector<T> cells_{};

  [[nodiscard]] constexpr auto index(Coordinate at) const -> std::size_t {
    return (static_cast<std::size_t>(at.y) * static_cast<std::size_t>(width_)) +
           static_cast<std::size_t>(at.x);
  }

 public:
  constexpr Grid() = default;

  constexpr Grid(int width, int height, T fill = T{})
      : width_{width},
        height_{height},
        cells_(static_cast<std::size_t>(width * height), fill) {}

  // Grid<char>::from(INPUT) or Grid<int>::from(INPUT, [](char c) { ... })
  template <typename CONVERT = std::identity>
  [[nodiscard]] static constexpr auto from(std::string_view text,
                                           CONVERT convert = {}) -> Grid {
    const auto rows = lines(text);
    auto grid       = Grid{};
    grid.height_    = static_cast<int>(rows.size());
    grid.width_     = rows.empty() ? 0 : static_cast<int>(rows.front().size());
    for (const auto chr : rows | std::views::join)
      grid.cells_.push_back(convert(chr));
    return grid;
  }

  [[nodiscard]] constexpr auto width() const -> int { return width_; }
  [[nodiscard]] constexpr auto height() const -> int { return height_; }

  [[nodiscard]] constexpr auto contains(Coordinate at) const -> bool {
    return at.x >= 0 and at.x < width_ and at.y >= 0 and at.y < height_;
  }

  // Unchecked access
  [[nodiscard]] constexpr auto operator[](Coordinate at) -> T& {
    return cells_[index(at)];
  }

  [[nodiscard]] constexpr auto operator[](Coordinate at) const -> const T& {
    return cells_[index(at)];
  }

  // Checked access; `outside` for coordinates beyond the edge
  [[nodiscard]] constexpr auto get(Coordinate at, T outside = T{}) const -> T {
    return contains(at) ? (*this)[at] : outside;
  }

  // Row by row, left to right
  [[nodiscard]] constexpr auto coordinates() const {
    return std::views::cartesian_product(std::views::iota(0, height_),
                                         std::views::iota(0, width_))  //
           | std::views::transform([](auto row_column) {
               const auto [y, x] = row_column;
               return Coordinate{x, y};
             });
  }

  [[nodiscard]] constexpr auto find(const T& what) const
      -> std::optional<Coordinate> {
    for (const auto at : coordinates())
      if ((*this)[at] == what) return at;
    return std::nullopt;
  }

  [[nodiscard]] constexpr auto findAll(const T& what) const
      -> std::vector<Coordinate> {
    const auto matches = [&](auto at) { return (*this)[at] == what; };
    return coordinates()                  //
           | std::views::filter(matches)  //
           | std::ranges::to<std::vector>();
  }

  [[nodiscard]] constexpr auto operator==(const Grid&) const -> bool = default;
};

}  // namespace Utils

// std::println("{}", grid) for debugging
template <typename T>
struct std::formatter<Utils::Grid<T>> {
  constexpr auto parse(std::format_parse_context& context) {
    return context.begin();
  }

  auto format(const Utils::Grid<T>& grid, std::format_context& context) const {
    auto out = context.out();
    for (const auto at : grid.coordinates()) {
      out = std::format_to(out, "{}", grid[at]);
      if (at.x + 1 == grid.width()) *out++ = '\n';
    }
    return out;
  }
};

#endif  // UTILS_GRID_HH
