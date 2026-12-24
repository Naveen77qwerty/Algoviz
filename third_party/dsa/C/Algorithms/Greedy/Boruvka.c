// Boruvka's algorithm for Minimum Spanning Tree.
// Different flavor from Kruskal/Prim: instead of growing one tree edge
// by edge, every component picks its own cheapest outgoing edge
// *simultaneously* each round, and we merge all of them at once. Number
// of components at least halves every round, so this finishes in
// O(E log V) rounds of O(E) scans.
#include <stdio.h>
#include <stdlib.h>

#include "../../data_structures/non-linear/Graphs/WeightedGraph.c"

// standard union-find "find root" with path not compressed here -
// fine since graphs in these demos are tiny, wouldn't fly at scale
int find(int parent[], int i) {
  while (parent[i] != i)
    i = parent[i];
  return i;
}

// union by rank keeps the trees shallow so find() stays cheap
void unionSets(int parent[], int rank[], int x, int y) {
  if (rank[x] < rank[y]) {
    parent[x] = y;
  } else if (rank[x] > rank[y]) {
    parent[y] = x;
  } else {
    parent[y] = x;
    rank[x]++;
  }
}

void boruvka(struct Graph *graph) {
  int parent[MAX_VERTICES], rank[MAX_VERTICES];
  for (int i = 0; i < graph->numVertices; i++) {
    parent[i] = i;
    rank[i] = 0;
  }

  int numComponents = graph->numVertices;
  int totalWeight = 0;

  // each pass shrinks numComponents by at least half, since every
  // surviving component contributes one new edge into the forest
  while (numComponents > 1) {
    // cheapest[component] = index of that component's best edge out, so far
    int cheapest[MAX_VERTICES];
    for (int i = 0; i < graph->numVertices; i++)
      cheapest[i] = -1;

    // scan every edge once and let each side's component claim it
    // if it's the cheapest thing that component has seen this round
    for (int i = 0; i < graph->numEdges; i++) {
      struct Edge e = graph->edges[i];
      int set1 = find(parent, e.src);
      int set2 = find(parent, e.dest);

      if (set1 == set2)
        continue;  // already the same tree, adding it would make a cycle

      if (cheapest[set1] == -1 || graph->edges[cheapest[set1]].weight > e.weight)
        cheapest[set1] = i;
      if (cheapest[set2] == -1 || graph->edges[cheapest[set2]].weight > e.weight)
        cheapest[set2] = i;
    }

    // no tree has an edge out: the graph is in pieces, and no more rounds
    // can join them (without this, a disconnected graph looped forever)
    int found = 0;
    for (int i = 0; i < graph->numVertices; i++)
      if (cheapest[i] != -1)
        found = 1;
    if (!found)
      break;

    // now actually merge everyone with their chosen cheapest edge
    for (int i = 0; i < graph->numVertices; i++) {
      if (cheapest[i] == -1)
        continue;

      struct Edge e = graph->edges[cheapest[i]];
      int set1 = find(parent, e.src);
      int set2 = find(parent, e.dest);

      // re-check set1 != set2: two components might have both picked
      // the same connecting edge as their cheapest, so by the time we
      // get here the merge may already have happened
      if (set1 != set2) {
        printf("%d - %d : %d\n", e.src, e.dest, e.weight);
        totalWeight += e.weight;
        unionSets(parent, rank, set1, set2);
        numComponents--;
      }
    }
  }

  printf("Total weight: %d\n", totalWeight);
}

int main() {
  struct Graph *graph = createGraph(5);
  addEdge(graph, 0, 1, 2);
  addEdge(graph, 0, 3, 6);
  addEdge(graph, 1, 2, 3);
  addEdge(graph, 1, 3, 8);
  addEdge(graph, 1, 4, 5);
  addEdge(graph, 2, 4, 7);
  addEdge(graph, 3, 4, 9);

  boruvka(graph);
  freeGraph(graph);
  return 0;
}
