#pragma once
#include <optional>
#include <string>
#include <vector>

#include "custom/form.hpp"
#include "recorders/graphs/net.hpp"

// A graph as you type it, for every program that runs on one:
//   nodes: 5
//   edges: 0-1 0-2 1-3     (0>1 when the edges have a direction, 0-1:4 when they have weights)
// Edges are added in the order given, as the C's addEdge calls would add them.
namespace algoviz {

struct NetRules {
  bool directed = false;
  int most_nodes = 14;
  const char* why_most = "a graph needs a node, and 14 fit on the screen with the rows under them";
  const char* loop = "";  // what a loop would do in this C file, said when one is refused
  bool weighted = false;
  int lightest = 1;
  int heaviest = 9;
  const char* why_weight = "";  // where those limits come from
  const char* why_light = "";   // why not lighter, when that is another reason
};

// The `nodes` and `edges` keys, for the Form.
std::vector<Form::Key> NetKeys(const NetRules& rules);

// The graph in the `nodes` and `edges` fields, laid out as Place lays it out, or nothing if it
// was refused. Notes what is worth knowing about it, such as a pair of arcs both ways.
std::optional<Net> ReadNet(Form& f, const NetRules& rules);

// The fields written back: "nodes: 5\nedges: 0-1 0-2".
std::string NetText(const Net& net);

// Nodes in a sentence: "4", "4 and 5", "4, 5 and 6".
std::string Names(const std::vector<int>& nodes);

}  // namespace algoviz
