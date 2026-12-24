#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "core/input.hpp"
#include "fits.hpp"
#include "recorders/hashing/hashes.hpp"

// Your Merkle tree and Bloom filter files, renamed so they can be linked (see tests/CMakeLists.txt).
extern "C" {
struct CMerkle {
  std::uint64_t level[6][16];
  int size[6];
  int levels;
};
void mk_build(CMerkle*, const char**, int);
std::uint64_t mk_root(CMerkle*);
int mk_getProof(CMerkle*, int, std::uint64_t*);
int mk_verify(const char*, int, std::uint64_t*, int, std::uint64_t);

struct CBloom {
  unsigned char bits[32];
};
void bloom_add(CBloom*, const char*);
int bloom_mightContain(CBloom*, const char*);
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

// The block with its last letter in capitals, as main() forges "tx-x" and tampers "tx-D".
std::string Forged(std::string block) {
  block.back() = static_cast<char>(block.back() - 'a' + 'A');
  return block;
}

std::vector<std::uint64_t> TheirsMerkle(const MerkleScript& script) {
    std::vector<std::string> blocks = script.blocks;
    std::vector<const char*> pointers;
    for (const auto& block : blocks) pointers.push_back(block.c_str());
    const int n = static_cast<int>(blocks.size());
    CMerkle t{};
    mk_build(&t, pointers.data(), n);
    std::vector<std::uint64_t> theirs = {mk_root(&t)};
    std::uint64_t proof[6] = {};
    const int length = mk_getProof(&t, script.proven, proof);
    theirs.push_back(static_cast<std::uint64_t>(length));
    const std::string& real = blocks[static_cast<std::size_t>(script.proven)];
    theirs.push_back(static_cast<std::uint64_t>(mk_verify(real.c_str(), script.proven, proof, length, mk_root(&t))));
    theirs.push_back(
        static_cast<std::uint64_t>(mk_verify(script.forged.c_str(), script.proven, proof, length, mk_root(&t))));

    blocks[static_cast<std::size_t>(script.tampered)] = script.changed;
    pointers.clear();
    for (const auto& block : blocks) pointers.push_back(block.c_str());
    CMerkle t2{};
    mk_build(&t2, pointers.data(), n);
    theirs.push_back(mk_root(&t2));
    return theirs;
}

TEST(Hashes, MerkleMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const MerkleScript script = MakeMerkleScript(input);
    std::vector<std::uint64_t> ours;
    FilmMerkle(script, &ours);
    EXPECT_EQ(script.forged, Forged(script.blocks[static_cast<std::size_t>(script.proven)]));
    EXPECT_EQ(script.changed, Forged(script.blocks[static_cast<std::size_t>(script.tampered)]));
    EXPECT_EQ(ours, TheirsMerkle(script));
  }
}

std::string Text(std::mt19937& rng, const std::string& letters, int shortest, int longest) {
  std::string out;
  for (int n = shortest + static_cast<int>(rng() % static_cast<unsigned>(longest - shortest + 1)); n > 0; --n)
    out += letters[rng() % letters.size()];
  return out;
}

// Your own blocks: 1 to 16 (MAX_LEAVES), repeated ones, a forgery that is the real block, a change
// that changes nothing.
TEST(Hashes, MerkleMatchesYourCodeOnAnyScript) {
  std::mt19937 rng(41);
  for (int round = 0; round < 300; ++round) {
    MerkleScript script;
    for (int k = 1 + static_cast<int>(rng() % 16); k > 0; --k) script.blocks.push_back(Text(rng, "ab", 1, 8));
    const auto n = static_cast<unsigned>(script.blocks.size());
    script.proven = static_cast<int>(rng() % n);
    script.forged = rng() % 4 ? Text(rng, "ab", 1, 8) : script.blocks[static_cast<std::size_t>(script.proven)];
    script.tampered = static_cast<int>(rng() % n);
    script.changed = rng() % 4 ? Text(rng, "ab", 1, 8) : script.blocks[static_cast<std::size_t>(script.tampered)];
    std::vector<std::uint64_t> ours;
    EXPECT_EQ(BadCaption(FilmMerkle(script, &ours)), "") << "round " << round;
    EXPECT_EQ(ours, TheirsMerkle(script)) << "round " << round;
  }
}

