// 0/1 Knapsack solved with Branch and Bound instead of the usual DP
// table. The bound function computes what the best possible profit
// could be if we were allowed to take fractional items from here on
// (i.e. solve it like Fractional Knapsack for whatever items are left).
// That's an upper bound on any real 0/1 solution from this node, so if
// it's already worse than our best profit so far we can throw the whole
// branch away without exploring it.
#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
using namespace std;

struct Item {
  int weight, value;
};

// a node in the decision tree: level = index of the last item decided,
// weight/profit = totals if we picked exactly this subset, bound = the
// optimistic profit ceiling for anything built on top of this node
struct Node {
  int level, profit, weight;
  float bound;
};

// upper bound on profit achievable from node u: greedily add whole items
// (in value/weight ratio order, since items[] is pre-sorted) until the
// capacity would be exceeded, then top off with a fractional slice of
// the next item - same idea as the fractional knapsack greedy, just
// restricted to items after u.level
float bound(Node u, int n, int capacity, vector<Item> &items) {
  if (u.weight >= capacity) {
    return 0;  // already over capacity, nothing valid can extend this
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
int knapsack(vector<Item> items, int capacity) {
  int n = items.size();

  // bound() only works if items are scanned best-ratio-first
  sort(items.begin(), items.end(), [](Item &a, Item &b) {
    return (float)a.value / a.weight > (float)b.value / b.weight;
  });

  queue<Node> q;
  Node v = {-1, 0, 0, 0};  // virtual root, no items decided yet
  q.push(v);

  int maxProfit = 0;

  while (!q.empty()) {
    v = q.front();
    q.pop();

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

    u.bound = bound(u, n, capacity, items);
    if (u.bound > maxProfit) {
      q.push(u);  // still promising, keep exploring
    }

    // branch 2: exclude items[u.level] - reuse u but restore v's totals
    u.weight = v.weight;
    u.profit = v.profit;
    u.bound = bound(u, n, capacity, items);
    if (u.bound > maxProfit) {
      q.push(u);
    }
  }

  return maxProfit;
}

int main() {
  vector<Item> items = {{10, 60}, {20, 100}, {30, 120}};
  int capacity = 50;

  cout << "Maximum profit: " << knapsack(items, capacity) << endl;

  return 0;
}
