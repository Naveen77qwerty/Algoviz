// TSP via Branch and Bound. The bound comes from a neat observation: in
// any tour, every city has exactly two edges touching it (one in, one
// out), so the cost of an optimal tour is at least the sum over all
// cities of (cheapest edge + second cheapest edge) / 2. We maintain a
// running bound as we build the path city by city and prune as soon as
// currBound + currWeight can't possibly beat the best full tour found
// so far.
#include <iostream>
#include <vector>
#include <climits>
using namespace std;

int N = 4;
int finalRes = INT_MAX;   // best tour cost found so far
vector<int> finalPath;    // best tour found so far (last entry loops back to start)
vector<int> visited;

// cheapest edge out of city i
int firstMin(vector<vector<int>> &cost, int i) {
  int minVal = INT_MAX;
  for (int k = 0; k < N; k++) {
    if (cost[i][k] != 0 && cost[i][k] < minVal) {
      minVal = cost[i][k];
    }
  }
  return minVal;
}

// second cheapest edge out of city i - needed because once we've already
// committed to using the cheapest edge for the path so far, the bound
// for the "next" edge has to use the runner-up instead
int secondMin(vector<vector<int>> &cost, int i) {
  int first = INT_MAX, second = INT_MAX;
  for (int j = 0; j < N; j++) {
    if (i == j || cost[i][j] == 0) {
      continue;
    }
    if (cost[i][j] <= first) {
      second = first;
      first = cost[i][j];
    } else if (cost[i][j] <= second) {
      second = cost[i][j];
    }
  }
  return second;
}

void copyToFinal(vector<int> &currPath) {
  finalPath.assign(currPath.begin(), currPath.begin() + N);
  finalPath.push_back(currPath[0]);  // close the loop back to the start city
}

// recursively extends currPath one city at a time, tracking a running
// lower bound (currBound) and actual cost so far (currWeight) so we can
// cut off branches that can't possibly improve on finalRes
void tspRec(vector<vector<int>> &cost, int currBound, int currWeight, int level, vector<int> &currPath) {
  if (level == N) {
    // full tour built - close it and see if it beats our best
    if (cost[currPath[level - 1]][currPath[0]] != 0) {
      int currRes = currWeight + cost[currPath[level - 1]][currPath[0]];
      if (currRes < finalRes) {
        copyToFinal(currPath);
        finalRes = currRes;
      }
    }
    return;
  }

  for (int i = 0; i < N; i++) {
    if (cost[currPath[level - 1]][i] != 0 && !visited[i]) {
      int temp = currBound;
      currWeight += cost[currPath[level - 1]][i];

      // update the bound: the edge just taken now counts in full in
      // currWeight, so take out the halves of the estimates it replaces.
      // Each city's other tour edge costs at least its cheapest one, so
      // from the start city both ends give up their second cheapest edge;
      // after that, the city we leave gives up the cheapest edge still
      // counted for it, and the city we enter its second cheapest. The
      // halves round up, so the bound never rises above a real tour.
      if (level == 1) {
        currBound -= ((secondMin(cost, currPath[level - 1]) + secondMin(cost, i) + 1) / 2);
      } else {
        currBound -= ((firstMin(cost, currPath[level - 1]) + secondMin(cost, i) + 1) / 2);
      }

      // prune: if even the optimistic bound can't beat what we already
      // have, there's no point continuing down this branch
      if (currBound + currWeight < finalRes) {
        currPath[level] = i;
        visited[i] = 1;
        tspRec(cost, currBound, currWeight, level + 1, currPath);
      }

      // undo, whether we recursed or pruned
      currWeight -= cost[currPath[level - 1]][i];
      currBound = temp;
      visited[i] = 0;
    }
  }
}

void tsp(vector<vector<int>> &cost) {
  vector<int> currPath(N + 1, -1);
  visited.assign(N, 0);
  int currBound = 0;

  // a tour comes into every city and leaves it again, which takes 2 roads:
  // a city with fewer has no tour through it (and secondMin() would return
  // INT_MAX, and adding that would overflow the bound)
  for (int i = 0; i < N; i++) {
    if (secondMin(cost, i) == INT_MAX) {
      return;  // finalRes stays INT_MAX: no tour
    }
  }

  // initial bound: sum of (first + second cheapest edge) over every
  // city, then halve since every edge got counted from both endpoints
  for (int i = 0; i < N; i++) {
    currBound += (firstMin(cost, i) + secondMin(cost, i));
  }
  currBound = (currBound & 1) ? currBound / 2 + 1 : currBound / 2;  // round the half up

  visited[0] = 1;
  currPath[0] = 0;  // always start the tour at city 0, WLOG since it's a cycle

  tspRec(cost, currBound, 0, 1, currPath);
}

int main() {
  vector<vector<int>> cost = {
    {0, 10, 15, 20},
    {10, 0, 35, 25},
    {15, 35, 0, 30},
    {20, 25, 30, 0}
  };

  tsp(cost);

  if (finalRes == INT_MAX) {
    cout << "No tour visits every city" << endl;
    return 0;
  }
  cout << "Minimum cost: " << finalRes << endl;
  cout << "Path: ";
  for (int v : finalPath) {
    cout << v << " ";
  }
  cout << endl;

  return 0;
}
