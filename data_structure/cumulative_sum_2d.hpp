#pragma once

#include <cassert>
#include <vector>

/**
 * @brief 0-indexed の H 行 W 列の二次元累積和 (x が行、y が列)。
 * @tparam T 要素と累積和の型 (デフォルトは long long)。T{} は加算の単位元。
 */
template <typename T = long long>
class CumulativeSum2D {
public:
    /** @brief 全要素が 0 の H 行 W 列の配列を構築する (h, w >= 0)。 */
    CumulativeSum2D(long long h, long long w) : height_(h), width_(w) {
        assert(h >= 0 && w >= 0);
        if (h > 0 && w > 0) {
            values_.assign(h, std::vector<T>(w));
        }
    }

    /** @brief 長方形の二次元配列をコピーして構築する。空配列は 0 行 0 列とする。 */
    explicit CumulativeSum2D(const std::vector<std::vector<T>>& values)
        : height_(static_cast<long long>(values.size())),
          width_(values.empty() ? 0 : static_cast<long long>(values.front().size())),
          values_(values) {
        for ([[maybe_unused]] const auto& row : values) {
            assert(static_cast<long long>(row.size()) == width_);
        }
    }

    /** @brief (x, y) に v を加える。次の build() または sum() で累積和を更新する。O(1)。 */
    void add(long long x, long long y, const T& v) {
        assert(0 <= x && x < height_ && 0 <= y && y < width_);
        built_ = false;
        values_[x][y] += v;
    }

    /** @brief 累積和を計算する。初回と加算後は O(HW)、計算済みなら O(1)。 */
    void build() {
        if (built_) return;
        if (height_ == 0 || width_ == 0) {
            built_ = true;
            return;
        }
        if (prefix_.empty()) {
            prefix_ = std::vector<std::vector<T>>(height_ + 1, std::vector<T>(width_ + 1));
        }
        for (long long x = 0; x < height_; ++x) {
            T row_sum{};
            for (long long y = 0; y < width_; ++y) {
                row_sum += values_[x][y];
                prefix_[x + 1][y + 1] = prefix_[x][y + 1] + row_sum;
            }
        }
        built_ = true;
    }

    /**
     * @brief 半開区間 [xl, xr) × [yl, yr) の和を返す。空範囲の和は 0。
     * @note 必要に応じて build() を自動で呼ぶ。構築済みの場合は O(1)。
     */
    T sum(long long xl, long long xr, long long yl, long long yr) {
        assert(0 <= xl && xl <= xr && xr <= height_);
        assert(0 <= yl && yl <= yr && yr <= width_);
        build();
        if (xl == xr || yl == yr) return T{};
        return (prefix_[xr][yr] - prefix_[xl][yr]) -
               (prefix_[xr][yl] - prefix_[xl][yl]);
    }

private:
    long long height_;
    long long width_;
    std::vector<std::vector<T>> values_;
    // prefix_[x][y] は [0, x) × [0, y) の和。
    std::vector<std::vector<T>> prefix_;
    bool built_ = false;
};
