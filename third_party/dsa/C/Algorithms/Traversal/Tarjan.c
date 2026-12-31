// Tarjan's algorithm for Strongly Connected Components (SCCs).
// One DFS pass. Every vertex gets a discovery time and a "low-link": the
// earliest discovered vertex reachable from its DFS subtree through the
// stack. When a vertex's low-link equals its own discovery time it is the
// root of an SCC, so everything above it on the stack belongs to that SCC.
// O(V + E) with a single DFS (Kosaraju needs two).
#include <stdio.h>

#define MAX_V 20

int adj[MAX_V][MAX_V];
int V;

int disc[MAX_V], low[MAX_V], onStack[MAX_V];
int stack[MAX_V], top = -1;
int timer = 0, sccCount = 0;

/**
 * Adds a directed edge from u to v.
 *
 * @param u source vertex
 * @param v destination vertex
 */
void addEdge(int u, int v) {
  if (u < 0 || v < 0 || u >= V || v >= V || u >= MAX_V || v >= MAX_V) {
    printf("Vertex out of range\n");
    return;
  }
  adj[u][v] = 1; }

/**
 * DFS that assigns discovery/low-link values and pops a full SCC whenever
 * low-link equals discovery time.
 *
 * @param u vertex to explore
 */
void dfs(int u) {
  disc[u] = low[u] = ++timer;  // 0 means "unvisited", so start times at 1
  stack[++top] = u;
  onStack[u] = 1;

  for (int v = 0; v < V; v++) {
    if (!adj[u][v])
      continue;
    if (!disc[v]) {
      dfs(v);
      if (low[v] < low[u])
        low[u] = low[v];
    } else if (onStack[v]) {
      // back edge into the current SCC candidate
      if (disc[v] < low[u])
        low[u] = disc[v];
    }
    // an edge to a finished vertex not on the stack points into an
    // already-emitted SCC, so it can't lower low[u]
  }

  if (low[u] == disc[u]) {
    printf("SCC %d:", ++sccCount);
    int w;
    do {
      w = stack[top--];
      onStack[w] = 0;
      printf(" %d", w);
    } while (w != u);
    printf("\n");
  }
}

int main() {
  V = 8;
  addEdge(0, 1);
  addEdge(1, 2);
  addEdge(2, 0);
  addEdge(2, 3);
  addEdge(3, 4);
  addEdge(4, 5);
  addEdge(5, 3);
  addEdge(6, 5);
  addEdge(6, 7);
  addEdge(7, 6);

  for (int i = 0; i < V; i++)
    if (!disc[i])
      dfs(i);
  return 0;
}
