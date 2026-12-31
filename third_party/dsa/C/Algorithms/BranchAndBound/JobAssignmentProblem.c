// Job Assignment Problem solved with Branch and Bound.
// Each worker (row) has to be given exactly one job (column) and we want
// the assignment that costs the least overall. Instead of brute-forcing
// every permutation, we build a state-space tree level by level (one
// level per worker) and prune branches whose lower-bound cost already
// exceeds what we could possibly do better than.
#include <stdio.h>
#include <limits.h>

#define N 4

// A node = one partial assignment: some workers already have jobs,
// the rest are still open. "cost" is pairCost so far plus a cheap
// lower-bound estimate for the remaining workers.
typedef struct {
  int assigned[N];    // 1 if a job column has been taken already
  int assignment[N];  // assignment[worker] = job given to that worker
  int level;          // index of the last worker we assigned (-1 = root)
  int pairCost;        // actual cost accumulated so far
  int cost;            // pairCost + lower bound for what's left
} Node;

// Cheap lower bound: for every worker below this level, just take the
// cheapest still-available job for them, ignoring conflicts between
// workers. It underestimates the true cost, which is exactly what we
// need for the bound to be valid.
int calculateCost(int costMatrix[N][N], int level, int assigned[N]) {
  int cost = 0;

  for (int i = level + 1; i < N; i++) {
    int min = INT_MAX;
    for (int j = 0; j < N; j++) {
      if (!assigned[j] && costMatrix[i][j] < min) {
        min = costMatrix[i][j];
      }
    }
    cost += min;
  }

  return cost;
}

// Extends a parent node by assigning jobID to the worker at "level".
Node newNode(int costMatrix[N][N], Node parent, int level, int jobID) {
  Node node;

  for (int i = 0; i < N; i++) {
    node.assigned[i] = parent.assigned[i];
    node.assignment[i] = parent.assignment[i];
  }
  node.assigned[jobID] = 1;
  node.assignment[level] = jobID;

  node.level = level;
  node.pairCost = parent.pairCost + costMatrix[level][jobID];
  node.cost = node.pairCost + calculateCost(costMatrix, level, node.assigned);

  return node;
}

// Explores the state-space tree using a plain array as a "priority queue" -
// we always pop the node with the smallest cost bound next, which is what
// makes this best-first search instead of a blind DFS/BFS.
void jobAssignment(int costMatrix[N][N]) {
  static Node queue[100000];  // generous upper bound on live nodes for N=4
  int size = 0;

  // Root: nobody assigned yet, so the bound is just the cheapest job
  // available to every worker independently.
  Node root;
  root.level = -1;
  root.pairCost = 0;
  for (int i = 0; i < N; i++) {
    root.assigned[i] = 0;
    root.assignment[i] = -1;
  }
  root.cost = calculateCost(costMatrix, -1, root.assigned);

  queue[size++] = root;

  while (size > 0) {
    // Linear scan for the cheapest node - fine for small N, a real
    // implementation would use a min-heap instead.
    int minIdx = 0;
    for (int i = 1; i < size; i++) {
      if (queue[i].cost < queue[minIdx].cost) {
        minIdx = i;
      }
    }

    Node min = queue[minIdx];
    queue[minIdx] = queue[size - 1];  // swap-remove, order doesn't matter
    size--;

    int level = min.level + 1;

    // Every worker has a job now, and since we always expand the
    // cheapest node first, the first full assignment we reach is optimal.
    if (level == N) {
      printf("Optimal cost: %d\n", min.cost);
      for (int i = 0; i < N; i++) {
        printf("Worker %d -> Job %d\n", i, min.assignment[i]);
      }
      return;
    }

    // Branch: try giving this worker every job that's still free.
    for (int j = 0; j < N; j++) {
      if (!min.assigned[j]) {
        if (size == 100000) {
          printf("Queue limit reached; no optimal assignment found.\n");
          return;
        }
        queue[size++] = newNode(costMatrix, min, level, j);
      }
    }
  }
}

int main() {
  // costMatrix[worker][job] = cost of giving that job to that worker
  int costMatrix[N][N] = {
    {9, 2, 7, 8},
    {6, 4, 3, 7},
    {5, 8, 1, 8},
    {7, 6, 9, 4}
  };

  jobAssignment(costMatrix);

  return 0;
}
