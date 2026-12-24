#pragma once
#include <string>
#include <variant>
#include <vector>

// A picture of an algorithm at one moment, for the programs that are not one array: tables,
// boards, graphs, trees and linked lists. A recorder takes one picture per step, with a caption
// that says what just happened.
namespace algoviz {

// How a piece of a picture is drawn. The same tone means the same thing in every program, and the
// busiest ones are inverted as well as coloured, so they still stand out without colour.
enum class Tone : unsigned char {
  Plain,   // nothing is happening to it
  Dim,     // out of play: not reached yet, or left behind
  Look,    // being looked at or compared (yellow)
  Change,  // just changed (red, inverted)
  Mark,    // where the algorithm is now: the current cell or node (purple, inverted)
  Done,    // final, or part of the answer (green)
};

struct Cell {
  std::string text = {};
  Tone tone = Tone::Plain;
  bool operator==(const Cell&) const = default;
};

// A table: a DP table, a board, a matrix, or arrays and strings lined up by index.
struct GridPanel {
  std::string title = {};                     // above it; may be empty
  std::vector<std::string> columns = {};      // names above the columns; may be empty
  std::vector<std::string> rows = {};         // names left of the rows; may be empty
  std::vector<std::vector<Cell>> cells = {};  // [row][column]; a row may be shorter than the others
  int box = 0;                           // a line between every `box` rows and columns (sudoku)
  int gap = 1;                           // blank cells between columns: 0 runs letters into words
  bool operator==(const GridPanel&) const = default;
};

// A graph with its nodes at fixed places. x and y run from 0 to 100, y downwards.
struct GraphPanel {
  struct Node {
    std::string label = {};
    int x = 0;
    int y = 0;
    Tone tone = Tone::Plain;
    bool operator==(const Node&) const = default;
  };
  struct Edge {
    int from = 0;
    int to = 0;
    std::string label = {};  // a weight; may be empty
    Tone tone = Tone::Plain;
    bool operator==(const Edge&) const = default;
  };
  std::string title = {};
  std::vector<Node> nodes = {};
  std::vector<Edge> edges = {};
  bool directed = false;
  bool operator==(const GraphPanel&) const = default;
};

// A tree with any number of children. A child of -1 keeps its place empty, so a binary tree's
// lone right child still hangs to the right.
struct TreePanel {
  struct Node {
    std::string label = {};
    Tone tone = Tone::Plain;
    std::vector<int> children = {};
    bool operator==(const Node&) const = default;
  };
  std::string title = {};
  std::vector<Node> nodes = {};
  int root = -1;
  bool operator==(const TreePanel&) const = default;
};

// A linked list as boxed nodes, with the names of the pointers to a node above it.
struct ListPanel {
  struct Node {
    std::string label = {};
    Tone tone = Tone::Plain;
    std::string names = {};  // "head", "slow/fast"; may be empty
    bool operator==(const Node&) const = default;
  };
  std::string title = {};
  std::vector<Node> nodes = {};
  std::string link = "─▶";  // two cells between two nodes; "◀▶" for a doubly linked list
  int back = -1;            // the last node points back to this one: 0 for a ring; -1 for NULL
  bool operator==(const ListPanel&) const = default;
};

using Panel = std::variant<GridPanel, GraphPanel, TreePanel, ListPanel>;

struct Scene {
  std::vector<Panel> panels = {};
  std::string caption = {};  // what just happened, in one line
  std::string tally = {};    // counts so far, such as "compares 4  writes 2"
  bool operator==(const Scene&) const = default;
};

}  // namespace algoviz
