#ifndef UTILS_GRID_HH
#define UTILS_GRID_HH

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <format>
#include <functional>
#include <iterator>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "utils/coordinate.hh"
#include "utils/input.hh"

namespace Utils {

template <typename T = char>
class Grid {
  static_assert(not std::same_as<T, bool>,
                "Use Grid<std::uint8_t> instead of Grid<bool>");

  int width_{};
  int height_{};
  std::vector<T> cells_{};

  // Same as contains(at): GCC 16 rejects member calls in this precondition
  // during constant evaluation when index() is reached through get().
  [[nodiscard]] constexpr auto index(Coordinate at) const -> std::size_t
      pre(at.x >= 0 and at.x < width_ and at.y >= 0 and at.y < height_) {
    return (static_cast<std::size_t>(at.y) * static_cast<std::size_t>(width_)) +
           static_cast<std::size_t>(at.x);
  }

 public:
  constexpr Grid() = default;

  constexpr Grid(int width, int height, T fill = T{})
      pre(width >= 0 and height >= 0)
      : width_{width},
        height_{height},
        cells_(
            static_cast<std::size_t>(width) * static_cast<std::size_t>(height),
            fill) {}

  // Grid<char>::from(INPUT) or Grid<int>::from(INPUT, [](char c) { ... })
  template <typename CONVERT = std::identity>
  [[nodiscard]] static constexpr auto from(std::string_view text,
                                           CONVERT convert = {}) -> Grid {
    const auto rows = lines(text);
    auto grid       = Grid{};
    grid.height_    = static_cast<int>(rows.size());
    grid.width_     = rows.empty() ? 0 : static_cast<int>(rows.front().size());
    // Not inline in contract_assert: GCC 16 rejects it in constant evaluation
    const auto rectangular = std::ranges::all_of(rows, [&](const auto row) {
      return static_cast<int>(row.size()) == grid.width_;
    });
    contract_assert(rectangular);
    grid.cells_.reserve(static_cast<std::size_t>(grid.width_) *
                        static_cast<std::size_t>(grid.height_));
    grid.cells_.append_range(rows | std::views::join |
                             std::views::transform(convert));
    return grid;
  }

  [[nodiscard]] constexpr auto width() const -> int { return width_; }
  [[nodiscard]] constexpr auto height() const -> int { return height_; }
  [[nodiscard]] constexpr auto empty() const -> bool { return cells_.empty(); }

  [[nodiscard]] constexpr auto cells(this auto& self) {
    return std::span{self.cells_};
  }

  [[nodiscard]] constexpr auto contains(Coordinate at) const -> bool {
    return at.x >= 0 and at.x < width_ and at.y >= 0 and at.y < height_;
  }

  // `at` must be inside the grid (contract precondition)
  [[nodiscard]] constexpr auto operator[](this auto&& self, Coordinate at)
      -> decltype(auto) {
    return std::forward_like<decltype(self)>(self.cells_[self.index(at)]);
  }

  [[nodiscard]] constexpr auto operator[](this auto&& self, int x, int y)
      -> decltype(auto) {
    return std::forward<decltype(self)>(self)[Coordinate{x, y}];
  }

  // Any coordinate; `outside` for coordinates beyond the edge
  [[nodiscard]] constexpr auto get(Coordinate at, T outside = T{}) const -> T {
    return contains(at) ? (*this)[at] : outside;
  }

  // Up, right, down, left; skipping cells beyond the edge and `wall` cells
  [[nodiscard]] constexpr auto walkable_neighbors(Coordinate at,
                                                  const T& wall) const {
    return at.neighbors4()  //
           | std::views::filter([this, wall](Coordinate next) {
               return get(next, wall) != wall;
             });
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
    const auto found = std::ranges::find(cells_, what);
    if (found == cells_.end()) return std::nullopt;
    const auto offset = static_cast<int>(found - cells_.begin());
    return Coordinate{offset % width_, offset / width_};
  }

  [[nodiscard]] constexpr auto find_all(const T& what) const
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

namespace Utils {

template <typename T>
void testrunner_print(std::string& out, const Grid<T>& grid) {
  std::format_to(std::back_inserter(out), "{}", grid);
}

}  // namespace Utils

#endif  // UTILS_GRID_HH
