#include <gtest/gtest.h>

#include <random>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "fits.hpp"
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
void pat_freeTree(CTrieNode*);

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
    all.push_back(
        MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
  return all;
}

TEST(TextTrees, PatriciaMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const WordScript script = MakeWordScript(input);
    std::string ours;
    FilmPatricia(script, &ours);
    CTrieNode* root = pat_createNode("", 0, 0);
    for (const auto& word : script.words) pat_insert(root, word.c_str());
    std::string theirs = Captured([&] { pat_display(root, 0); });
    for (const auto& word : script.queries)
      theirs += word + " " + std::to_string(pat_search(root, word.c_str())) + "\n";
    pat_freeTree(root);
    EXPECT_EQ(ours, theirs);
  }
}

std::string Shape(CRope* r) {
  if (!r) return "";
  if (r->text) return "\"" + std::string(r->text) + "\"";
  return "(" + std::to_string(r->weight) + " " + Shape(r->left) + " " + Shape(r->right) + ")";
}

std::string TheirsRope(const RopeScript& script) {
    const auto leaf = [](const std::string& s) { return rope_leaf(s.c_str(), static_cast<int>(s.size())); };
    CRope* r = leaf(script.pieces[0]);
    for (std::size_t k = 1; k < script.pieces.size(); ++k) r = rope_concat(r, leaf(script.pieces[k]));
    std::string theirs = Captured([&] { rope_c_print(r); }) + "\n";
    theirs += std::to_string(rope_length(r)) + "\n" + std::string(1, rope_charAt(r, script.at)) + "\n";
    r = rope_insert(r, script.insert_at, script.inserted.c_str());
    theirs += Captured([&] { rope_c_print(r); }) + "\n";
    r = rope_erase(r, script.erase_at, script.erase_length);
    theirs += Captured([&] { rope_c_print(r); }) + "\n" + Shape(r) + "\n";
    rope_freeRope(r);
    return theirs;
}

TEST(TextTrees, RopeMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const RopeScript script = MakeRopeScript(input);
    std::string ours;
    FilmRope(script, &ours);
    EXPECT_EQ(ours, TheirsRope(script));
  }
}

std::string Word(std::mt19937& rng, const std::string& letters, int shortest, int longest) {
  std::string out;
  for (int n = shortest + static_cast<int>(rng() % static_cast<unsigned>(longest - shortest + 1)); n > 0; --n)
    out += letters[rng() % letters.size()];
  return out;
}

// Your own words: from two or three letters, so they share starts, end inside one another, and
// come twice; searches for any of them, prefixes too.
TEST(TextTrees, PatriciaMatchesYourCodeOnAnyWords) {
  std::mt19937 rng(31);
  for (int round = 0; round < 400; ++round) {
    const std::string letters = round % 2 ? "ab" : "abz";
    WordScript script;
    const int longest = round % 4 < 2 ? 4 : 10;  // 10 letters, the most typed input takes
    for (int k = 1 + static_cast<int>(rng() % 8); k > 0; --k) script.words.push_back(Word(rng, letters, 1, longest));
    for (int k = static_cast<int>(rng() % 5); k > 0; --k) script.queries.push_back(Word(rng, letters, 1, longest));
    std::string ours;
    EXPECT_EQ(BadCaption(FilmPatricia(script, &ours)), "") << "round " << round;
    CTrieNode* root = pat_createNode("", 0, 0);
    for (const auto& word : script.words) pat_insert(root, word.c_str());
    std::string theirs = Captured([&] { pat_display(root, 0); });
    for (const auto& word : script.queries)
      theirs += word + " " + std::to_string(pat_search(root, word.c_str())) + "\n";
    pat_freeTree(root);
    EXPECT_EQ(ours, theirs) << "round " << round;
  }
}

// Your own rope: one to four pieces, empty ones too, and cuts anywhere, at the ends as well.
TEST(TextTrees, RopeMatchesYourCodeOnAnyScript) {
  std::mt19937 rng(32);
  for (int round = 0; round < 400; ++round) {
    RopeScript script;
    int length = 0;
    do {
      script.pieces.clear();
      for (int k = 1 + static_cast<int>(rng() % 4); k > 0; --k) script.pieces.push_back(Word(rng, "ab ", 0, 5));
      length = 0;
      for (const auto& piece : script.pieces) length += static_cast<int>(piece.size());
    } while (length == 0);  // charAt needs a letter
    script.at = static_cast<int>(rng() % static_cast<unsigned>(length));
    script.insert_at = static_cast<int>(rng() % static_cast<unsigned>(length + 1));
    script.inserted = Word(rng, "xy ", 0, 4);
    const int after = length + static_cast<int>(script.inserted.size());
    script.erase_at = static_cast<int>(rng() % static_cast<unsigned>(after + 1));
    script.erase_length = static_cast<int>(rng() % static_cast<unsigned>(after + 3));
    std::string ours;
    EXPECT_EQ(BadCaption(FilmRope(script, &ours)), "") << "round " << round;
    EXPECT_EQ(ours, TheirsRope(script)) << "round " << round;
  }
}

}  // namespace
}  // namespace algoviz
