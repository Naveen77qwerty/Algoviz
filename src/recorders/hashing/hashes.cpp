#include "recorders/hashing/hashes.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }

std::uint64_t Fnv1a(const void* data, std::size_t length) {  // fnv1a() in MerkleTree.c
  const auto* bytes = static_cast<const unsigned char*>(data);
  std::uint64_t h = 14695981039346656037ULL;
  for (std::size_t i = 0; i < length; ++i) {
    h ^= bytes[i];
    h *= 1099511628211ULL;
  }
  return h;
}
std::uint64_t Pair(std::uint64_t left, std::uint64_t right) {  // hashPair()
  const std::uint64_t both[2] = {left, right};
  return Fnv1a(both, sizeof(both));
}
std::uint64_t Hash(const std::string& block) { return Fnv1a(block.data(), block.size()); }

std::string Short(std::uint64_t h) {  // the last three hex digits; FNV's top ones barely move
  char text[8];
  std::snprintf(text, sizeof(text), "%03x", static_cast<unsigned>(h & 0xfff));
  return text;
}

std::string Forged(std::string block) {  // "tx-c" becomes "tx-C"
  block.back() = static_cast<char>(std::toupper(static_cast<unsigned char>(block.back())));
  return block;
}

}  // namespace

// ---- Merkle tree: each parent is the hash of its two children, so the root covers every block ----

MerkleScript MakeMerkleScript(const std::vector<int>& input) {
  auto rng = Seeded(input);
  MerkleScript script;
  std::string letters;
  for (std::size_t k = 0; letters.size() < static_cast<std::size_t>(Sized(input, 4, 8)); ++k) {
    char c = static_cast<char>('a' + (input[k % input.size()] % 26 + 26) % 26);
    while (letters.find(c) != std::string::npos) c = static_cast<char>('a' + (c - 'a' + 1) % 26);
    letters += c;
  }
  for (char c : letters) script.blocks.push_back(std::string("tx-") + c);
  script.proven = static_cast<int>(rng() % script.blocks.size());
  script.forged = Forged(script.blocks[static_cast<std::size_t>(script.proven)]);
  script.tampered = static_cast<int>(rng() % script.blocks.size());
  script.changed = Forged(script.blocks[static_cast<std::size_t>(script.tampered)]);
  return script;
}

