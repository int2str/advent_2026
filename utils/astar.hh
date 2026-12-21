#ifndef UTILS_ASTAR_HH
#define UTILS_ASTAR_HH

#include <concepts>
#include <functional>
#include <optional>
#include <queue>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include "utils/dijkstra.hh"

namespace Utils {

namespace Detail {

template <typename HEURISTIC, typename NODE, typename DISTANCE>
concept HeuristicFunction =
    std::invocable<HEURISTIC&, const NODE&> and
    (std::convertible_to<std::invoke_result_t<HEURISTIC&, const NODE&>,
                         DISTANCE> or
     std::same_as<
         std::remove_cvref_t<std::invoke_result_t<HEURISTIC&, const NODE&>>,
         std::optional<DISTANCE>>);

template <typename DISTANCE, typename HEURISTIC, typename NODE>
[[nodiscard]] auto evaluateHeuristic(HEURISTIC& heuristic, const NODE& node)
    -> std::optional<DISTANCE> {
  using Result =
      std::remove_cvref_t<std::invoke_result_t<HEURISTIC&, const NODE&>>;
  if constexpr (std::same_as<Result, std::optional<DISTANCE>>) {
    return std::invoke(heuristic, node);
  } else {
    return static_cast<DISTANCE>(std::invoke(heuristic, node));
  }
}

template <typename NODE, typename DISTANCE>
struct AStarEntry {
  DISTANCE estimate;
  DISTANCE distance;
  NODE node;
};

struct MinAStar {
  template <typename NODE, typename DISTANCE>
  [[nodiscard]] constexpr auto operator()(
      const AStarEntry<NODE, DISTANCE>& lhs,
      const AStarEntry<NODE, DISTANCE>& rhs) const -> bool {
    if (lhs.estimate != rhs.estimate) return lhs.estimate > rhs.estimate;
    return lhs.distance < rhs.distance;
  }
};

}  // namespace Detail

// Shortest distance from `start` to the closest node satisfying `is_goal`,
// guided by an admissible `heuristic(node)` returning either `Distance` or
// `std::optional<Distance>` (where `std::nullopt` prunes the node).
template <typename NODE, typename GOAL, typename ADJACENT, typename HEURISTIC,
          typename HASH = std::hash<NODE>>
  requires Detail::HashableNode<NODE, HASH> and
           std::predicate<GOAL&, const NODE&> and
           Detail::AdjacencyFunction<ADJACENT, NODE> and
           Detail::HeuristicFunction<HEURISTIC, NODE,
                                     Detail::DistanceOf<ADJACENT, NODE>>
[[nodiscard]] auto astar(const NODE& start, GOAL&& is_goal, ADJACENT&& adjacent,
                         HEURISTIC&& heuristic)
    -> std::optional<Detail::DistanceOf<ADJACENT, NODE>> {
  using Distance = Detail::DistanceOf<ADJACENT, NODE>;
  using Entry    = Detail::AStarEntry<NODE, Distance>;

  const auto start_h = Detail::evaluateHeuristic<Distance>(heuristic, start);
  if (not start_h) return std::nullopt;
  if constexpr (std::is_signed_v<Distance>) {
    contract_assert(*start_h >= Distance{});
  }

  auto distances = std::unordered_map<NODE, Distance, HASH>{};
  auto queue =
      std::priority_queue<Entry, std::vector<Entry>, Detail::MinAStar>{};

  distances.emplace(start, Distance{});
  queue.push(Entry{*start_h, Distance{}, start});

  while (not queue.empty()) {
    const auto [estimate, distance, current] = queue.top();
    queue.pop();

    if (distance > distances.at(current)) continue;
    if (std::invoke(is_goal, current)) return distance;

    for (const auto& edge : std::invoke(adjacent, current)) {
      const auto& neighbor = Detail::edgeTarget(edge);
      const auto weight    = Detail::edgeWeight<Distance>(edge);
      if constexpr (std::is_signed_v<Distance>) {
        contract_assert(weight >= Distance{});
      }

      const auto candidate = distance + weight;
      const auto found     = distances.find(neighbor);
      if (found != distances.end() and candidate >= found->second) continue;

      const auto neighbor_h =
          Detail::evaluateHeuristic<Distance>(heuristic, neighbor);
      if (not neighbor_h) continue;
      if constexpr (std::is_signed_v<Distance>) {
        contract_assert(*neighbor_h >= Distance{});
      }

      if (found != distances.end()) {
        found->second = candidate;
      } else {
        distances.emplace(neighbor, candidate);
      }
      queue.push(Entry{candidate + *neighbor_h, candidate, neighbor});
    }
  }

  return std::nullopt;
}

// Shortest distance from `start` to `target`.
template <typename NODE, typename TARGET, typename ADJACENT, typename HEURISTIC,
          typename HASH = std::hash<NODE>>
  requires Detail::HashableNode<NODE, HASH> and
           (not std::predicate<TARGET&, const NODE&>) and
           std::equality_comparable_with<NODE, TARGET> and
           Detail::AdjacencyFunction<ADJACENT, NODE> and
           Detail::HeuristicFunction<HEURISTIC, NODE,
                                     Detail::DistanceOf<ADJACENT, NODE>>
[[nodiscard]] auto astar(const NODE& start, const TARGET& target,
                         ADJACENT&& adjacent, HEURISTIC&& heuristic)
    -> std::optional<Detail::DistanceOf<ADJACENT, NODE>> {
  auto is_target = [&](const NODE& node) { return node == target; };
  return astar<NODE, decltype(is_target), ADJACENT, HEURISTIC, HASH>(
      start, std::move(is_target), std::forward<ADJACENT>(adjacent),
      std::forward<HEURISTIC>(heuristic));
}

}  // namespace Utils

#endif  // UTILS_ASTAR_HH
