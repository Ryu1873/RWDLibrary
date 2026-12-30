#pragma once

#include <algorithm>
#include <cassert>
#include <type_traits>
#include <utility>
#include <vector>

#include "common.hpp"

/**
 * @brief 隣接行列からワーシャルフロイド法で全頂点対の最短距離を求める。
 * @tparam T 辺の重み・距離を表す符号付き数値型
 * @param dist N × N の隣接行列。dist[u][v] は辺 u -> v の重み、辺がなければ inf。
 * @param inf 正の番兵値 (デフォルト: long long の場合 4e18)
 * @return dist[u][v] は u から v への最短距離。未到達は inf、負閉路を経由して
 *         到達できる頂点対は -inf。
 * @note 対角成分は min(dist[v][v], 0) で初期化する。辺と単純路の重みは絶対値が
 *       inf 未満であること。時間計算量: O(N^3)、空間計算量: O(N^2)
 */
template <typename T>
std::vector<std::vector<T>> warshall_floyd(
    std::vector<std::vector<T>> dist,
    std::type_identity_t<T> inf = shortest_path_detail::default_inf<T>()) {
    const long long n = static_cast<long long>(dist.size());
    assert(inf > T{0});
    for (long long v = 0; v < n; ++v) {
        assert(static_cast<long long>(dist[v].size()) == n);
        dist[v][v] = std::min(dist[v][v], T{0});
    }

    for (long long k = 0; k < n; ++k) {
        const auto& via = dist[k];
        for (auto& row : dist) {
            const T to_k = row[k];
            if (to_k == inf) continue;
            for (long long j = 0; j < n; ++j) {
                if (via[j] == inf) continue;
                const T candidate = shortest_path_detail::bounded_path_sum(to_k, via[j], inf);
                row[j] = std::min(row[j], candidate);
            }
        }
    }

    // dist[k][k] < 0 なら、k を経由する経路の重みは任意に小さくできる。
    for (long long k = 0; k < n; ++k) {
        const auto& via = dist[k];
        if (via[k] >= T{0}) continue;
        for (auto& row : dist) {
            if (row[k] == inf) continue;
            for (long long j = 0; j < n; ++j) {
                if (via[j] != inf) row[j] = -inf;
            }
        }
    }
    return dist;
}

/**
 * @brief 隣接リストからワーシャルフロイド法で全頂点対の最短距離を求める。
 * @tparam T 辺の重み・距離を表す符号付き数値型 (デフォルト: long long)
 * @param g 隣接リスト g[u] = {{v, weight}, ...} (0-indexed)
 * @param inf 正の番兵値 (デフォルト: long long の場合 4e18)
 * @return dist[u][v] は u から v への最短距離。未到達は inf、負閉路を経由して
 *         到達できる頂点対は -inf。
 * @note 辺と単純路の重みは絶対値が inf 未満であること。
 *       時間計算量: O(N^3 + M)、空間計算量: O(N^2)
 */
template <typename T = long long>
std::vector<std::vector<T>> warshall_floyd(
    const std::vector<std::vector<std::pair<long long, T>>>& g,
    std::type_identity_t<T> inf = shortest_path_detail::default_inf<T>()) {
    const long long n = static_cast<long long>(g.size());
    std::vector<std::vector<T>> dist(n, std::vector<T>(n, inf));
    for (long long v = 0; v < n; ++v) {
        for (const auto& [to, weight] : g[v]) {
            assert(0 <= to && to < n);
            dist[v][to] = std::min(dist[v][to], weight);
        }
    }
    return warshall_floyd(std::move(dist), inf);
}
