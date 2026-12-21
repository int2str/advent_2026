#ifndef UTILS_DIJKSTRA_HH
#define UTILS_DIJKSTRA_HH

#include <concepts>
#include <functional>
#include <optional>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "utils/astar.hh"
#include "utils/graph.hh"

namespace Utils {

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
      Detail::checkNonNegative(weight);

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

// Shortest distance from `start` to the closest node satisfying `is_goal`:
// A* without a heuristic.
template <typename NODE, typename GOAL, typename ADJACENT,
          typename HASH = std::hash<NODE>>
  requires Detail::HashableNode<NODE, HASH> and
           std::predicate<GOAL&, const NODE&> and
           Detail::AdjacencyFunction<ADJACENT, NODE>
[[nodiscard]] auto dijkstra(const NODE& start, GOAL&& is_goal,
                            ADJACENT&& adjacent)
    -> std::optional<Detail::DistanceOf<ADJACENT, NODE>> {
  using NoHeuristic = Detail::ZeroHeuristic<Detail::DistanceOf<ADJACENT, NODE>>;
  return astar<NODE, GOAL, ADJACENT, NoHeuristic, HASH>(
      start, std::forward<GOAL>(is_goal), std::forward<ADJACENT>(adjacent),
      NoHeuristic{});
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