Trace FilmMerkle(const MerkleScript& script, std::vector<std::uint64_t>* out) {
  Film film;
  std::vector<std::vector<std::uint64_t>> level;  // level[0]: the leaves; the last: the root
  std::vector<std::string> blocks = script.blocks;
  std::map<std::pair<int, int>, Tone> tones;            // by (level, index); level -1 is the blocks
  std::map<std::pair<int, int>, std::string> relabel;  // hashes worked out by verify, drawn instead
  int levels_shown = 0, top_shown = 0;  // while building: levels drawn, and nodes of the top one
  const auto at = [&](int l, int i) { return level[static_cast<std::size_t>(l)][static_cast<std::size_t>(i)]; };
  const auto size = [&](int l) { return static_cast<int>(level[static_cast<std::size_t>(l)].size()); };
  const auto picture = [&](const std::string& caption) {
    const auto tone = [&](int l, int i) {
      const auto found = tones.find({l, i});
      return found == tones.end() ? Tone::Plain : found->second;
    };
    const auto label = [&](int l, int i) {
      const auto found = relabel.find({l, i});
      return found == relabel.end() ? Short(at(l, i)) : found->second;
    };
    GridPanel names;
    names.rows = {"blocks"};
    names.cells.emplace_back();
    for (int i = 0; i < static_cast<int>(blocks.size()); ++i)
      names.cells[0].push_back({blocks[static_cast<std::size_t>(i)], tone(-1, i)});
    if (levels_shown > 0) {  // still building: the levels as rows of hashes, the newest on top
      GridPanel rows;
      for (int l = levels_shown - 1; l >= 0; --l) {
        rows.rows.push_back("level " + S(l));
        rows.cells.emplace_back();
        for (int i = 0; i < (l == levels_shown - 1 ? top_shown : size(l)); ++i)
          rows.cells.back().push_back({label(l, i), tone(l, i)});
      }
      film.Shot({rows, names}, caption);
    } else {  // one tree, the root on top; a node left without a partner has one child
      TreePanel tree;
      std::vector<int> first;  // the panel index of each level's first node
      for (int l = 0; l < static_cast<int>(level.size()); ++l) {
        first.push_back(static_cast<int>(tree.nodes.size()));
        for (int i = 0; i < size(l); ++i) {
          std::vector<int> children;
          for (int c = 2 * i; l > 0 && c <= 2 * i + 1 && c < size(l - 1); ++c)
            children.push_back(first[static_cast<std::size_t>(l - 1)] + c);
          tree.nodes.push_back({label(l, i), tone(l, i), children});
        }
      }
      tree.root = first.back();
      film.Shot({tree, names}, caption);
    }
    tones.clear();
    relabel.clear();
  };
  // build(): leaves from the blocks, then each level from pairs of the one below
  const auto build = [&](bool show) {
    level = {{}};
    for (const auto& block : blocks) level[0].push_back(Hash(block));
    if (show) {
      levels_shown = 1;
      top_shown = size(0);
      for (int i = 0; i < top_shown; ++i) tones[{0, i}] = Tone::Change;
      picture("Level 0: each block's own hash.");
    }
    while (level.back().size() > 1) {
      const int l = static_cast<int>(level.size());
      level.emplace_back();
      for (int i = 0; i < size(l - 1); i += 2) {
        const bool alone = i + 1 >= size(l - 1);  // an odd node out is paired with itself
        const std::uint64_t left = at(l - 1, i), right = alone ? left : at(l - 1, i + 1);
        level.back().push_back(Pair(left, right));
        ++film.Count("hashes");
        if (!show) continue;
        levels_shown = l + 1;
        top_shown = size(l);
        tones[{l, i / 2}] = Tone::Change;
        tones[{l - 1, i}] = Tone::Look;
        if (!alone) tones[{l - 1, i + 1}] = Tone::Look;
        picture(alone ? Short(left) + " has no partner: hashed with itself, " + Short(level.back().back()) + "."
                      : "hash(" + Short(left) + " + " + Short(right) + ") = " + Short(level.back().back()) + ".");
      }
    }
    levels_shown = 0;  // from now on, drawn as a tree
  };
  build(true);
  const std::uint64_t root = level.back()[0];
  std::vector<std::uint64_t> result{root};
  tones[{static_cast<int>(level.size()) - 1, 0}] = Tone::Done;
  picture("The root, " + Short(root) + ", stands for every block.");
  // getProof(): the sibling at each level on the way up
  std::vector<std::uint64_t> proof;
  for (int l = 0, index = script.proven; l + 1 < static_cast<int>(level.size()); ++l, index /= 2) {
    int sibling = index % 2 == 0 ? index + 1 : index - 1;
    if (sibling >= size(l)) sibling = index;  // an odd node out was paired with itself
    proof.push_back(at(l, sibling));
    tones[{l, sibling}] = Tone::Look;
    tones[{l, index}] = Tone::Mark;
  }
  result.push_back(proof.size());
  const std::string& block = blocks[static_cast<std::size_t>(script.proven)];
  picture("Proof for " + block + ": its sibling on each level, " + S(static_cast<int>(proof.size())) + ".");
  // verify(): hash up from the block with the proof, and compare with the root
  for (const std::string& claim : {block, script.forged}) {
    std::uint64_t h = Hash(claim);
    int index = script.proven;
    relabel[{0, index}] = Short(h);
    tones[{0, index}] = Tone::Mark;
    for (int i = 0; i < static_cast<int>(proof.size()); ++i, index /= 2) {
      h = index % 2 == 0 ? Pair(h, proof[static_cast<std::size_t>(i)]) : Pair(proof[static_cast<std::size_t>(i)], h);
      relabel[{i + 1, index / 2}] = Short(h);
      tones[{i + 1, index / 2}] = h == at(i + 1, index / 2) ? Tone::Done : Tone::Change;
    }
    const bool valid = h == root;
    result.push_back(valid);
    picture("verify(" + claim + "): ends at " + Short(h) +
            (valid ? ", the root: valid." : ", not " + Short(root) + ": INVALID."));
  }
  // change one block and build again: every hash above it changes
  const std::string before = blocks[static_cast<std::size_t>(script.tampered)];
  blocks[static_cast<std::size_t>(script.tampered)] = script.changed;
  tones[{-1, script.tampered}] = Tone::Change;
  const auto old = level;
  build(false);
  for (int l = 0, index = script.tampered; l < static_cast<int>(level.size()); ++l, index /= 2)
    tones[{l, index}] =
        at(l, index) == old[static_cast<std::size_t>(l)][static_cast<std::size_t>(index)] ? Tone::Look : Tone::Change;
  result.push_back(level.back()[0]);
  picture(before + " becomes " + blocks[static_cast<std::size_t>(script.tampered)] + ": the root is now " +
          Short(level.back()[0]) + ".");
  picture(level.back()[0] == root ? "Done: the same block, so the same root."
                                  : "Done: one block changed, and the root shows it.");
  if (out) *out = result;
  return film.Take();
}

// ---- Bloom filter: each item sets 3 of 256 bits; any 0 among them proves an item absent ----

