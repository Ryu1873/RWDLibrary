#pragma once

#include <cassert>
#include <queue>
#include <type_traits>
#include <utility>
#include <vector>

#include "common.hpp"

/**
 * @brief 負辺を含むグラフの単始点ベルマンフォード法で最短距離を求める。
 * @tparam T 辺の重み・距離を表す符号付き数値型 (デフォルト: long long)
 * @param g 隣接リスト g[u] = {{v, weight}, ...} (0-indexed)
 * @param start 始点 (デフォルト: 0)
 * @param inf 正の番兵値 (デフォルト: long long の場合 4e18)
 * @return 最短距離配列。未到達の頂点は inf、始点から到達可能な負閉路を経由して
 *         到達できる頂点は -inf。
 * @note 辺と単純路の重みは絶対値が inf 未満であること。
 *       時間計算量: O(N + NM)、追加空間計算量: O(N)
 */
template <typename T = long long>
std::vector<T> bellman_ford(
    const std::vector<std::vector<std::pair<long long, T>>>& g,
    long long start = 0,
    std::type_identity_t<T> inf = shortest_path_detail::default_inf<T>()) {
    const long long n = static_cast<long long>(g.size());
    assert(0 <= start && start < n);
    assert(inf > T{0});
    const T neg_inf = -inf;
    std::vector<T> dist(n, inf);
    dist[start] = T{0};

    std::vector<long long> sources;
    for (long long v = 0; v < n; ++v) {
        if (g[v].empty()) continue;
        sources.push_back(v);
        for ([[maybe_unused]] const auto& edge : g[v]) {
            assert(0 <= edge.first && edge.first < n);
        }
    }

    for (long long pass = 1; pass < n; ++pass) {
        bool updated = false;
        for (long long v : sources) {
            if (dist[v] == inf) continue;
            for (const auto& [to, weight] : g[v]) {
                const T candidate = shortest_path_detail::bounded_path_sum(dist[v], weight, inf);
                if (candidate < dist[to]) {
                    dist[to] = candidate;
                    updated = true;
                }
            }
        }
        if (!updated) break;
    }

    // N 回目に緩和できる頂点を起点に、負閉路の影響を伝播する。
    for (long long v : sources) {
        const T from = dist[v];
        if (from == inf || from == neg_inf) continue;
        for (const auto& [to, weight] : g[v]) {
            if (shortest_path_detail::bounded_path_sum(from, weight, inf) < dist[to]) {
                dist[to] = neg_inf;
            }
        }
    }
    std::queue<long long> pending;
    for (long long v = 0; v < n; ++v) {
        if (dist[v] == neg_inf) pending.push(v);
    }
    while (!pending.empty()) {
        const long long v = pending.front();
        pending.pop();
        for (const auto& edge : g[v]) {
            const long long to = edge.first;
            if (dist[to] == neg_inf) continue;
            dist[to] = neg_inf;
            pending.push(to);
        }
    }
    return dist;
}
