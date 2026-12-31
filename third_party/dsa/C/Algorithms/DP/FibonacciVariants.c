// Fibonacci - other ways to compute it (the existing Fibonacci.c is the
// plain bottom-up table).
//   top-down     : recursion + memo table. Same O(n), but only computes
//                  the values actually needed.
//   O(1) space   : bottom-up that only keeps the last two values.
//   fast doubling: F(2k) = F(k) * (2F(k+1) - F(k)),
//                  F(2k+1) = F(k)^2 + F(k+1)^2. Halves n every step, so O(log n).
#include <stdio.h>

#define MAX_N 91  // F(92) is the last Fibonacci that fits in a long long

long long memo[MAX_N + 1];

/**
 * n-th Fibonacci number via memoised recursion. Time O(n), space O(n).
 *
 * @param n index in the sequence (F(0) = 0, F(1) = 1)
 * @return F(n)
 */
long long topDown(int n) {
  if (n < 0 || n > MAX_N) {
    printf("Fibonacci index must be between 0 and 91.\n");
    return -1;
  }
  if (n <= 1)
    return n;
  if (memo[n] != -1)
    return memo[n];  // already solved this subproblem
  return memo[n] = topDown(n - 1) + topDown(n - 2);
}

/**
 * n-th Fibonacci number keeping only the previous two values. Time O(n),
 * space O(1).
 *
 * @param n index in the sequence
 * @return F(n)
 */
long long spaceOptimized(int n) {
  if (n < 0 || n > MAX_N) {
    printf("Fibonacci index must be between 0 and 91.\n");
    return -1;
  }
  if (n <= 1)
    return n;
  long long prev = 0, cur = 1;
  for (int i = 2; i <= n; i++) {
    long long next = prev + cur;
    prev = cur;
    cur = next;
  }
  return cur;
}

/**
 * Computes F(n) and F(n+1) together with the fast-doubling identities. Time
 * O(log n), space O(log n) for the recursion.
 * returns F(n) in *f and F(n+1) in *g
 *
 * @param n index in the sequence
 * @param f receives F(n)
 * @param g receives F(n+1)
 */
void fastDoubling(int n, long long *f, long long *g) {
  if (n < 0 || n > MAX_N) {
    printf("Fibonacci index must be between 0 and 91.\n");
    *f = *g = -1;
    return;
  }
  if (n == 0) {
    *f = 0;
    *g = 1;
    return;
  }
  long long a, b;
  fastDoubling(n / 2, &a, &b);  // a = F(k), b = F(k+1), k = n/2
  long long c = a * (2 * b - a);  // F(2k)
  long long d = a * a + b * b;    // F(2k+1)
  if (n % 2 == 0) {
    *f = c;
    *g = d;
  } else {
    *f = d;
    *g = c + d;
  }
}

int main() {
  for (int i = 0; i <= MAX_N; i++)
    memo[i] = -1;

  int n = 50;
  long long f, g;
  fastDoubling(n, &f, &g);

  printf("Top-down      F(%d) = %lld\n", n, topDown(n));
  printf("O(1) space    F(%d) = %lld\n", n, spaceOptimized(n));
  printf("Fast doubling F(%d) = %lld\n", n, f);
  return 0;
}
