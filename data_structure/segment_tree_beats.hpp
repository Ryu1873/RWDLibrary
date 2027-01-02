#pragma once

#include <algorithm>
#include <cassert>
#include <concepts>
#include <functional>
#include <limits>
#include <vector>

/**
 * @brief 区間加算・代入・chmin・chmax・和・最小値・最大値を扱う Segment Tree Beats。
 * @tparam T 要素および取得値の型 (64 ビット以下の符号付き整数型、既定は long long)。
 * @note 添字は 0-indexed、区間は半開区間 [l, r)。構築時間・使用領域は O(N)。
 *       1 点操作と区間 add、update、sum、min、max は最悪 O(log N)。全操作を混ぜた Q 回の操作は
 *       合計 O((N + Q) log^2 N)。更新後の各要素と sum の返り値は T に収まること。
 */
template <std::signed_integral T = long long>
class SegmentTreeBeats {
private:
    static_assert(std::numeric_limits<T>::digits <= 63);
    using Wide = __int128;

    static constexpr T inf_ = std::numeric_limits<T>::max();
    static constexpr T neg_inf_ = std::numeric_limits<T>::lowest();

    struct Node {
        T min;
        T max;
        T second_min;
        T second_max;
        long long min_count;
        long long max_count;
        Wide sum;
        Wide lazy_add;
    };

    enum class Operation { Add, Update, Chmin, Chmax };

    long long n_ = 0;
    mutable std::vector<Node> nodes_;

    // 部分木を前順に詰めて格納する。左部分木のノード数は 2 * left_size - 1。
    static long long right_child(long long k, long long left_size) {
        return k + 2 * left_size;
    }

    static void apply_update(Node& node, long long len, T x) {
        node = {x, x, inf_, neg_inf_, len, len, static_cast<Wide>(x) * len, 0};
    }

    static void apply_add(Node& node, long long len, Wide x) {
        if (node.min == node.max) {
            apply_update(node, len, static_cast<T>(node.min + x));
            return;
        }
        node.min = static_cast<T>(node.min + x);
        node.max = static_cast<T>(node.max + x);
        node.second_min = static_cast<T>(node.second_min + x);
        node.second_max = static_cast<T>(node.second_max + x);
        node.sum += x * len;
        node.lazy_add += x;
    }

    static void apply_chmin(Node& node, long long len, T x) {
        if (node.max <= x) return;
        if (x <= node.min) {
            apply_update(node, len, x);
            return;
        }
        assert(node.second_max < x);
        node.sum += (static_cast<Wide>(x) - node.max) * node.max_count;
        if (node.second_min == node.max) node.second_min = x;
        node.max = x;
    }

    static void apply_chmax(Node& node, long long len, T x) {
        if (x <= node.min) return;
        if (node.max <= x) {
            apply_update(node, len, x);
            return;
        }
        assert(x < node.second_min);
        node.sum += (static_cast<Wide>(x) - node.min) * node.min_count;
        if (node.second_max == node.min) node.second_max = x;
        node.min = x;
    }

    void pull(long long k, long long right) {
        const Node& a = nodes_[k + 1];
        const Node& b = nodes_[right];
        T min = std::min(a.min, b.min);
        T max = std::max(a.max, b.max);
        nodes_[k] = {
            min,
            max,
            std::min(a.min == min ? a.second_min : a.min,
                     b.min == min ? b.second_min : b.min),
            std::max(a.max == max ? a.second_max : a.max,
                     b.max == max ? b.second_max : b.max),
            (a.min == min ? a.min_count : 0) + (b.min == min ? b.min_count : 0),
            (a.max == max ? a.max_count : 0) + (b.max == max ? b.max_count : 0),
            a.sum + b.sum,
            0,
        };
    }

    void push(long long k, long long left_len, long long right_len) const {
        Node& node = nodes_[k];
        Node& left = nodes_[k + 1];
        Node& right = nodes_[right_child(k, left_len)];
        // 一様な区間は子への代入として伝播できる。
        if (node.min == node.max) {
            apply_update(left, left_len, node.min);
            apply_update(right, right_len, node.min);
            return;
        }

        // 加算前の座標で極値を丸め、子の古い極値が加算で T を超えるのを防ぐ。
        const T lower = static_cast<T>(node.min - node.lazy_add);
        const T upper = static_cast<T>(node.max - node.lazy_add);
        apply_chmin(left, left_len, upper);
        apply_chmin(right, right_len, upper);
        apply_chmax(left, left_len, lower);
        apply_chmax(right, right_len, lower);
        if (node.lazy_add != 0) {
            apply_add(left, left_len, node.lazy_add);
            apply_add(right, right_len, node.lazy_add);
            node.lazy_add = 0;
        }
    }

    template <typename InitialValue>
    void build(long long k, long long left, long long right, const InitialValue& initial_value) {
        if (right - left == 1) {
            apply_update(nodes_[k], 1, initial_value(left));
            return;
        }
        long long mid = left + (right - left) / 2;
        long long child = right_child(k, mid - left);
        build(k + 1, left, mid, initial_value);
        build(child, mid, right, initial_value);
        pull(k, child);
    }

    template <typename InitialValue>
    void initialize(const InitialValue& initial_value) {
        if (n_ == 0) return;
        nodes_.resize(2 * n_ - 1);
        build(0, 0, n_, initial_value);
    }

