// Fibonacci via bottom-up DP instead of naive recursion.
// The naive fib(n) = fib(n-1) + fib(n-2) recursion is O(2^n) because it
// recomputes the same subproblems over and over - caching those results
// in a table (or just walking up from the base cases like here) gets it
// down to O(n).
#include <iostream>
#include <vector>
using namespace std;

long long fibonacci(int n) {
    if (n < 0 || n > 92) {
        cout << "Fibonacci index must be between 0 and 92.\n";
        return -1;
    }
    if (n <= 1)
        return n;

    vector<long long> dp(n + 1);
    dp[0] = 0;
    dp[1] = 1;

    for (int i = 2; i <= n; i++)
        dp[i] = dp[i - 1] + dp[i - 2];

    return dp[n];
}

int main() {
    int n = 20;

    cout << "Fibonacci(" << n << ") = " << fibonacci(n) << endl;
    return 0;
}
