// Levenshtein (edit distance) - other ways to solve it (the existing
// Levenshtein.c is the 2D bottom-up table).
//   top-down    : memo[i][j] = edit distance between a[i..] and b[j..].
//   2-row space : each row only needs the previous row, so O(n) memory.
// Both O(m * n) time.
#include <stdio.h>
#include <string.h>

#define MAX_LEN 100

int memo[MAX_LEN + 1][MAX_LEN + 1];

/**
 * Smallest of three integers.
 *
 * @param a first value
 * @param b second value
 * @param c third value
 * @return the minimum of a, b and c
 */
int min3(int a, int b, int c) {
  int m = a < b ? a : b;
  return m < c ? m : c;
}

/**
 * Edit distance between a[i..] and b[j..] via memoised recursion. Time O(m *
 * n).
 *
 * @param a first string
 * @param b second string
 * @param i current position in a
 * @param j current position in b
 * @return minimum insertions, deletions and replacements to turn a[i..] into b[j..]
 */
int topDown(const char *a, const char *b, int i, int j) {
  // the lengths are checked once, at the first call: scanning them on every call would make
  // this O(mn(m + n)); the recursion itself stops at each string's end
  if (i < 0 || j < 0 || (i == 0 && j == 0 && (strlen(a) > MAX_LEN || strlen(b) > MAX_LEN))) {
    printf("Strings exceed MAX_LEN or indices are invalid\n");
    return -1;
  }
  if (a[i] == '\0')
    return strlen(b + j);  // insert everything left in b
  if (b[j] == '\0')
    return strlen(a + i);  // delete everything left in a
  if (memo[i][j] != -1)
    return memo[i][j];

  if (a[i] == b[j])
    return memo[i][j] = topDown(a, b, i + 1, j + 1);
  return memo[i][j] = 1 + min3(topDown(a, b, i + 1, j),       // delete
                               topDown(a, b, i, j + 1),       // insert
                               topDown(a, b, i + 1, j + 1));  // replace
}

/**
 * Edit distance between two strings keeping only two table rows. Time O(m *
 * n), space O(n).
 *
 * @param a first string
 * @param b second string
 * @return minimum number of single-character edits to turn a into b
 */
int twoRow(const char *a, const char *b) {
  if (strlen(a) > MAX_LEN || strlen(b) > MAX_LEN) {
    printf("Strings exceed MAX_LEN\n");
    return -1;
  }
  int m = strlen(a), n = strlen(b);
  int prev[MAX_LEN + 1], cur[MAX_LEN + 1];

  for (int j = 0; j <= n; j++)
    prev[j] = j;  // empty a -> b[0..j): j inserts

  for (int i = 1; i <= m; i++) {
    cur[0] = i;
    for (int j = 1; j <= n; j++) {
      if (a[i - 1] == b[j - 1])
        cur[j] = prev[j - 1];
      else
        cur[j] = 1 + min3(prev[j], cur[j - 1], prev[j - 1]);
    }
    memcpy(prev, cur, sizeof(cur));
  }
  return prev[n];
}

int main() {
  const char *a = "kitten", *b = "sitting";

  for (int i = 0; i <= MAX_LEN; i++)
    for (int j = 0; j <= MAX_LEN; j++)
      memo[i][j] = -1;

  printf("Top-down distance: %d\n", topDown(a, b, 0, 0));
  printf("Two-row distance:  %d\n", twoRow(a, b));
  return 0;
}
