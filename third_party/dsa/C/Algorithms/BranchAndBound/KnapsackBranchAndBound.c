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

#define MAX_NODES 100000

Item items[100];
int n;

// whether item a comes before item b: anything worth more than nothing
// before the rest, and of those the better value per unit (compared by
// multiplying across, so a weight of 0 is not a division by 0: it counts
// as the best ratio of all). Items worth nothing or less all tie, last.
int betterThan(Item a, Item b) {
  if ((a.value > 0) != (b.value > 0))
    return a.value > 0;
  return a.value > 0 && (long long)a.value * b.weight > (long long)b.value * a.weight;
}

// sort items best first - the bound calculation below (and the classic
// fractional knapsack greedy) only works if we fill from the best ratio down
void sortItems() {
  for (int i = 0; i < n - 1; i++) {
    for (int j = 0; j < n - i - 1; j++) {
      if (betterThan(items[j + 1], items[j])) {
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
// An item worth nothing or less never raises the best, so the bound stops
// at the first one (they are all sorted last); adding it would pull the
// bound below what the branch can really reach, and the best would be cut.
float bound(Node u, int capacity) {
  if (u.weight > capacity) {
    return 0;  // already over capacity, no valid extension exists
  }
  // (exactly full is not over: items that weigh 0 can still go in)

  float profitBound = u.profit;
  int j = u.level + 1;
  int totWeight = u.weight;

  while (j < n && items[j].value > 0 && totWeight + items[j].weight <= capacity) {
    totWeight += items[j].weight;
    profitBound += items[j].value;
    j++;
  }

  if (j < n && items[j].value > 0) {  // its weight is above 0, or it would have fit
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

  static Node queue[MAX_NODES];  // static: 1.6 MB is more stack than some systems give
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
      if (rear == MAX_NODES) {
        printf("More than %d nodes: the queue is full\n", MAX_NODES);
        return maxProfit;
      }
      queue[rear++] = u;  // still promising, keep exploring
    }

    // branch 2: exclude items[u.level] - reuse u but restore v's totals
    u.weight = v.weight;
    u.profit = v.profit;
    u.bound = bound(u, capacity);
    if (u.bound > maxProfit) {
      if (rear == MAX_NODES) {
        printf("More than %d nodes: the queue is full\n", MAX_NODES);
        return maxProfit;
      }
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
