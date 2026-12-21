// 0/1 Knapsack solved with Branch and Bound instead of the usual DP
// table. The trick is the bound function: it computes what the best
// possible profit could be if we were allowed to take fractional items
// from here on (i.e. solve it like Fractional Knapsack for the
// remaining items). That's an upper bound on any 0/1 solution from this
// node, so if it's already worse than our best profit so far we can
// throw the whole branch away without exploring it.
#include <stdio.h>

typedef struct {
  int weight, value;
} Item;

// a node in the decision tree: level = index of the last item decided,
// weight/profit = totals if we picked exactly this subset, bound = the
// optimistic profit ceiling for anything built on top of this node
typedef struct {
  int level, profit, weight;
  float bound;
} Node;

Item items[100];
int n;

// sort items by value/weight ratio descending - the bound calculation
// below (and the classic fractional knapsack greedy) only works if we
// fill from the best ratio down
void sortItems() {
  for (int i = 0; i < n - 1; i++) {
    for (int j = 0; j < n - i - 1; j++) {
      float r1 = (float)items[j].value / items[j].weight;
      float r2 = (float)items[j + 1].value / items[j + 1].weight;
      if (r1 < r2) {
        Item temp = items[j];
        items[j] = items[j + 1];
        items[j + 1] = temp;
      }
    }
  }
}

// upper bound on profit achievable from node u: greedily add whole
// items (in ratio order) until the capacity would be exceeded, then
// top off with a fractional slice of the next item - same idea as the
// fractional knapsack greedy, just restricted to items after u.level
float bound(Node u, int capacity) {
  if (u.weight >= capacity) {
    return 0;  // already over capacity, no valid extension exists
  }

  float profitBound = u.profit;
  int j = u.level + 1;
  int totWeight = u.weight;

  while (j < n && totWeight + items[j].weight <= capacity) {
    totWeight += items[j].weight;
    profitBound += items[j].value;
    j++;
  }

  if (j < n) {
    // partial item fills the remaining capacity - this fractional
    // relaxation is exactly what makes the bound an overestimate
    profitBound += (capacity - totWeight) * ((float)items[j].value / items[j].weight);
  }

  return profitBound;
}

// breadth-first branch and bound: at each node we branch two ways -
// "take this item" and "skip this item" - and only keep a child around
// if its bound beats the best profit found so far
int knapsack(int capacity) {
  sortItems();

  Node queue[100000];
  int front = 0, rear = 0;

  Node v = {-1, 0, 0, 0};  // virtual root, no items decided yet
  queue[rear++] = v;

  int maxProfit = 0;

  while (front < rear) {
    v = queue[front++];

    if (v.level == n - 1) {
      continue;  // no items left to decide on
    }

    Node u;
    u.level = v.level + 1;

    // branch 1: include items[u.level]
    u.weight = v.weight + items[u.level].weight;
    u.profit = v.profit + items[u.level].value;

    if (u.weight <= capacity && u.profit > maxProfit) {
      maxProfit = u.profit;
    }

    u.bound = bound(u, capacity);
    if (u.bound > maxProfit) {
      queue[rear++] = u;  // still promising, keep exploring
    }

    // branch 2: exclude items[u.level] - reuse u but restore v's totals
    u.weight = v.weight;
    u.profit = v.profit;
    u.bound = bound(u, capacity);
    if (u.bound > maxProfit) {
      queue[rear++] = u;
    }
  }

  return maxProfit;
}

int main() {
  Item initial[] = {{10, 60}, {20, 100}, {30, 120}};
  n = sizeof(initial) / sizeof(initial[0]);

  for (int i = 0; i < n; i++) {
    items[i] = initial[i];
  }

  int capacity = 50;

  printf("Maximum profit: %d\n", knapsack(capacity));

  return 0;
}