TEST(Hashes, MerkleProofsAreValidAndForgeriesAreNot) {
  for (const auto& input : Inputs()) {
    std::vector<std::uint64_t> out;
    FilmMerkle(MakeMerkleScript(input), &out);
    ASSERT_EQ(out.size(), 5u);
    EXPECT_EQ(out[2], 1u);
    EXPECT_EQ(out[3], 0u);
    EXPECT_NE(out[0], out[4]);  // changing a block changes the root
  }
}

TEST(Hashes, BloomMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const BloomScript script = MakeBloomScript(input);
    std::vector<int> ours;
    FilmBloom(script, &ours);

    CBloom bf;
    std::memset(&bf, 0, sizeof bf);
    for (const auto& item : script.added) bloom_add(&bf, item.c_str());
    std::vector<int> theirs;
    for (const auto& item : script.queries) theirs.push_back(bloom_mightContain(&bf, item.c_str()));
    for (unsigned char byte : bf.bits) theirs.push_back(byte);
    EXPECT_EQ(ours, theirs);
    EXPECT_EQ(ours[0], 1);  // no false negatives
    EXPECT_EQ(ours[1], 1);
  }
}

void ExpectSaysWhetherAdded(const BloomScript& script, const Trace& trace, const std::vector<int>& found);

// Your own words, up to 12 letters: some added twice, queries of any of them or none.
TEST(Hashes, BloomMatchesYourCodeOnAnyScript) {
  std::mt19937 rng(42);
  for (int round = 0; round < 300; ++round) {
    BloomScript script;
    for (int k = static_cast<int>(rng() % 12); k > 0; --k) script.added.push_back(Text(rng, "abc", 1, 12));
    for (int k = static_cast<int>(rng() % 6); k > 0; --k)
      script.queries.push_back(!script.added.empty() && rng() % 2 ? script.added[rng() % script.added.size()]
                                                                  : Text(rng, "abc", 1, 12));
    std::vector<int> ours;
    const Trace trace = FilmBloom(script, &ours);
    EXPECT_EQ(BadCaption(trace), "") << "round " << round;
    CBloom bf;
    std::memset(&bf, 0, sizeof bf);
    for (const auto& item : script.added) bloom_add(&bf, item.c_str());
    std::vector<int> theirs;
    for (const auto& item : script.queries) theirs.push_back(bloom_mightContain(&bf, item.c_str()));
    for (unsigned char byte : bf.bits) theirs.push_back(byte);
    EXPECT_EQ(ours, theirs) << "round " << round;
    ExpectSaysWhetherAdded(script, trace, ours);
  }
}

// A query found in the filter is "probably present" if it was added, and a false positive if not.
void ExpectSaysWhetherAdded(const BloomScript& script, const Trace& trace, const std::vector<int>& found) {
  for (std::size_t q = 0; q < script.queries.size(); ++q) {
    if (!found[q]) continue;
    const std::string& item = script.queries[q];
    const bool added = std::find(script.added.begin(), script.added.end(), item) != script.added.end();
    const std::string said =
        added ? item + ": all 3 bits are 1, probably present." : item + ": all 3 are 1, yet never added.";
    EXPECT_TRUE(std::any_of(trace.scenes.begin(), trace.scenes.end(), [&](const Scene& s) {
      return s.caption == said;
    })) << said;
  }
}

// A crowded filter: 60 words set about 180 of the 256 bits, so some word never added is found.
TEST(Hashes, BloomCallsAFalsePositiveOne) {
  BloomScript script;
  for (int k = 0; k < 60; ++k) script.added.push_back("w" + std::to_string(k));
  CBloom bf;
  std::memset(&bf, 0, sizeof bf);
  for (const auto& item : script.added) bloom_add(&bf, item.c_str());
  for (int k = 0; k < 1000 && script.queries.size() < 2; ++k)
    if (bloom_mightContain(&bf, ("x" + std::to_string(k)).c_str())) script.queries.push_back("x" + std::to_string(k));
  ASSERT_EQ(script.queries.size(), 2u);
  script.queries.push_back("w7");
  std::vector<int> ours;
  const Trace trace = FilmBloom(script, &ours);
  ExpectSaysWhetherAdded(script, trace, ours);
}

}  // namespace
}  // namespace algoviz
