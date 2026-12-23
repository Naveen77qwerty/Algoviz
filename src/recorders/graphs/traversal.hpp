#pragma once
#include <vector>

#include "core/step.hpp"
#include "recorders/graphs/net.hpp"

// Graph traversals, from third_party/dsa/C/Algorithms/Traversal. Each visits neighbours in the
// order its C file does: BFS, DFS and the topological sorts keep adjacency lists that put each new
// neighbour at the front; the others loop over an adjacency matrix in number order.
namespace algoviz {

// The graphs each one runs on, made up from the input.
Net MakeUndirected(const std::vector<int>& input);         // BFS, DFS, iterative DFS
Net MakeMaybeBipartite(const std::vector<int>& input);     // about half are bipartite
Net MakeMaybeCyclic(const std::vector<int>& input, bool directed);  // about half have a cycle
Net MakeStronglyConnected(const std::vector<int>& input);  // directed, with cycles to find
Net MakeDag(const std::vector<int>& input, bool sometimes_cyclic);

// `out` receives what the C file prints, as numbers: the visit order, or for the yes/no ones
// {1} or {0}, or for the SCC ones the component of each node (numbered as found, from 1).
// BFS and both DFS walk from `start`, as the C's BFS(graph, start) and DFS(graph, start) do.
Trace FilmBfs(const Net& net, std::vector<int>* out = nullptr, int start = 0);
Trace FilmDfs(const Net& net, std::vector<int>* out = nullptr, int start = 0);
Trace FilmIterativeDfs(const Net& net, std::vector<int>* out = nullptr, int start = 0);
Trace FilmBipartite(const Net& net, std::vector<int>* out = nullptr);
Trace FilmDirectedCycle(const Net& net, std::vector<int>* out = nullptr);
Trace FilmUndirectedCycle(const Net& net, std::vector<int>* out = nullptr);  // {dfs, bfs}
Trace FilmKosaraju(const Net& net, std::vector<int>* out = nullptr);
Trace FilmTarjan(const Net& net, std::vector<int>* out = nullptr);
Trace FilmTopologicalSort(const Net& net, std::vector<int>* out = nullptr);  // empty if a cycle
Trace FilmTopologicalSortDfs(const Net& net, std::vector<int>* out = nullptr);

Trace RecordBfs(std::vector<int> input);
Trace RecordDfs(std::vector<int> input);
Trace RecordIterativeDfs(std::vector<int> input);
Trace RecordBipartite(std::vector<int> input);
Trace RecordDirectedCycle(std::vector<int> input);
Trace RecordUndirectedCycle(std::vector<int> input);
Trace RecordKosaraju(std::vector<int> input);
Trace RecordTarjan(std::vector<int> input);
Trace RecordTopologicalSort(std::vector<int> input);
Trace RecordTopologicalSortDfs(std::vector<int> input);

}  // namespace algoviz
