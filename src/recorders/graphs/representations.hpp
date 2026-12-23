#pragma once
#include <vector>

#include "core/step.hpp"
#include "recorders/graphs/net.hpp"

// The five ways third_party/dsa/C/data_structures/non-linear/Graphs keeps a graph.
namespace algoviz {

enum class Store { List, Matrix, Edges, WeightedList, WeightedEdges };

Net MakeStored(const std::vector<int>& input, Store store);

// Adds the arcs one by one, as addEdge does, then lists the neighbours of the busiest node to show
// what each way costs to read. `printed` receives the numbers display() would print, in order.
Trace FilmStore(const Net& net, Store store, std::vector<int>* printed = nullptr);

Trace RecordAdjacencyList(std::vector<int> input);
Trace RecordAdjacencyMatrix(std::vector<int> input);
Trace RecordEdgeList(std::vector<int> input);
Trace RecordWeightedAdjacencyList(std::vector<int> input);
Trace RecordWeightedEdgeList(std::vector<int> input);

}  // namespace algoviz
