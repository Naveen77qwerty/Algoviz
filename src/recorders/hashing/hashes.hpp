#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "core/step.hpp"

// Two programs built on hashes, from third_party/dsa/C/data_structures/non-linear: MerkleTree.c
// (in Trees) and BloomFilter.c (in Hashing). Hashes are drawn as their last three hex digits.
namespace algoviz {

// The calls MerkleTree.c's main() makes: build, a proof for one block, verifying it and a
// forged block with that proof, then the root after one block changes.
struct MerkleScript {
  std::vector<std::string> blocks;  // 1 to 16, MAX_LEAVES in the C
  int proven = 0;                   // the block a proof is made for
  std::string forged = {};          // verified with that proof, as "tx-x" is
  int tampered = 0;                 // the block changed at the end
  std::string changed = {};         // what it becomes, as "tx-d" becomes "tx-D"
};
MerkleScript MakeMerkleScript(const std::vector<int>& input);
// `out` receives the root, the proof's length, verify() for the real block and for the forged one
// (1 or 0), and the root after the change.
Trace FilmMerkle(const MerkleScript& script, std::vector<std::uint64_t>* out = nullptr);

struct BloomScript {
  std::vector<std::string> added;
  std::vector<std::string> queries;  // two that were added, then two that were not
};
BloomScript MakeBloomScript(const std::vector<int>& input);
// `out` receives mightContain() for each query (1 or 0), then the 32 bytes of the bit array.
Trace FilmBloom(const BloomScript& script, std::vector<int>* out = nullptr);

Trace RecordMerkle(std::vector<int> input);
Trace RecordBloom(std::vector<int> input);

}  // namespace algoviz
