// Greedy Coin Change - always grab the biggest coin that still fits.
// Heads up: this is NOT guaranteed optimal for arbitrary coin sets
// (e.g. {1, 3, 4} making 6 greedily gives 4+1+1 instead of 3+3). It
// only works cleanly for "canonical" systems like the standard
// currency denominations used below. O(n log n) for the sort, then
// roughly O(amount) coin picks worst case.
#include <stdio.h>
#include <stdlib.h>

// sort largest first so the loop below can just walk down the list
int compareDesc(const void *a, const void *b) {
  const int x = *(const int *)a, y = *(const int *)b;
  return (y > x) - (y < x);
}

void coinChange(int coins[], int n, int amount) {
  qsort(coins, n, sizeof(int), compareDesc);

  printf("Coins used:\n");
  int coinCount = 0;

  // for each denomination, keep using it as long as it fits -
  // that's the greedy choice, biggest bang for the buck first
  for (int i = 0; i < n && amount > 0; i++) {
    if (coins[i] <= 0)
      continue;
    while (coins[i] <= amount) {
      amount -= coins[i];
      printf("%d\n", coins[i]);
      coinCount++;
    }
  }

  // leftover amount means the denominations couldn't cover it exactly
  // (only really possible if there's no 1-unit coin in the set)
  if (amount > 0)
    printf("No solution with given denominations\n");
  else
    printf("Total coins: %d\n", coinCount);
}

int main() {
  int coins[] = {1, 2, 5, 10, 20, 50, 100};
  int n = sizeof(coins) / sizeof(coins[0]);
  int amount = 93;

  coinChange(coins, n, amount);
  return 0;
}
