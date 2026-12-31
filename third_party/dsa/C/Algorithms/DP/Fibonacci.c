// Fibonacci via bottom-up DP instead of naive recursion - naive doubles
// the work at every level (O(2^n)), this just fills a table left to
// right in O(n) since each number only depends on the two before it.
#include <stdio.h>

long long fibonacci(int n) {
  if (n < 0 || n > 92) {
    printf("Fibonacci index must be between 0 and 92.\n");
    return -1;
  }
  if (n <= 1)
    return n;

  long long dp[n + 1];
  dp[0] = 0;
  dp[1] = 1;

  for (int i = 2; i <= n; i++)
    dp[i] = dp[i - 1] + dp[i - 2];

  return dp[n];
}

int main() {
  int n = 20;

  printf("Fibonacci(%d) = %lld\n", n, fibonacci(n));
  return 0;
}
