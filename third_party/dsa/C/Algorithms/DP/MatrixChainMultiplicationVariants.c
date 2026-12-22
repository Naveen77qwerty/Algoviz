// Matrix Chain Multiplication - top-down version (the existing
// MatrixChainMultiplication.c is the bottom-up table).
// memo[i][j] = fewest scalar multiplications to multiply matrices i..j,
// found by trying every split point k. Recursion only visits the
// sub-chains it actually needs. O(n^3).
// Matrix i has dimensions dims[i-1] x dims[i].
#include <limits.h>
#include <stdio.h>

#define MAX_N 20

int memo[MAX_N][MAX_N];

/**
 * Cheapest way to multiply matrices i..j, via memoised recursion over split
 * points. Time O(n^3).
 *
 * @param dims chain dimensions; matrix k is dims[k-1] x dims[k]
 * @param i first matrix in the sub-chain
 * @param j last matrix in the sub-chain
 * @return minimum number of scalar multiplications for the sub-chain
 */
int topDown(int dims[], int i, int j) {
  if (i == j)
    return 0;  // single matrix: nothing to multiply
  if (memo[i][j] != -1)
    return memo[i][j];

  int best = INT_MAX;
  for (int k = i; k < j; k++) {
    int cost = topDown(dims, i, k) + topDown(dims, k + 1, j) +
               dims[i - 1] * dims[k] * dims[j];
    if (cost < best)
      best = cost;
  }
  return memo[i][j] = best;
}

int main() {
  int dims[] = {40, 20, 30, 10, 30};  // 4 matrices
  int n = sizeof(dims) / sizeof(dims[0]);

  for (int i = 0; i < MAX_N; i++)
    for (int j = 0; j < MAX_N; j++)
      memo[i][j] = -1;

  printf("Minimum multiplications (top-down): %d\n", topDown(dims, 1, n - 1));
  return 0;
}
