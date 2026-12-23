#include <gtest/gtest.h>

#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "recorders/graphs/representations.hpp"

// Your five graph files, renamed per file so they can all be linked (see tests/CMakeLists.txt).
// Each is handed back as an opaque pointer and freed by its own freeGraph.
extern "C" {
void* alg_createGraph(int n);
void alg_addEdge(void* graph, int a, int b);
void alg_display(void* graph);
void alg_freeGraph(void* graph);
void* amg_createGraph(int n);
void amg_addEdge(void* graph, int a, int b);
void amg_display(void* graph);
void amg_freeGraph(void* graph);
void* elg_createGraph(int n);
void elg_addEdge(void* graph, int a, int b);
void elg_display(void* graph);
void elg_freeGraph(void* graph);
void* walg_createGraph(int n);
void walg_addEdge(void* graph, int a, int b, int weight);
void walg_display(void* graph);
void walg_freeGraph(void* graph);
void* wg_createGraph(int n);
void wg_addEdge(void* graph, int a, int b, int weight);
void wg_display(void* graph);
void wg_freeGraph(void* graph);
}

namespace algoviz {
namespace {

std::vector<std::vector<int>> Inputs() {
  std::vector<std::vector<int>> all;
  for (std::uint32_t seed = 1; seed <= 40; ++seed)
    all.push_back(MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
  return all;
}

std::vector<int> Numbers(const std::string& text) {
  std::vector<int> out;
  const std::regex number("-?[0-9]+");
  for (auto it = std::sregex_iterator(text.begin(), text.end(), number); it != std::sregex_iterator(); ++it)
    out.push_back(std::stoi(it->str()));
  return out;
}

TEST(GraphStores, WhatIsShownIsWhatYourDisplayPrints) {
  for (const auto& input : Inputs()) {
    std::vector<int> shown;

    Net net = MakeStored(input, Store::List);
    FilmStore(net, Store::List, &shown);
    void* g = alg_createGraph(net.n);
    for (const auto& arc : net.arcs) alg_addEdge(g, arc.from, arc.to);
    EXPECT_EQ(shown, Numbers(Captured([&] { alg_display(g); })));
    alg_freeGraph(g);

    net = MakeStored(input, Store::Matrix);
    FilmStore(net, Store::Matrix, &shown);
    g = amg_createGraph(net.n);
    for (const auto& arc : net.arcs) amg_addEdge(g, arc.from, arc.to);
    EXPECT_EQ(shown, Numbers(Captured([&] { amg_display(g); })));
    amg_freeGraph(g);

    net = MakeStored(input, Store::Edges);
    FilmStore(net, Store::Edges, &shown);
    g = elg_createGraph(net.n);
    for (const auto& arc : net.arcs) elg_addEdge(g, arc.from, arc.to);
    EXPECT_EQ(shown, Numbers(Captured([&] { elg_display(g); })));
    elg_freeGraph(g);

    net = MakeStored(input, Store::WeightedList);
    FilmStore(net, Store::WeightedList, &shown);
    g = walg_createGraph(net.n);
    for (const auto& arc : net.arcs) walg_addEdge(g, arc.from, arc.to, arc.weight);
    EXPECT_EQ(shown, Numbers(Captured([&] { walg_display(g); })));
    walg_freeGraph(g);

    net = MakeStored(input, Store::WeightedEdges);
    FilmStore(net, Store::WeightedEdges, &shown);
    g = wg_createGraph(net.n);
    for (const auto& arc : net.arcs) wg_addEdge(g, arc.from, arc.to, arc.weight);
    EXPECT_EQ(shown, Numbers(Captured([&] { wg_display(g); })));
    EXPECT_EQ(shown.size(), 3 * net.arcs.size());
    wg_freeGraph(g);
  }
}

}  // namespace
}  // namespace algoviz