    template <Operation Op>
    void modify(long long k, long long left, long long right, long long l, long long r, T x) {
        Node& node = nodes_[k];
        if constexpr (Op == Operation::Chmin) {
            if (node.max <= x) return;
        } else if constexpr (Op == Operation::Chmax) {
            if (x <= node.min) return;
        }

        if (l <= left && right <= r) {
            if constexpr (Op == Operation::Add) {
                apply_add(node, right - left, x);
                return;
            } else if constexpr (Op == Operation::Update) {
                apply_update(node, right - left, x);
                return;
            } else if constexpr (Op == Operation::Chmin) {
                if (x <= node.min || node.second_max < x) {
                    apply_chmin(node, right - left, x);
                    return;
                }
            } else {
                if (node.max <= x || x < node.second_min) {
                    apply_chmax(node, right - left, x);
                    return;
                }
            }
        }

        long long mid = left + (right - left) / 2;
        long long child = right_child(k, mid - left);
        push(k, mid - left, right - mid);
        if (l < mid) modify<Op>(k + 1, left, mid, l, r, x);
        if (mid < r) modify<Op>(child, mid, right, l, r, x);
        pull(k, child);
    }

    template <Operation Op>
    void modify(long long l, long long r, T x) {
        assert(0 <= l && l <= r && r <= n_);
        if (l < r) modify<Op>(0, 0, n_, l, r, x);
    }

    template <Operation Op>
    void modify(long long p, T x) {
        assert(0 <= p && p < n_);
        modify<Op>(0, 0, n_, p, p + 1, x);
    }

    template <auto Member, typename Combine>
    auto query(long long k, long long left, long long right,
               long long l, long long r, Combine combine) const {
        if (l <= left && right <= r) return nodes_[k].*Member;

        long long mid = left + (right - left) / 2;
        long long child = right_child(k, mid - left);
        push(k, mid - left, right - mid);
        if (r <= mid) return query<Member>(k + 1, left, mid, l, r, combine);
        if (mid <= l) return query<Member>(child, mid, right, l, r, combine);
        return combine(query<Member>(k + 1, left, mid, l, r, combine),
                       query<Member>(child, mid, right, l, r, combine));
    }

    template <auto Member, typename Result, typename Combine>
    Result query(long long l, long long r, Result identity, Combine combine) const {
        assert(0 <= l && l <= r && r <= n_);
        if (l == r) return identity;
        return query<Member>(0, 0, n_, l, r, combine);
    }

public:
    SegmentTreeBeats() = default;

    /** @brief 長さ n の配列を構築し、全要素を value で初期化する。 */
    explicit SegmentTreeBeats(long long n, T value = T{}) : n_(n) {
        assert(n >= 0);
        initialize([value](long long) { return value; });
    }

    /** @brief 初期配列 values から構築する。 */
    explicit SegmentTreeBeats(const std::vector<T>& values)
        : n_(static_cast<long long>(values.size())) {
        initialize([&values](long long i) { return values[i]; });
    }

    long long size() const noexcept { return n_; }
    bool empty() const noexcept { return n_ == 0; }

    /** @brief [l, r) の各要素に x を加える。 */
    void add(long long l, long long r, T x) { modify<Operation::Add>(l, r, x); }

    /** @brief a[p] に x を加える。 */
    void add(long long p, T x) { modify<Operation::Add>(p, x); }

    /** @brief [l, r) の各要素に x を代入する。 */
    void update(long long l, long long r, T x) { modify<Operation::Update>(l, r, x); }

    /** @brief a[p] に x を代入する。 */
    void update(long long p, T x) { modify<Operation::Update>(p, x); }

    /** @brief [l, r) の各要素 a[i] を min(a[i], x) にする。 */
    void chmin(long long l, long long r, T x) { modify<Operation::Chmin>(l, r, x); }

    /** @brief a[p] を min(a[p], x) にする。 */
    void chmin(long long p, T x) { modify<Operation::Chmin>(p, x); }

    /** @brief [l, r) の各要素 a[i] を max(a[i], x) にする。 */
    void chmax(long long l, long long r, T x) { modify<Operation::Chmax>(l, r, x); }

    /** @brief a[p] を max(a[p], x) にする。 */
    void chmax(long long p, T x) { modify<Operation::Chmax>(p, x); }

    /** @brief a[p] を返す。 */
    T get(long long p) const {
        assert(0 <= p && p < n_);
        return min(p, p + 1);
    }

    /** @brief [l, r) の和を返す。空区間では 0。 */
    T sum(long long l, long long r) const {
        return static_cast<T>(query<&Node::sum>(l, r, Wide{0}, std::plus<>{}));
    }

    /** @brief [l, r) の最小値を返す。空区間では numeric_limits<T>::max()。 */
    T min(long long l, long long r) const {
        return query<&Node::min>(l, r, inf_, [](T a, T b) { return std::min(a, b); });
    }

    /** @brief [l, r) の最大値を返す。空区間では numeric_limits<T>::lowest()。 */
    T max(long long l, long long r) const {
        return query<&Node::max>(l, r, neg_inf_, [](T a, T b) { return std::max(a, b); });
    }
};
