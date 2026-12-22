// Boyer-Moore string matching.
// Compare the pattern against the text right to left. On a mismatch, two
// heuristics each propose how far to slide the pattern and we take the
// larger:
//   bad character  - slide so the mismatched text char lines up with its
//                    last occurrence in the pattern (or skip past it).
//   good suffix    - slide so the already-matched suffix lines up with
//                    another occurrence of itself in the pattern.
// Often sub-linear in practice (skips text); worst case O(n*m) in theory.
#include <stdio.h>
#include <string.h>

#define ALPHABET 256

/**
 * Builds the bad-character table: last position of every byte value in the
 * pattern.
 * last[c] = index of the last occurrence of c in the pattern, or -1
 *
 * @param pattern pattern being searched for
 * @param m pattern length
 * @param last output table of ALPHABET entries, -1 for characters not in the pattern
 */
void buildBadChar(const char *pattern, int m, int last[]) {
  for (int i = 0; i < ALPHABET; i++)
    last[i] = -1;
  for (int i = 0; i < m; i++)
    last[(unsigned char)pattern[i]] = i;
}

/**
 * Builds the good-suffix shift table with the border (failure) technique.
 * Time O(m).
 * shift[j] = how far to slide when the mismatch happens just before the
 * matched suffix starting at j. border[j] = start of the widest border of the
 * suffix starting at j.
 *
 * @param pattern pattern being searched for
 * @param m pattern length
 * @param shift output: shift[j] = slide distance after a mismatch before position j
 * @param border scratch array of m + 1 entries (starting positions of widest borders)
 */
void buildGoodSuffix(const char *pattern, int m, int shift[], int border[]) {
  for (int i = 0; i <= m; i++)
    shift[i] = 0;

  // case 1: the matched suffix occurs elsewhere in the pattern
  int i = m, j = m + 1;
  border[i] = j;
  while (i > 0) {
    while (j <= m && pattern[i - 1] != pattern[j - 1]) {
      if (shift[j] == 0)
        shift[j] = j - i;
      j = border[j];
    }
    i--;
    j--;
    border[i] = j;
  }

  // case 2: only a prefix of the pattern matches part of the suffix
  j = border[0];
  for (i = 0; i <= m; i++) {
    if (shift[i] == 0)
      shift[i] = j;
    if (i == j)
      j = border[j];
  }
}

/**
 * Finds every occurrence of pattern in text. Best case about O(n / m), worst
 * case O(n * m).
 *
 * @param text text to search in
 * @param pattern pattern to find
 * @return number of matches found (each start index is also printed)
 */
int boyerMoore(const char *text, const char *pattern) {
  int n = strlen(text), m = strlen(pattern);
  if (m == 0 || m > n)
    return 0;

  int last[ALPHABET], shift[m + 1], border[m + 1];
  buildBadChar(pattern, m, last);
  buildGoodSuffix(pattern, m, shift, border);

  int count = 0;
  int s = 0;  // current alignment of pattern against text
  while (s <= n - m) {
    int j = m - 1;
    while (j >= 0 && pattern[j] == text[s + j])
      j--;

    if (j < 0) {
      printf("Pattern found at index %d\n", s);
      count++;
      s += shift[0];
    } else {
      int badChar = j - last[(unsigned char)text[s + j]];
      int goodSuffix = shift[j + 1];
      s += badChar > goodSuffix ? badChar : goodSuffix;
    }
  }
  return count;
}

int main() {
  const char *text = "ABAAABCDABAAABAAABAB";
  const char *pattern = "ABAAAB";

  if (boyerMoore(text, pattern) == 0)
    printf("Pattern not found\n");
  return 0;
}
