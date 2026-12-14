#pragma once

#include <concepts>
#include <numeric>
#include <string>

/**
 * @brief mod 998244353 の値から既約分数 (分子, 分母) を復元する。
 * @param residue mod 値。負の値も受け付ける。
 * @param max_numerator 分子の絶対値の上限 A (A >= 0)。
 * @param max_denominator 正の分母の上限 B (B >= 1)。
 * @return 既約分数を "-7/12" のように表す文字列。分母が 1 のときは分子のみ。
 *         候補が存在しない場合や、上限が無効な場合は "(undetermined)"。
 *         有効な上限は 2AB < 998244353 を満たす。
 * @note 元の既約分数が上限内にあれば一意に復元できる。時間計算量は O(log 998244353)。
 */
[[nodiscard]] inline std::string
rational_reconstruction(long long residue, long long max_numerator = 22'341,
                        long long max_denominator = 22'341) {
    constexpr long long modulus = 998'244'353;
    if (max_numerator < 0 || max_denominator <= 0 ||
        max_numerator > (modulus - 1) / 2 / max_denominator) {
        return "(undetermined)";
    }

    residue %= modulus;
    if (residue < 0) residue += modulus;

    long long previous_remainder = modulus, remainder = residue;
    long long previous_denominator = 0, denominator = 1;
    // remainder ≡ residue * denominator (mod modulus) を保つ。
    while (remainder > max_numerator) {
        const long long quotient = previous_remainder / remainder;
        const long long next_remainder = previous_remainder % remainder;
        const long long next_denominator = previous_denominator - quotient * denominator;
        previous_remainder = remainder;
        remainder = next_remainder;
        previous_denominator = denominator;
        denominator = next_denominator;
    }

    if (denominator < 0) {
        remainder = -remainder;
        denominator = -denominator;
    }
    if (denominator > max_denominator || std::gcd(remainder, denominator) != 1) {
        return "(undetermined)";
    }
    std::string result = std::to_string(remainder);
    if (denominator != 1) {
        result += '/';
        result += std::to_string(denominator);
    }
    return result;
}

/**
 * @brief ACL の modint などを直接受け取る。法が 998244353 以外なら "(undetermined)"。
 */
template <typename Mint>
    requires requires(const Mint& value) {
        { value.mod() } -> std::convertible_to<long long>;
        { value.val() } -> std::convertible_to<long long>;
    }
[[nodiscard]] std::string
rational_reconstruction(const Mint& value, long long max_numerator = 22'341,
                        long long max_denominator = 22'341) {
    if (value.mod() != 998'244'353) return "(undetermined)";
    return rational_reconstruction(value.val(), max_numerator, max_denominator);
}
