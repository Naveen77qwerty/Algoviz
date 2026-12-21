// Longest Common Subsequence - not substring, so the matched characters
// don't need to be contiguous, just in the same relative order.
// dp[i][j] = LCS length between the first i chars of a and first j of b. O(m*n).
#include <stdio.h>
#include <string.h>

int max(int a, int b) {
  return a > b ? a : b;
}

int lcs(char *a, char *b) {
  int m = strlen(a), n = strlen(b);
  int dp[m + 1][n + 1];

  for (int i = 0; i <= m; i++) {
    for (int j = 0; j <= n; j++) {
      if (i == 0 || j == 0) {
        dp[i][j] = 0;  // an empty prefix can't share anything
      } else if (a[i - 1] == b[j - 1]) {
        dp[i][j] = dp[i - 1][j - 1] + 1;  // characters match, extend the subsequence
      } else {
        // no match here, so best we can do is whichever of "drop from a"
        // or "drop from b" leaves the longer LCS
        dp[i][j] = max(dp[i - 1][j], dp[i][j - 1]);
      }
    }
  }

  return dp[m][n];
}

int main() {
  char a[] = "AGGTAB";
  char b[] = "GXTXAYB";

  printf("Length of LCS: %d\n", lcs(a, b));
  return 0;
}
