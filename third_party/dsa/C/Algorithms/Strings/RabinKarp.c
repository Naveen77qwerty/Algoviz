// Rabin-Karp string matching.
// Instead of comparing the pattern to every window of the text character
// by character, compare hashes. The hash of the next window is derived
// from the previous one in O(1) (rolling hash): drop the leading char,
// shift, add the trailing char. Only when hashes match do we compare the
// actual characters, since different strings can collide.
// Average O(n + m), worst case O(n*m) when collisions are constant.
#include <stdio.h>
#include <string.h>

#define BASE 256   // size of the alphabet
#define PRIME 101  // modulus, small prime keeps the demo easy to follow

/**
 * Finds every occurrence of pattern in text using a rolling hash. Average O(n
 * + m), worst case O(n * m).
 *
 * @param text text to search in
 * @param pattern pattern to find
 * @return number of matches found (each start index is also printed)
 */
int rabinKarp(const char *text, const char *pattern) {
  int n = strlen(text), m = strlen(pattern);
  if (m == 0 || m > n)
    return 0;

  // weight of the leading character in a window: BASE^(m-1) % PRIME
  int highPower = 1;
  for (int i = 0; i < m - 1; i++)
    highPower = (highPower * BASE) % PRIME;

  // chars are read as unsigned: a signed char above 127 is negative, and a
  // negative first hash never equals a rolled one, which is kept positive
  int patHash = 0, winHash = 0;
  for (int i = 0; i < m; i++) {
    patHash = (BASE * patHash + (unsigned char)pattern[i]) % PRIME;
    winHash = (BASE * winHash + (unsigned char)text[i]) % PRIME;
  }

  int count = 0;
  for (int i = 0; i <= n - m; i++) {
    // equal hash is only a hint - confirm with a real comparison
    if (patHash == winHash && strncmp(text + i, pattern, m) == 0) {
      printf("Pattern found at index %d\n", i);
      count++;
    }

    if (i < n - m) {
      winHash = (BASE * (winHash - (unsigned char)text[i] * highPower) + (unsigned char)text[i + m]) % PRIME;
      if (winHash < 0)
        winHash += PRIME;  // C's % can go negative
    }
  }
  return count;
}

int main() {
  const char *text = "GEEKS FOR GEEKS";
  const char *pattern = "GEEK";

  if (rabinKarp(text, pattern) == 0)
    printf("Pattern not found\n");
  return 0;
}
