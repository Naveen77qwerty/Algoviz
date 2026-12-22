// Segment Tree (range sum, point update).
// A binary tree where each node stores the sum of a contiguous slice of
// the array: the root covers everything, children cover the two halves,
// leaves cover single elements. Any range query is stitched together from
// O(log n) nodes, and a point update only touches the O(log n) nodes on
// the path from its leaf to the root. Build is O(n).
// Stored in a flat array: children of node i are 2i+1 and 2i+2.
#include <stdio.h>
#include <stdlib.h>

/** Segment tree for range sums with point updates. */
struct SegmentTree {
  int n;
  int *tree;  // 4n slots always suffices
};

/**
 * Fills node (covering arr[lo..hi]) with the sum of its range, recursively.
 * O(n).
 *
 * @param st the tree
 * @param arr source array
 * @param node index of the node being built
 * @param lo first index covered
 * @param hi last index covered
 */
void build(struct SegmentTree *st, int arr[], int node, int lo, int hi) {
  if (lo == hi) {
    st->tree[node] = arr[lo];
    return;
  }
  int mid = lo + (hi - lo) / 2;
  build(st, arr, 2 * node + 1, lo, mid);
  build(st, arr, 2 * node + 2, mid + 1, hi);
  st->tree[node] = st->tree[2 * node + 1] + st->tree[2 * node + 2];
}

/**
 * Allocates and builds a segment tree over arr.
 *
 * @param arr source array
 * @param n number of elements
 * @return the new tree
 */
struct SegmentTree *createSegmentTree(int arr[], int n) {
  struct SegmentTree *st = malloc(sizeof(struct SegmentTree));
  st->n = n;
  st->tree = calloc(4 * n, sizeof(int));
  build(st, arr, 0, 0, n - 1);
  return st;
}

/**
 * Sum over arr[l..r]. O(log n).
 * sum over arr[l..r]
 *
 * @param st the tree
 * @param node index of the node being visited
 * @param lo first index node covers
 * @param hi last index node covers
 * @param l first index of the query
 * @param r last index of the query
 * @return the range sum
 */
int query(struct SegmentTree *st, int node, int lo, int hi, int l, int r) {
  if (r < lo || hi < l)
    return 0;  // no overlap
  if (l <= lo && hi <= r)
    return st->tree[node];  // fully inside the query
  int mid = lo + (hi - lo) / 2;
  return query(st, 2 * node + 1, lo, mid, l, r) +
         query(st, 2 * node + 2, mid + 1, hi, l, r);
}

/**
 * Sets arr[idx] = value and refreshes the sums on the path to the root. O(log
 * n).
 * set arr[idx] = value
 *
 * @param st the tree
 * @param node index of the node being visited
 * @param lo first index node covers
 * @param hi last index node covers
 * @param idx index to change
 * @param value new value
 */
void update(struct SegmentTree *st, int node, int lo, int hi, int idx, int value) {
  if (lo == hi) {
    st->tree[node] = value;
    return;
  }
  int mid = lo + (hi - lo) / 2;
  if (idx <= mid)
    update(st, 2 * node + 1, lo, mid, idx, value);
  else
    update(st, 2 * node + 2, mid + 1, hi, idx, value);
  st->tree[node] = st->tree[2 * node + 1] + st->tree[2 * node + 2];
}

int main() {
  int arr[] = {1, 3, 5, 7, 9, 11};
  int n = sizeof(arr) / sizeof(arr[0]);
  struct SegmentTree *st = createSegmentTree(arr, n);

  printf("Sum of [1..3]: %d\n", query(st, 0, 0, n - 1, 1, 3));
  printf("Sum of [0..5]: %d\n", query(st, 0, 0, n - 1, 0, 5));

  update(st, 0, 0, n - 1, 2, 10);  // arr[2]: 5 -> 10
  printf("After arr[2] = 10, sum of [1..3]: %d\n", query(st, 0, 0, n - 1, 1, 3));

  free(st->tree);
  free(st);
  return 0;
}
