// Matrix Chain Multiplication - the matrices themselves are never
// multiplied here, we're just deciding the cheapest order to parenthesize
// the chain in, since (AB)C and A(BC) cost wildly different numbers of
// scalar multiplications. dims[] holds the chain of dimensions, so
// matrix i has size dims[i-1] x dims[i]. dp[i][j] = min cost to multiply
// matrices i..j. O(n^3).
#include <limits.h>
#include <stdio.h>

int matrixChainMultiplication(int dims[], int n) {
  if (n < 2)
    return 0;  // fewer than two sizes describe no matrices

  int dp[n][n];

  // a single matrix costs nothing to "multiply" - base case
  for (int i = 1; i < n; i++)
    dp[i][i] = 0;

  // len = how many matrices are in the current chain segment, growing
  // outward so shorter subchains are always solved before longer ones
  // depend on them
  for (int len = 2; len < n; len++) {
    for (int i = 1; i < n - len + 1; i++) {
      int j = i + len - 1;
      dp[i][j] = INT_MAX;

      // try every split point k: multiply i..k and k+1..j separately,
      // then combine the two resulting matrices - pick the cheapest split
      for (int k = i; k < j; k++) {
        int cost = dp[i][k] + dp[k + 1][j] + dims[i - 1] * dims[k] * dims[j];
        if (cost < dp[i][j])
          dp[i][j] = cost;
      }
    }
  }

  return dp[1][n - 1];
}

int main() {
  int dims[] = {40, 20, 30, 10, 30};
  int n = sizeof(dims) / sizeof(dims[0]);

  printf("Minimum multiplications: %d\n", matrixChainMultiplication(dims, n));
  return 0;
}
