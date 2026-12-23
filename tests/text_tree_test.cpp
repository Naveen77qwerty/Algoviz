#include <gtest/gtest.h>

#include <cstdlib>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "recorders/trees/text_trees.hpp"

// Your Patricia tree and rope files, renamed so they can be linked (see tests/CMakeLists.txt).
extern "C" {
struct CTrieNode {
  char* label;
  int isWord;
  CTrieNode* child[26];
};
CTrieNode* pat_createNode(const char*, int, int);
void pat_insert(CTrieNode*, const char*);
int pat_search(CTrieNode*, const char*);
void pat_display(CTrieNode*, int);

struct CRope {
  CRope* left;
  CRope* right;
  char* text;
  int weight;
};
CRope* rope_leaf(const char*, int);
CRope* rope_concat(CRope*, CRope*);
int rope_length(CRope*);
char rope_charAt(CRope*, int);
CRope* rope_insert(CRope*, int, const char*);
CRope* rope_erase(CRope*, int, int);
void rope_freeRope(CRope*);
void rope_c_print(CRope*);
}

namespace algoviz {
namespace {

std::vector<std::vector<int>> Inputs() {
  std::vector<std::vector<int>> all;
  for (std::uint32_t seed = 1; seed <= 60; ++seed)
    all.push_back(MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
  return all;
}

void Free(CTrieNode* node) {
  for (CTrieNode* child : node->child)
    if (child) Free(child);
  std::free(node->label);
  std::free(node);
}

TEST(TextTrees, PatriciaMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const WordScript script = MakeWordScript(input);
    std::string ours;
    FilmPatricia(script, &ours);
    CTrieNode* root = pat_createNode("", 0, 0);
    for (const auto& word : script.words) pat_insert(root, word.c_str());
    std::string theirs = Captured([&] { pat_display(root, 0); });
    for (const auto& word : script.queries) theirs += word + " " + std::to_string(pat_search(root, word.c_str())) + "\n";
    Free(root);
    EXPECT_EQ(ours, theirs);
  }
}

std::string Shape(CRope* r) {
  if (!r) return "";
  if (r->text) return "\"" + std::string(r->text) + "\"";
  return "(" + std::to_string(r->weight) + " " + Shape(r->left) + " " + Shape(r->right) + ")";
}

TEST(TextTrees, RopeMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const RopeScript script = MakeRopeScript(input);
    std::string ours;
    FilmRope(script, &ours);
    const auto leaf = [](const std::string& s) { return rope_leaf(s.c_str(), static_cast<int>(s.size())); };
    CRope* r = rope_concat(rope_concat(leaf(script.pieces[0]), leaf(script.pieces[1])), leaf(script.pieces[2]));
    std::string theirs = Captured([&] { rope_c_print(r); }) + "\n";
    theirs += std::to_string(rope_length(r)) + "\n" + std::string(1, rope_charAt(r, script.at)) + "\n";
    r = rope_insert(r, script.insert_at, script.inserted.c_str());
    theirs += Captured([&] { rope_c_print(r); }) + "\n";
    r = rope_erase(r, script.erase_at, script.erase_length);
    theirs += Captured([&] { rope_c_print(r); }) + "\n" + Shape(r) + "\n";
    rope_freeRope(r);
    EXPECT_EQ(ours, theirs);
  }
}

}  // namespace
}  // namespace algoviz
