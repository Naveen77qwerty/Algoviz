// Depth-First Search on a graph stored as an adjacency list.
// Goes as deep as possible down one path before backtracking, using
// the call stack instead of an explicit stack structure. Same O(V + E)
// as BFS, just a different order of visiting things.
#include <stdbool.h>
#include <stdio.h>

#include "../../data_structures/non-linear/Graphs/AdjacencyListGraph.c"

// visited[] is shared across the whole recursion so we never revisit a
// vertex or loop forever on a cycle
void DFSUtil(struct Graph *graph, int vertex, bool *visited) {
  visited[vertex] = true;
  printf("%d ", vertex);

  struct AdjNode *temp = graph->adjLists[vertex];
  while (temp != NULL) {
    if (!visited[temp->vertex])
      DFSUtil(graph, temp->vertex, visited);
    temp = temp->next;
  }
}

void DFS(struct Graph *graph, int start) {
  bool visited[MAX_VERTICES] = {false};
  DFSUtil(graph, start, visited);
  printf("\n");
}
