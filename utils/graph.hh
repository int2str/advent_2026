#ifndef UTILS_GRAPH_HH
#define UTILS_GRAPH_HH

// Edges and adjacency concepts shared by the shortest path searches.

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <ranges>
#include <type_traits>

namespace Utils {

template <typename NODE, typename DISTANCE = std::int64_t>
struct WeightedEdge {
  using NodeType     = NODE;
  using DistanceType = DISTANCE;

  NODE target;
  DISTANCE weight{1};

  [[nodiscard]] constexpr auto operator==(const WeightedEdge&) const
      -> bool = default;
};

namespace Detail {

template <typename T>
inline constexpr bool is_weighted_edge = false;

template <typename NODE, typename DISTANCE>
inline constexpr bool is_weighted_edge<WeightedEdge<NODE, DISTANCE>> = true;

template <typename EDGE, typename NODE>
concept EdgeFor =
    std::same_as<std::remove_cvref_t<EDGE>, NODE> or
    (is_weighted_edge<std::remove_cvref_t<EDGE>> and
     std::same_as<typename std::remove_cvref_t<EDGE>::NodeType, NODE>);

template <typename EDGE, typename NODE>
struct EdgeDistance {
  using Type = std::int64_t;
};

template <typename NODE, typename DISTANCE>
struct EdgeDistance<WeightedEdge<NODE, DISTANCE>, NODE> {
  using Type = DISTANCE;
};

template <typename NODE, typename HASH>
concept HashableNode =
    std::equality_comparable<NODE> and std::copy_constructible<NODE> and
    requires(const HASH& hash, const NODE& node) {
      { hash(node) } -> std::convertible_to<std::size_t>;
    };

template <typename ADJACENT, typename NODE>
concept AdjacencyFunction =
    std::invocable<ADJACENT&, const NODE&> and
    std::ranges::input_range<std::invoke_result_t<ADJACENT&, const NODE&>> and
    EdgeFor<std::ranges::range_value_t<
                std::invoke_result_t<ADJACENT&, const NODE&>>,
            NODE>;

template <typename ADJACENT, typename NODE>
using DistanceOf =
    typename EdgeDistance<std::remove_cvref_t<std::ranges::range_value_t<
                              std::invoke_result_t<ADJACENT&, const NODE&>>>,
                          NODE>::Type;

template <typename EDGE>
[[nodiscard]] constexpr auto edge_target(const EDGE& edge) -> const auto& {
  if constexpr (is_weighted_edge<EDGE>) {
    return edge.target;
  } else {
    return edge;
  }
}

template <typename DISTANCE, typename EDGE>
[[nodiscard]] constexpr auto edge_weight(const EDGE& edge) -> DISTANCE {
  if constexpr (is_weighted_edge<EDGE>) {
    return edge.weight;
  } else {
    return DISTANCE{1};
  }
}

// Edge weights and heuristics must not be negative; unsigned ones never are.
template <typename DISTANCE>
constexpr void check_non_negative(DISTANCE value) {
  if constexpr (std::is_signed_v<DISTANCE>) {
    contract_assert(value >= DISTANCE{});
  }
}

}  // namespace Detail

}  // namespace Utils

#endif  // UTILS_GRAPH_HH
