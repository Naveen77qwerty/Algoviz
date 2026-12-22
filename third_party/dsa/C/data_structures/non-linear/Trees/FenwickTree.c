// Fenwick Tree (Binary Indexed Tree).
// Stores partial sums so that both point updates and prefix-sum queries
// take O(log n), using far less code and memory than a segment tree.
// Slot i covers the range of (i & -i) elements ending at i - the lowest
// set bit of i says how many. Moving i += lowbit goes "up" to the next
// range that includes i; i -= lowbit goes "down" through the ranges that
// tile a prefix. 1-indexed internally; the API below is 0-indexed.
#include <stdio.h>
#include <stdlib.h>

/** Fenwick (binary indexed) tree for prefix sums with point updates. */
struct Fenwick {
  int n;
  int *tree;
};

/**
 * Creates a zero-filled Fenwick tree over n elements.
 *
 * @param n number of elements
 * @return the new tree
 */
struct Fenwick *createFenwick(int n) {
  struct Fenwick *f = malloc(sizeof(struct Fenwick));
  f->n = n;
  f->tree = calloc(n + 1, sizeof(int));
  return f;
}

/**
 * Adds delta to element i. O(log n).
 * add delta to element i
 *
 * @param f the tree
 * @param i 0-based element index
 * @param delta amount to add
 */
void update(struct Fenwick *f, int i, int delta) {
  for (i++; i <= f->n; i += i & -i)
    f->tree[i] += delta;
}

/**
 * Sum of elements 0..i. O(log n).
 * sum of elements 0..i
 *
 * @param f the tree
 * @param i 0-based last index included
 * @return the prefix sum
 */
int prefixSum(struct Fenwick *f, int i) {
  int sum = 0;
  for (i++; i > 0; i -= i & -i)
    sum += f->tree[i];
  return sum;
}

/**
 * Sum of elements l..r inclusive. O(log n).
 * sum of elements l..r inclusive
 *
 * @param f the tree
 * @param l 0-based first index
 * @param r 0-based last index
 * @return the range sum
 */
int rangeSum(struct Fenwick *f, int l, int r) {
  return prefixSum(f, r) - (l > 0 ? prefixSum(f, l - 1) : 0);
}

int main() {
  int arr[] = {3, 2, -1, 6, 5, 4, -3, 3, 7, 2};
  int n = sizeof(arr) / sizeof(arr[0]);

  struct Fenwick *f = createFenwick(n);
  for (int i = 0; i < n; i++)
    update(f, i, arr[i]);

  printf("Sum of [0..4]: %d\n", prefixSum(f, 4));
  printf("Sum of [2..6]: %d\n", rangeSum(f, 2, 6));

  update(f, 3, 4);  // arr[3]: 6 -> 10
  printf("After arr[3] += 4, sum of [2..6]: %d\n", rangeSum(f, 2, 6));

  free(f->tree);
  free(f);
  return 0;
}
