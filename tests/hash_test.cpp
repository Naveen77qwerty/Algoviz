#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "core/input.hpp"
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
    all.push_back(MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
  return all;
}

// The block with its last letter in capitals, as main() forges "tx-x" and tampers "tx-D".
std::string Forged(std::string block) {
  block.back() = static_cast<char>(block.back() - 'a' + 'A');
  return block;
}

TEST(Hashes, MerkleMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const MerkleScript script = MakeMerkleScript(input);
    std::vector<std::uint64_t> ours;
    FilmMerkle(script, &ours);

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
    theirs.push_back(static_cast<std::uint64_t>(mk_verify(Forged(real).c_str(), script.proven, proof, length, mk_root(&t))));

    blocks[static_cast<std::size_t>(script.tampered)] = Forged(blocks[static_cast<std::size_t>(script.tampered)]);
    pointers.clear();
    for (const auto& block : blocks) pointers.push_back(block.c_str());
    CMerkle t2{};
    mk_build(&t2, pointers.data(), n);
    theirs.push_back(mk_root(&t2));
    EXPECT_EQ(ours, theirs);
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

}  // namespace
}  // namespace algoviz
