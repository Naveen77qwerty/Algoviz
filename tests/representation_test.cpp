#include <gtest/gtest.h>

#include <algorithm>
#include <random>
#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "core/player.hpp"
#include "fits.hpp"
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
    all.push_back(
        MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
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

// The neighbours the last caption names, "Done: next to 3: 4 0 1 (9 reads).", sorted; empty for
// "Done: nothing is next to 3 (9 reads).".
std::vector<int> Named(const Trace& trace) {
  Player p;
  p.Load(trace);
  p.ToEnd();
  const std::string caption = p.Picture()->caption;
  const std::size_t colon = caption.find(": ", 6), paren = caption.find(" (");
  if (colon == std::string::npos || colon > paren) return {};
  std::vector<int> named = Numbers(caption.substr(colon + 2, paren - colon - 2));
  std::sort(named.begin(), named.end());
  return named;
}

TEST(GraphStores, AnyGraphShowsWhatYourDisplayPrintsAndAnyNodesNeighbours) {
  std::mt19937 rng(41);
  for (int round = 0; round < 150; ++round) {
    Net net;
    net.n = 1 + static_cast<int>(rng() % 9);
    const int percent = std::vector<int>{0, 20, 50, 100}[rng() % 4];
    for (int a = 0; a < net.n; ++a)
      for (int b = a + 1; b < net.n; ++b)
        if (static_cast<int>(rng() % 100) < percent) {
          const bool flip = rng() % 2;  // written b-a
          net.arcs.push_back({flip ? b : a, flip ? a : b, -9 + static_cast<int>(rng() % 109)});
        }
    std::shuffle(net.arcs.begin(), net.arcs.end(), rng);
    Place(net);
    const int ask = static_cast<int>(rng() % static_cast<unsigned>(net.n));
    std::vector<int> truth = net.Next()[static_cast<std::size_t>(ask)];
    std::sort(truth.begin(), truth.end());
    const std::string what = "round " + std::to_string(round) + ", ask " + std::to_string(ask);
    for (Store store : {Store::List, Store::Matrix, Store::Edges, Store::WeightedList, Store::WeightedEdges}) {
      net.weighted = store == Store::WeightedList || store == Store::WeightedEdges;
      std::vector<int> shown;
      const Trace trace = FilmStore(net, store, &shown, ask);
      EXPECT_EQ(BadCaption(trace), "") << what;
      EXPECT_EQ(Named(trace), truth) << what << ", store " << static_cast<int>(store);
      void* g = nullptr;
      std::string printed;
      switch (store) {
        case Store::List:
          g = alg_createGraph(net.n);
          for (const auto& arc : net.arcs) alg_addEdge(g, arc.from, arc.to);
          printed = Captured([&] { alg_display(g); });
          alg_freeGraph(g);
          break;
        case Store::Matrix:
          g = amg_createGraph(net.n);
          for (const auto& arc : net.arcs) amg_addEdge(g, arc.from, arc.to);
          printed = Captured([&] { amg_display(g); });
          amg_freeGraph(g);
          break;
        case Store::Edges:
          g = elg_createGraph(net.n);
          for (const auto& arc : net.arcs) elg_addEdge(g, arc.from, arc.to);
          printed = Captured([&] { elg_display(g); });
          elg_freeGraph(g);
          break;
        case Store::WeightedList:
          g = walg_createGraph(net.n);
          for (const auto& arc : net.arcs) walg_addEdge(g, arc.from, arc.to, arc.weight);
          printed = Captured([&] { walg_display(g); });
          walg_freeGraph(g);
          break;
        case Store::WeightedEdges:
          g = wg_createGraph(net.n);
          for (const auto& arc : net.arcs) wg_addEdge(g, arc.from, arc.to, arc.weight);
          printed = Captured([&] { wg_display(g); });
          wg_freeGraph(g);
          break;
      }
      EXPECT_EQ(shown, Numbers(printed)) << what << ", store " << static_cast<int>(store);
    }
  }
}

}  // namespace
}  // namespace algoviz

TEST(GraphSafety, RejectsInvalidVerticesAndExcessEdges) {
  void* graph = elg_createGraph(2);
  elg_addEdge(graph, -1, 1);
  elg_addEdge(graph, 0, 2);
  for (int i = 0; i < 1000; ++i) elg_addEdge(graph, 0, 1);
  elg_addEdge(graph, 0, 1);
  const auto shown = algoviz::Captured([&] { elg_display(graph); });
  EXPECT_EQ(std::count(shown.begin(), shown.end(), '\n'), 1000);
  elg_freeGraph(graph);
}
