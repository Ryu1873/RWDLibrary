#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <vector>

/**
 * @brief 階乗・階乗逆元・二項係数を計算する。
 * @tparam T ACL の modint など、整数からの構築・乗算・inv() を提供する型。
 * @note 計算済みの値は O(1) で取得できる。範囲の拡張は、追加する要素数に対して
 *       償却線形時間。階乗逆元の拡張では、さらに inv() を 1 回呼び出す。
 */
template <typename T>
class Combination {
public:
    Combination() = default;

    /** @brief 0! から n! までを前計算する (n >= 0)。 */
    explicit Combination(long long n) { fact(n); }

    /** @brief n! を返す (n >= 0)。 */
    T fact(long long n) {
        assert(n >= 0);
        const auto index = static_cast<std::size_t>(n);
        while (factorials_.size() <= index) {
            const auto i = static_cast<long long>(factorials_.size());
            factorials_.push_back(factorials_.back() * T(i));
        }
        return factorials_[index];
    }

    /** @brief (n!) の逆元を返す (n >= 0 かつ n! が可逆)。 */
    T finv(long long n) {
        assert(n >= 0);
        const auto index = static_cast<std::size_t>(n);
        const auto old_size = inverse_factorials_.size();
        if (index >= old_size) {
            const T inverse = fact(n).inv();
            inverse_factorials_.resize(index + 1, inverse);
            try {
                // 1 / (i-1)! = i / i!
                for (auto i = index; i > old_size; --i) {
                    const T factor(static_cast<long long>(i));
                    inverse_factorials_[i - 1] = inverse_factorials_[i] * factor;
                }
            } catch (...) {
                inverse_factorials_.resize(old_size, inverse);
                throw;
            }
        }
        return inverse_factorials_[index];
    }

    /**
     * @brief nCr を返す (n >= 0)。r < 0 または r > n なら 0 を返す。
     * @note 0 <= r <= n のとき、r! と (n-r)! が可逆であることを仮定する。
     */
    T binom(long long n, long long r) {
        assert(n >= 0);
        if (r < 0 || r > n) return T(0);
        const T numerator = fact(n);
        finv(std::max(r, n - r));
        return numerator * inverse_factorials_[static_cast<std::size_t>(r)] *
               inverse_factorials_[static_cast<std::size_t>(n - r)];
    }

private:
    std::vector<T> factorials_{T(1)};
    std::vector<T> inverse_factorials_{T(1)};
};
