#pragma once
#include <string>
#include <vector>

#include "core/step.hpp"

// PatriciaTree.c and Rope.c, from third_party/dsa/C/data_structures/non-linear/Trees.
namespace algoviz {

struct WordScript {
  std::vector<std::string> words;    // inserted in this order
  std::vector<std::string> queries;  // searched for after
};
WordScript MakeWordScript(const std::vector<int>& input);
// `printed` receives what display() prints after the inserts, then "word 1" or "word 0" per search.
Trace FilmPatricia(const WordScript& script, std::string* printed = nullptr);

// The calls Rope.c's main() makes: concats, length, charAt, an insert and an erase.
struct RopeScript {
  std::vector<std::string> pieces;  // leaves, at least one, joined left to right
  int at = 0;                       // charAt(at)
  int insert_at = 0;
  std::string inserted;
  int erase_at = 0, erase_length = 0;
};
RopeScript MakeRopeScript(const std::vector<int>& input);
// `printed` receives, a line each: the text, the length, the char at `at`, the text after the
// insert, the text after the erase, and the tree's shape, "(weight left right)" with leaves quoted.
Trace FilmRope(const RopeScript& script, std::string* printed = nullptr);

Trace RecordPatricia(std::vector<int> input);
Trace RecordRope(std::vector<int> input);

}  // namespace algoviz
