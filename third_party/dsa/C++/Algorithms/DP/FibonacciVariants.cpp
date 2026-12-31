// Fibonacci - other ways to compute it (the existing Fibonacci.cpp is the
// plain bottom-up table).
//   top-down     : recursion + memo table. Same O(n), but only computes
//                  the values actually needed.
//   O(1) space   : bottom-up that only keeps the last two values.
//   fast doubling: F(2k) = F(k) * (2F(k+1) - F(k)),
//                  F(2k+1) = F(k)^2 + F(k+1)^2. Halves n every step, so O(log n).
#include <iostream>
#include <utility>
#include <vector>
using namespace std;

/**
 * n-th Fibonacci number via memoised recursion. Time O(n), space O(n).
 *
 * @param n index in the sequence (F(0) = 0, F(1) = 1)
 * @param memo cache of already computed values (-1 means unknown)
 * @return F(n)
 */
long long topDown(int n, vector<long long> &memo) {
    if (n < 0 || n > 91 || static_cast<size_t>(n) >= memo.size()) {
        cout << "Fibonacci index or memo size is out of range.\n";
        return -1;
    }
    if (n <= 1)
        return n;
    if (memo[n] != -1)
        return memo[n];  // already solved this subproblem
    return memo[n] = topDown(n - 1, memo) + topDown(n - 2, memo);
}

/**
 * n-th Fibonacci number keeping only the previous two values. Time O(n),
 * space O(1).
 *
 * @param n index in the sequence
 * @return F(n)
 */
long long spaceOptimized(int n) {
    if (n < 0 || n > 91) {
        cout << "Fibonacci index must be between 0 and 91.\n";
        return -1;
    }
    if (n <= 1)
        return n;
    long long prev = 0, cur = 1;
    for (int i = 2; i <= n; i++) {
        long long next = prev + cur;
        prev = cur;
        cur = next;
    }
    return cur;
}

/**
 * Computes F(n) and F(n+1) together with the fast-doubling identities. Time
 * O(log n), space O(log n) for the recursion.
 * returns {F(n), F(n+1)}
 *
 * @param n index in the sequence
 * @return {F(n), F(n+1)}
 */
pair<long long, long long> fastDoubling(int n) {
    if (n < 0 || n > 91) {
        cout << "Fibonacci index must be between 0 and 91.\n";
        return {-1, -1};
    }
    if (n == 0)
        return {0, 1};
    auto [a, b] = fastDoubling(n / 2);  // a = F(k), b = F(k+1), k = n/2
    long long c = a * (2 * b - a);      // F(2k)
    long long d = a * a + b * b;        // F(2k+1)
    if (n % 2 == 0)
        return {c, d};
    return {d, c + d};
}

int main() {
    int n = 50;
    vector<long long> memo(n + 1, -1);

    cout << "Top-down      F(" << n << ") = " << topDown(n, memo) << "\n";
    cout << "O(1) space    F(" << n << ") = " << spaceOptimized(n) << "\n";
    cout << "Fast doubling F(" << n << ") = " << fastDoubling(n).first << "\n";
    return 0;
}
