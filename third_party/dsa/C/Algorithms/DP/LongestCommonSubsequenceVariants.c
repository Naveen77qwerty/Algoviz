// Longest Common Subsequence - other ways to solve it (the existing
// LongestCommonSubsequence.c is the 2D bottom-up table).
//   top-down      : memo[i][j] = LCS of a[i..] and b[j..].
//   2-row space   : each row of the table only needs the previous row, so
//                   keep two rows and swap. Length only (you can't
//                   backtrack the actual string from two rows).
// Both O(m * n) time; the second needs O(n) memory.
#include <stdio.h>
#include <string.h>

#define MAX_LEN 100

int memo[MAX_LEN + 1][MAX_LEN + 1];

/**
 * Larger of two ints.
 *
 * @param a first value
 * @param b second value
 * @return the maximum of a and b
 */
int max(int a, int b) { return a > b ? a : b; }

/**
 * LCS length of a[i..] and b[j..] via memoised recursion. Time O(m * n).
 *
 * @param a first string
 * @param b second string
 * @param i current position in a
 * @param j current position in b
 * @return length of the longest common subsequence of the two suffixes
 */
int topDown(const char *a, const char *b, int i, int j) {
  if (a[i] == '\0' || b[j] == '\0')
    return 0;
  if (memo[i][j] != -1)
    return memo[i][j];

  if (a[i] == b[j])
    return memo[i][j] = 1 + topDown(a, b, i + 1, j + 1);
  return memo[i][j] = max(topDown(a, b, i + 1, j), topDown(a, b, i, j + 1));
}

/**
 * LCS length keeping only two table rows. Time O(m * n), space O(n).
 *
 * @param a first string
 * @param b second string
 * @return length of the longest common subsequence (length only, not the string itself)
 */
int twoRow(const char *a, const char *b) {
  int m = strlen(a), n = strlen(b);
  int prev[MAX_LEN + 1] = {0}, cur[MAX_LEN + 1] = {0};

  for (int i = 1; i <= m; i++) {
    for (int j = 1; j <= n; j++) {
      if (a[i - 1] == b[j - 1])
        cur[j] = prev[j - 1] + 1;
      else
        cur[j] = max(prev[j], cur[j - 1]);
    }
    memcpy(prev, cur, sizeof(cur));
  }
  return prev[n];
}

int main() {
  const char *a = "AGGTAB", *b = "GXTXAYB";

  for (int i = 0; i <= MAX_LEN; i++)
    for (int j = 0; j <= MAX_LEN; j++)
      memo[i][j] = -1;

  printf("Top-down LCS length:  %d\n", topDown(a, b, 0, 0));
  printf("Two-row LCS length:   %d\n", twoRow(a, b));
  return 0;
}
