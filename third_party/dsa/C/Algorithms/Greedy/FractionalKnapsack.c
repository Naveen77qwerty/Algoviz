// Fractional Knapsack - unlike 0/1 knapsack, you're allowed to take a
// fraction of an item, and that's exactly what makes greedy optimal
// here: sort by value-per-weight and fill up starting from the best
// ratio, topping off the last item with whatever fraction still fits.
// O(n log n), dominated by the sort.
#include <stdio.h>
#include <stdlib.h>

struct Item {
  int weight, value;
};

// Try weight-zero items first, highest value first. Compare the rest
// by cross multiplication to keep the ratio comparison exact.
int compareItems(const void *a, const void *b) {
  const struct Item *x = a, *y = b;
  if ((x->weight == 0) != (y->weight == 0))
    return x->weight == 0 ? -1 : 1;
  if (x->weight == 0)
    return (y->value > x->value) - (y->value < x->value);

  long long left = (long long)x->value * y->weight;
  long long right = (long long)y->value * x->weight;
  return (right > left) - (right < left);
}

double fractionalKnapsack(struct Item items[], int n, int capacity) {
  qsort(items, n, sizeof(struct Item), compareItems);

  double totalValue = 0;
  int remaining = capacity;

  for (int i = 0; i < n; i++) {
    if (items[i].weight > 0 && remaining == 0)
      break;
    if (items[i].value < 0)
      continue;
    if (items[i].weight <= remaining) {
      // whole item fits, take all of it
      totalValue += items[i].value;
      remaining -= items[i].weight;
    } else {
      // doesn't fully fit - take the fraction that does and we're done,
      // capacity is now exhausted
      totalValue += items[i].value * ((double)remaining / items[i].weight);
      remaining = 0;
    }
  }

  return totalValue;
}

int main() {
  struct Item items[] = {{10, 60}, {20, 100}, {30, 120}};
  int n = sizeof(items) / sizeof(items[0]);
  int capacity = 50;

  printf("Maximum value: %.2f\n", fractionalKnapsack(items, n, capacity));
  return 0;
}