BloomScript MakeBloomScript(const std::vector<int>& input) {
  static const std::vector<std::string> pool{"apple", "banana", "cherry", "grape", "mango", "lemon", "peach", "plum",
                                             "kiwi",  "melon",  "olive",  "pear",  "fig",   "date",  "lime",  "guava"};
  auto rng = Seeded(input);
  std::vector<std::string> left = pool;
  std::shuffle(left.begin(), left.end(), rng);
  BloomScript script;
  const auto count = static_cast<std::size_t>(Sized(input, 3, 6));
  script.added.assign(left.begin(), left.begin() + static_cast<long>(count));
  script.queries = {script.added[0], script.added[count - 1], left[count], left[count + 1]};
  return script;
}

Trace FilmBloom(const BloomScript& script, std::vector<int>* out) {
  constexpr unsigned long kBits = 256;
  Film film;
  std::vector<bool> bits(kBits, false);
  const auto hash1 = [](const std::string& s) {
    unsigned long h = 5381;
    for (unsigned char c : s) h = h * 33 + c;
    return h;
  };
  const auto hash2 = [](const std::string& s) {
    unsigned long h = 2166136261UL;
    for (unsigned char c : s) {
      h ^= c;
      h *= 16777619UL;
    }
    return h | 1;
  };
  const auto slots = [&](const std::string& item) {  // h1 + i*h2, for i = 0, 1, 2
    std::vector<int> out3;
    for (unsigned long i = 0; i < 3; ++i) out3.push_back(static_cast<int>((hash1(item) + i * hash2(item)) % kBits));
    return out3;
  };
  // the 256 bits as 8 lines of 32: · is 0, ■ is 1, and ◆ marks the bits the current item uses
  const auto picture = [&](const std::vector<int>& marked, const std::string& caption) {
    GridPanel map;
    for (int row = 0; row < 8; ++row) {
      std::string line;
      for (int k = row * 32; k < row * 32 + 32; ++k)
        line += std::find(marked.begin(), marked.end(), k) != marked.end() ? "◆"
                : bits[static_cast<std::size_t>(k)]                        ? "■"
                                                                           : "·";
      map.rows.push_back(S(row * 32));
      map.cells.push_back({{line, Tone::Plain}});
    }
    std::vector<Panel> panels{map};
    if (!marked.empty()) {
      GridPanel look;
      look.rows = {"bit", "is"};
      look.cells.resize(2);
      for (int k : marked) {
        look.cells[0].push_back({S(k), Tone::Plain});
        look.cells[1].push_back({bits[static_cast<std::size_t>(k)] ? "1" : "0",
                                 bits[static_cast<std::size_t>(k)] ? Tone::Done : Tone::Change});
      }
      panels.push_back(look);
    }
    film.Shot(panels, caption);
  };
  picture({}, "256 bits, all 0; each item will set 3 of them.");
  for (const std::string& item : script.added) {
    const auto at = slots(item);
    for (int k : at) bits[static_cast<std::size_t>(k)] = true;
    ++film.Count("added");
    picture(at, "add(" + item + "): bits " + S(at[0]) + ", " + S(at[1]) + " and " + S(at[2]) + " are 1.");
  }
  std::vector<int> result;
  for (std::size_t q = 0; q < script.queries.size(); ++q) {
    const std::string& item = script.queries[q];
    const auto at = slots(item);
    std::vector<int> checked;
    bool maybe = true;
    for (int k : at) {  // stops at the first 0, as mightContain() does
      checked.push_back(k);
      ++film.Count("bits read");
      if (!bits[static_cast<std::size_t>(k)]) {
        maybe = false;
        break;
      }
    }
    result.push_back(maybe);
    const bool was_added = std::find(script.added.begin(), script.added.end(), item) != script.added.end();
    picture(checked, !maybe ? item + ": bit " + S(checked.back()) + " is 0, so surely absent."
                     : was_added ? item + ": all 3 bits are 1, probably present."
                                 : item + ": all 3 are 1, yet never added.");
  }
  for (std::size_t byte = 0; byte < kBits / 8; ++byte) {
    int value = 0;
    for (int b = 0; b < 8; ++b) value |= bits[byte * 8 + static_cast<std::size_t>(b)] ? 1 << b : 0;
    result.push_back(value);
  }
  int set = 0;
  for (bool b : bits) set += b;
  picture({}, "Done: " + S(set) + " of 256 bits set by " + S(static_cast<int>(script.added.size())) + " items.");
  if (out) *out = result;
  return film.Take();
}

Trace RecordMerkle(std::vector<int> input) { return FilmMerkle(MakeMerkleScript(input)); }
Trace RecordBloom(std::vector<int> input) { return FilmBloom(MakeBloomScript(input)); }

}  // namespace algoviz
