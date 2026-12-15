#ifndef UTILS_DIJKSTRA_HH
#define UTILS_DIJKSTRA_HH

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <queue>
#include <ranges>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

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

template <typename NODE, typename DISTANCE, typename HASH = std::hash<NODE>>
struct DijkstraResult {
  std::unordered_map<NODE, DISTANCE, HASH> distances;
  std::unordered_map<NODE, std::unordered_set<NODE, HASH>, HASH> previous;

  [[nodiscard]] auto distanceTo(const NODE& target) const
      -> std::optional<DISTANCE> {
    const auto found = distances.find(target);
    if (found == distances.end()) return std::nullopt;
    return found->second;
  }

  [[nodiscard]] auto pathTo(const NODE& target) const -> std::vector<NODE> {
    if (not distances.contains(target)) return {};

    auto queue = std::queue<NODE>{};
    queue.push(target);
    auto next_node = std::unordered_map<NODE, NODE, HASH>{};
    auto visited   = std::unordered_set<NODE, HASH>{target};

    while (not queue.empty()) {
      const auto current = std::move(queue.front());
      queue.pop();

      const auto found = previous.find(current);
      if (found == previous.end() or found->second.empty()) {
        auto path = std::vector<NODE>{};
        path.push_back(current);
        while (path.back() != target) {
          path.push_back(next_node.at(path.back()));
        }
        return path;
      }

      for (const auto& predecessor : found->second) {
        if (visited.insert(predecessor).second) {
          next_node.emplace(predecessor, current);
          queue.push(predecessor);
        }
      }
    }

    return {};
  }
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

template <typename NODE, typename DISTANCE>
struct QueueEntry {
  DISTANCE distance;
  NODE node;
};

struct MinDistance {
  template <typename NODE, typename DISTANCE>
  [[nodiscard]] constexpr auto operator()(
      const QueueEntry<NODE, DISTANCE>& lhs,
      const QueueEntry<NODE, DISTANCE>& rhs) const -> bool {
    return lhs.distance > rhs.distance;
  }
};

template <typename EDGE>
[[nodiscard]] constexpr auto edgeTarget(const EDGE& edge) -> const auto& {
  if constexpr (is_weighted_edge<EDGE>) {
    return edge.target;
  } else {
    return edge;
  }
}

template <typename DISTANCE, typename EDGE>
[[nodiscard]] constexpr auto edgeWeight(const EDGE& edge) -> DISTANCE {
  if constexpr (is_weighted_edge<EDGE>) {
    return edge.weight;
  } else {
    return DISTANCE{1};
  }
}

}  // namespace Detail

// Single-source shortest paths to every reachable node.
// `adjacent(node)` returns any input range of either `WeightedEdge<NODE, D>`
// or bare `NODE` (treated as unit weight).
template <typename NODE, typename ADJACENT, typename HASH = std::hash<NODE>>
  requires Detail::HashableNode<NODE, HASH> and
           Detail::AdjacencyFunction<ADJACENT, NODE>
[[nodiscard]] auto dijkstra(const NODE& start, ADJACENT&& adjacent)
    -> DijkstraResult<NODE, Detail::DistanceOf<ADJACENT, NODE>, HASH> {
  using Distance = Detail::DistanceOf<ADJACENT, NODE>;
  using Entry    = Detail::QueueEntry<NODE, Distance>;

  auto result    = DijkstraResult<NODE, Distance, HASH>{};
  auto finalized = std::unordered_set<NODE, HASH>{};
  auto queue =
      std::priority_queue<Entry, std::vector<Entry>, Detail::MinDistance>{};

  result.distances.emplace(start, Distance{});
  queue.push(Entry{Distance{}, start});

  while (not queue.empty()) {
    const auto [distance, current] = queue.top();
    queue.pop();

    if (distance > result.distances.at(current)) continue;
    finalized.insert(current);

    for (const auto& edge : std::invoke(adjacent, current)) {
      const auto& neighbor = Detail::edgeTarget(edge);
      const auto weight    = Detail::edgeWeight<Distance>(edge);
      if constexpr (std::is_signed_v<Distance>) {
        contract_assert(weight >= Distance{});
      }

      const auto candidate = distance + weight;
      const auto [iter, is_new] =
          result.distances.try_emplace(neighbor, candidate);
      if (is_new or candidate < iter->second) {
        iter->second              = candidate;
        result.previous[neighbor] = {current};
        queue.push(Entry{candidate, neighbor});
      } else if (candidate == iter->second and
                 not finalized.contains(neighbor)) {
        result.previous[neighbor].insert(current);
      }
    }
  }

  return result;
}

// Shortest distance from `start` to the closest node satisfying `is_goal`.
template <typename NODE, typename GOAL, typename ADJACENT,
          typename HASH = std::hash<NODE>>
  requires Detail::HashableNode<NODE, HASH> and
           std::predicate<GOAL&, const NODE&> and
           Detail::AdjacencyFunction<ADJACENT, NODE>
[[nodiscard]] auto dijkstra(const NODE& start, GOAL&& is_goal,
                            ADJACENT&& adjacent)
    -> std::optional<Detail::DistanceOf<ADJACENT, NODE>> {
  using Distance = Detail::DistanceOf<ADJACENT, NODE>;
  using Entry    = Detail::QueueEntry<NODE, Distance>;

  auto distances = std::unordered_map<NODE, Distance, HASH>{};
  auto queue =
      std::priority_queue<Entry, std::vector<Entry>, Detail::MinDistance>{};

  distances.emplace(start, Distance{});
  queue.push(Entry{Distance{}, start});

  while (not queue.empty()) {
    const auto [distance, current] = queue.top();
    queue.pop();

    if (distance > distances.at(current)) continue;
    if (std::invoke(is_goal, current)) return distance;

    for (const auto& edge : std::invoke(adjacent, current)) {
      const auto& neighbor = Detail::edgeTarget(edge);
      const auto weight    = Detail::edgeWeight<Distance>(edge);
      if constexpr (std::is_signed_v<Distance>) {
        contract_assert(weight >= Distance{});
      }

      const auto candidate      = distance + weight;
      const auto [iter, is_new] = distances.try_emplace(neighbor, candidate);
      if (is_new or candidate < iter->second) {
        iter->second = candidate;
        queue.push(Entry{candidate, neighbor});
      }
    }
  }

  return std::nullopt;
}

// Shortest distance from `start` to `target`.
template <typename NODE, typename TARGET, typename ADJACENT,
          typename HASH = std::hash<NODE>>
  requires Detail::HashableNode<NODE, HASH> and
           (not std::predicate<TARGET&, const NODE&>) and
           std::equality_comparable_with<NODE, TARGET> and
           Detail::AdjacencyFunction<ADJACENT, NODE>
[[nodiscard]] auto dijkstra(const NODE& start, const TARGET& target,
                            ADJACENT&& adjacent)
    -> std::optional<Detail::DistanceOf<ADJACENT, NODE>> {
  auto is_target = [&](const NODE& node) { return node == target; };
  return dijkstra<NODE, decltype(is_target), ADJACENT, HASH>(
      start, std::move(is_target), std::forward<ADJACENT>(adjacent));
}

}  // namespace Utils

#endif  // UTILS_DIJKSTRA_HH
