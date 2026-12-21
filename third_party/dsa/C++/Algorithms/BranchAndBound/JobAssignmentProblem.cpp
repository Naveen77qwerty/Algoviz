// Job Assignment Problem via Branch and Bound. Each worker (row) needs
// exactly one job (column), and we want the cheapest overall assignment.
// Rather than trying every permutation, we build a state-space tree one
// worker at a time and always expand the node with the lowest bound
// first, so the first complete assignment we pop off is provably
// optimal. This version uses a real std::priority_queue instead of the
// linear-scan array from the C version, so popping the best node is
// O(log n) instead of O(n).
#include <iostream>
#include <vector>
#include <queue>
#include <climits>
using namespace std;

int N = 4;

// a node = one partial assignment: some workers already have jobs, the
// rest are still open. "cost" is pairCost so far plus a cheap lower
// bound for the remaining workers.
struct Node {
  vector<int> assigned;     // 1 if a job column has already been taken
  vector<int> assignment;   // assignment[worker] = job given to that worker
  int level;                // index of the last worker assigned (-1 = root)
  int pairCost;              // actual cost accumulated so far
  int cost;                  // pairCost + lower bound for what's left
};

// priority_queue is a max-heap by default, so flip the comparison to get
// the smallest cost out on top
struct CompareNode {
  bool operator()(Node const &a, Node const &b) {
    return a.cost > b.cost;
  }
};

// cheap lower bound: for every worker below this level, just grab the
// cheapest still-available job for them, ignoring conflicts between
// workers. It underestimates the true cost, which is what makes it a
// valid bound for pruning.
int calculateCost(vector<vector<int>> &costMatrix, int level, vector<int> &assigned) {
  int cost = 0;

  for (int i = level + 1; i < N; i++) {
    int minVal = INT_MAX;
    for (int j = 0; j < N; j++) {
      if (!assigned[j] && costMatrix[i][j] < minVal) {
        minVal = costMatrix[i][j];
      }
    }
    cost += minVal;
  }

  return cost;
}

// extends a parent node by assigning jobID to the worker at "level"
Node newNode(vector<vector<int>> &costMatrix, Node &parent, int level, int jobID) {
  Node node;
  node.assigned = parent.assigned;
  node.assignment = parent.assignment;
  node.assigned[jobID] = 1;
  node.assignment[level] = jobID;

  node.level = level;
  node.pairCost = parent.pairCost + costMatrix[level][jobID];
  node.cost = node.pairCost + calculateCost(costMatrix, level, node.assigned);

  return node;
}

// best-first search over the state-space tree, using the priority queue
// to always pop whichever node has the smallest bound next
void jobAssignment(vector<vector<int>> &costMatrix) {
  priority_queue<Node, vector<Node>, CompareNode> pq;

  // root: nobody assigned yet, so the bound is just the cheapest job
  // available to every worker independently
  Node root;
  root.level = -1;
  root.pairCost = 0;
  root.assigned.assign(N, 0);
  root.assignment.assign(N, -1);
  root.cost = calculateCost(costMatrix, -1, root.assigned);

  pq.push(root);

  while (!pq.empty()) {
    Node min = pq.top();
    pq.pop();

    int level = min.level + 1;

    // every worker has a job now, and since we always expand the
    // cheapest node first, this is guaranteed to be the optimal assignment
    if (level == N) {
      cout << "Optimal cost: " << min.cost << endl;
      for (int i = 0; i < N; i++) {
        cout << "Worker " << i << " -> Job " << min.assignment[i] << endl;
      }
      return;
    }

    // branch: try giving this worker every job that's still free
    for (int j = 0; j < N; j++) {
      if (!min.assigned[j]) {
        pq.push(newNode(costMatrix, min, level, j));
      }
    }
  }
}

int main() {
  vector<vector<int>> costMatrix = {
    {9, 2, 7, 8},
    {6, 4, 3, 7},
    {5, 8, 1, 8},
    {7, 6, 9, 4}
  };

  jobAssignment(costMatrix);

  return 0;
}
