// Levenshtein edit distance - fewest inserts/deletes/substitutions to
// turn string a into string b. dp[i][j] = edit distance between the
// first i chars of a and first j chars of b. O(m*n).
#include <stdio.h>
#include <string.h>

int min3(int a, int b, int c) {
  int m = a < b ? a : b;
  return m < c ? m : c;
}

int levenshtein(char *a, char *b) {
  int m = strlen(a), n = strlen(b);
  int dp[m + 1][n + 1];

  // turning an empty string into a j-length one costs j inserts, and
  // vice versa - these are the base cases the rest of the table builds on
  for (int i = 0; i <= m; i++)
    dp[i][0] = i;
  for (int j = 0; j <= n; j++)
    dp[0][j] = j;

  for (int i = 1; i <= m; i++) {
    for (int j = 1; j <= n; j++) {
      if (a[i - 1] == b[j - 1])
        dp[i][j] = dp[i - 1][j - 1];  // characters already match, no edit needed here
      else
        // otherwise pick the cheapest of substitute, delete from a, insert into a
        dp[i][j] = 1 + min3(dp[i - 1][j - 1], dp[i - 1][j], dp[i][j - 1]);
    }
  }

  return dp[m][n];
}

int main() {
  char a[] = "sunday";
  char b[] = "saturday";

  printf("Edit distance: %d\n", levenshtein(a, b));
  return 0;
}
