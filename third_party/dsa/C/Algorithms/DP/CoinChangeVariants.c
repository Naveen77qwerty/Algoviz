// Coin Change (minimum coins) - other ways to solve it (the existing
// CoinChange.c is the bottom-up table).
//   top-down : recursion with a memo table; minCoins(a) = 1 + min over
//              coins of minCoins(a - coin).
//   BFS      : treat each amount as a graph node and each coin as an edge
//              to (amount - coin). The first time BFS reaches 0 it has used
//              the fewest edges = fewest coins.
// All O(amount * coins).
#include <stdio.h>

#define MAX_AMOUNT 1000
#define UNSOLVED -2
#define IMPOSSIBLE -1

int memo[MAX_AMOUNT + 1];

/**
 * Fewest coins to make an amount, via memoised recursion. Time O(amount *
 * coins), space O(amount).
 *
 * @param coins coin denominations
 * @param n number of denominations
 * @param amount amount still to make
 * @return minimum coin count, or -1 if the amount cannot be made
 */
int topDown(int coins[], int n, int amount) {
  if (amount == 0)
    return 0;
  if (amount < 0)
    return IMPOSSIBLE;
  if (amount > MAX_AMOUNT) {
    printf("Amount exceeds MAX_AMOUNT.\n");
    return IMPOSSIBLE;
  }
  if (memo[amount] != UNSOLVED)
    return memo[amount];

  int best = IMPOSSIBLE;
  for (int i = 0; i < n; i++) {
    if (coins[i] <= 0)
      continue;
    int sub = topDown(coins, n, amount - coins[i]);
    if (sub != IMPOSSIBLE && (best == IMPOSSIBLE || sub + 1 < best))
      best = sub + 1;
  }
  return memo[amount] = best;
}

/**
 * Fewest coins to make an amount, via breadth-first search over amounts (each
 * coin is an edge). Time O(amount * coins), space O(amount).
 *
 * @param coins coin denominations
 * @param n number of denominations
 * @param amount amount to make
 * @return minimum coin count, or -1 if the amount cannot be made
 */
int bfs(int coins[], int n, int amount) {
  if (amount < 0 || amount > MAX_AMOUNT) {
    printf("Amount must be between 0 and MAX_AMOUNT.\n");
    return IMPOSSIBLE;
  }
  if (amount == 0)
    return 0;

  int queue[MAX_AMOUNT + 1], dist[MAX_AMOUNT + 1];
  for (int i = 0; i <= amount; i++)
    dist[i] = -1;

  int front = 0, back = 0;
  queue[back++] = amount;
  dist[amount] = 0;

  while (front < back) {
    int cur = queue[front++];
    for (int i = 0; i < n; i++) {
      if (coins[i] <= 0)
        continue;
      int next = cur - coins[i];
      if (next < 0 || dist[next] != -1)
        continue;
      dist[next] = dist[cur] + 1;
      if (next == 0)
        return dist[next];
      queue[back++] = next;
    }
  }
  return IMPOSSIBLE;
}

int main() {
  int coins[] = {1, 5, 6, 9};
  int n = sizeof(coins) / sizeof(coins[0]);
  int amounts[] = {11, 13, 3, 0};

  for (int a = 0; a < 4; a++) {
    for (int i = 0; i <= MAX_AMOUNT; i++)
      memo[i] = UNSOLVED;
    printf("Amount %2d -> top-down: %d, BFS: %d\n", amounts[a],
           topDown(coins, n, amounts[a]), bfs(coins, n, amounts[a]));
  }

  int noWay[] = {5, 10};
  printf("Amount  3 with {5,10} -> BFS: %d (impossible)\n", bfs(noWay, 2, 3));
  return 0;
}
