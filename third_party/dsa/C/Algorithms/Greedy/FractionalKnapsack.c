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

// sort by value/weight ratio descending - best "bang per kg" first
int compareItems(const void *a, const void *b) {
  struct Item *itemA = (struct Item *)a;
  struct Item *itemB = (struct Item *)b;
  double ratioA = (double)itemA->value / itemA->weight;
  double ratioB = (double)itemB->value / itemB->weight;
  if (ratioB > ratioA)
    return 1;
  if (ratioB < ratioA)
    return -1;
  return 0;
}

double fractionalKnapsack(struct Item items[], int n, int capacity) {
  qsort(items, n, sizeof(struct Item), compareItems);

  double totalValue = 0;
  int remaining = capacity;

  for (int i = 0; i < n && remaining > 0; i++) {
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
