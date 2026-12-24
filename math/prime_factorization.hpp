#pragma once

#include <algorithm>
#include <bit>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace prime_factorization_detail {

using Word = unsigned long long;

inline Word multiply_mod(Word a, Word b, Word mod) {
    return static_cast<Word>(static_cast<unsigned __int128>(a) * b % mod);
}

inline Word power_mod(Word base, Word exponent, Word mod) {
    Word result = 1;
    for (; exponent > 0; exponent >>= 1) {
        if (exponent & 1) result = multiply_mod(result, base, mod);
        base = multiply_mod(base, base, mod);
    }
    return result;
}

// 小さい素因数を取り除いた奇数 n > 1 に対する決定的 Miller–Rabin 法。
inline bool is_prime(Word n) {
    constexpr Word bases[] = {2, 325, 9375, 28178, 450775, 9780504, 1795265022};
    const long long shift = std::countr_zero(n - 1);
    const Word odd_part = (n - 1) >> shift;
    for (const Word base : bases) {
        if (base % n == 0) continue;
        Word residue = power_mod(base % n, odd_part, n);
        if (residue == 1) continue;
        for (long long i = 1; i < shift && residue != n - 1; ++i) {
            residue = multiply_mod(residue, residue, n);
        }
        if (residue != n - 1) return false;
    }
    return true;
}

inline Word absolute_difference(Word a, Word b) {
    return a < b ? b - a : a - b;
}

// Pollard の ρ 法の Brent 版。合成数 n の非自明な因数を一つ返す。
inline Word find_factor(Word n) {
    constexpr Word batch_size = 64;
    constexpr Word max_span = 1ULL << 18;
    static thread_local std::mt19937_64 engine(std::random_device{}());
    std::uniform_int_distribution<Word> parameter(1, n - 1);

    for (;;) {
        const Word constant = parameter(engine);
        const auto next = [n, constant](Word x) {
            return static_cast<Word>((static_cast<unsigned __int128>(x) * x + constant) % n);
        };
        Word y = parameter(engine);
        Word divisor = 1;
        for (Word span = 1; span <= max_span && divisor == 1; span *= 2) {
            const Word x = y;
            for (Word i = 0; i < span; ++i) y = next(y);

            for (Word offset = 0; offset < span && divisor == 1; offset += batch_size) {
                const Word count = std::min(batch_size, span - offset);
                const Word batch_start = y;
                Word product = 1;
                for (Word i = 0; i < count; ++i) {
                    y = next(y);
                    product = multiply_mod(product, absolute_difference(x, y), n);
                }
                divisor = std::gcd(product, n);
                if (divisor == 1) continue;
                if (divisor < n) return divisor;

                // 積の gcd が n なら、この区間の差を個別に調べる。
                Word probe = batch_start;
                for (Word i = 0; i < count; ++i) {
                    probe = next(probe);
                    const Word factor = std::gcd(absolute_difference(x, probe), n);
                    if (1 < factor && factor < n) return factor;
                }
            }
        }
    }
}

inline void collect_factors(Word n, std::vector<long long>& factors) {
    if (n == 1) return;
    if (is_prime(n)) {
        factors.push_back(static_cast<long long>(n));
        return;
    }
    const Word divisor = find_factor(n);
    collect_factors(divisor, factors);
    collect_factors(n / divisor, factors);
}

}  // namespace prime_factorization_detail

/**
 * @brief 64 ビットの正整数 n を素因数分解する。
 * @return (素因数, 指数) のペアを素因数の昇順で返す。n = 1 のときは空。
 * @throws std::invalid_argument n <= 0 のとき。
 * @note 前計算は不要。64 ビット演算を O(1) とすると、決定的な素数判定は O(log n)。
 *       乱択による因数探索 1 回は、対象の最小素因数を p として期待 O(sqrt(p))。
 *       n が同程度の 2 素数の積なら期待 O(n^(1/4))。追加メモリは O(log n)。
 *       コンパイラの unsigned __int128 拡張が必要。
 */
[[nodiscard]] inline std::vector<std::pair<long long, long long>> prime_factorization(long long n) {
    if (n <= 0) throw std::invalid_argument("prime_factorization requires a positive integer");

    using prime_factorization_detail::Word;
    constexpr Word small_primes[] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};
    Word remaining = static_cast<Word>(n);
    std::vector<long long> factors;
    for (const Word prime : small_primes) {
        while (remaining % prime == 0) {
            factors.push_back(static_cast<long long>(prime));
            remaining /= prime;
        }
    }
    prime_factorization_detail::collect_factors(remaining, factors);
    std::sort(factors.begin(), factors.end());

    std::vector<std::pair<long long, long long>> result;
    for (const long long prime : factors) {
        if (result.empty() || result.back().first != prime) {
            result.emplace_back(prime, 1);
        } else {
            ++result.back().second;
        }
    }
    return result;
}
