// Merkle Tree.
// A binary tree of hashes. Each leaf is the hash of one data block; each
// parent is the hash of its two children concatenated. The root hash
// therefore commits to every block: change any block and the root changes.
// To prove one block belongs to the set you only need the O(log n)
// "sibling" hashes along its path to the root, not the other blocks.
// Used in Git, Bitcoin, BitTorrent, certificate transparency.
// NOTE: the hash here is 64-bit FNV-1a so the file stays self-contained.
// It is NOT cryptographically secure; real systems use SHA-256 or similar.
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_LEAVES 16
#define MAX_LEVELS 6  // enough for 16 leaves: 16 -> 8 -> 4 -> 2 -> 1

typedef uint64_t Hash;

/**
 * 64-bit FNV-1a hash of a byte buffer (not cryptographically secure).
 *
 * @param data bytes to hash
 * @param len number of bytes
 * @return hash value
 */
Hash fnv1a(const void *data, size_t len) {
  const unsigned char *p = data;
  Hash h = 14695981039346656037ULL;
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 1099511628211ULL;
  }
  return h;
}

/**
 * Hash of two child hashes (an internal node).
 *
 * @param left left child hash
 * @param right right child hash
 * @return parent hash
 */
Hash hashPair(Hash left, Hash right) {
  Hash both[2] = {left, right};
  return fnv1a(both, sizeof(both));
}

/** Merkle hash tree; level 0 holds leaf hashes and the last level holds the root. */
struct MerkleTree {
  Hash level[MAX_LEVELS][MAX_LEAVES];  // level[0] = leaves, last = root
  int size[MAX_LEVELS];
  int levels;
};

/**
 * Builds every level of the tree bottom-up; an odd node is paired with
 * itself.
 *
 * @param t tree to fill
 * @param blocks data blocks
 * @param n number of blocks
 */
void build(struct MerkleTree *t, const char *blocks[], int n) {
  t->size[0] = n;
  for (int i = 0; i < n; i++)
    t->level[0][i] = fnv1a(blocks[i], strlen(blocks[i]));

  t->levels = 1;
  while (t->size[t->levels - 1] > 1) {
    int cur = t->levels - 1, count = t->size[cur];
    t->size[cur + 1] = (count + 1) / 2;
    for (int i = 0; i < count; i += 2) {
      // an odd node out is paired with itself
      Hash right = (i + 1 < count) ? t->level[cur][i + 1] : t->level[cur][i];
      t->level[cur + 1][i / 2] = hashPair(t->level[cur][i], right);
    }
    t->levels++;
  }
}

/**
 * The root hash, which commits to every block.
 *
 * @param t the tree
 * @return root hash
 */
Hash root(struct MerkleTree *t) { return t->level[t->levels - 1][0]; }

/**
 * Collects the sibling hash at each level on the path from a leaf to the
 * root. O(log n).
 * collects the sibling hash at each level; returns how many were collected
 *
 * @param t the tree
 * @param index 0-based leaf index
 * @param proof output sibling hashes
 * @return number of hashes written to proof
 */
int getProof(struct MerkleTree *t, int index, Hash proof[]) {
  int count = 0;
  for (int l = 0; l < t->levels - 1; l++) {
    int sibling = (index % 2 == 0) ? index + 1 : index - 1;
    if (sibling >= t->size[l])
      sibling = index;  // odd node out was paired with itself
    proof[count++] = t->level[l][sibling];
    index /= 2;
  }
  return count;
}

/**
 * Recomputes the root from one block and its proof and compares it with the
 * expected root.
 * recompute the root from one block + its proof, compare with the known root
 *
 * @param block block contents being proven
 * @param index 0-based leaf index of that block
 * @param proof sibling hashes from getProof
 * @param proofLen number of hashes in proof
 * @param expectedRoot trusted root hash
 * @return true if the block belongs to the tree with that root
 */
int verify(const char *block, int index, Hash proof[], int proofLen, Hash expectedRoot) {
  Hash h = fnv1a(block, strlen(block));
  for (int i = 0; i < proofLen; i++) {
    // even index = we are the left child, odd = right child
    h = (index % 2 == 0) ? hashPair(h, proof[i]) : hashPair(proof[i], h);
    index /= 2;
  }
  return h == expectedRoot;
}

int main() {
  const char *blocks[] = {"tx-a", "tx-b", "tx-c", "tx-d", "tx-e"};
  int n = 5;

  struct MerkleTree t;
  build(&t, blocks, n);
  printf("Merkle root: %016llx\n", (unsigned long long)root(&t));

  Hash proof[MAX_LEVELS];
  int proofLen = getProof(&t, 2, proof);  // prove "tx-c" is in the tree
  printf("Proof for tx-c has %d hashes\n", proofLen);
  printf("Verify tx-c : %s\n", verify("tx-c", 2, proof, proofLen, root(&t)) ? "valid" : "INVALID");
  printf("Verify tx-x : %s\n", verify("tx-x", 2, proof, proofLen, root(&t)) ? "valid" : "INVALID");

  // tamper with one block and rebuild: the root changes
  blocks[3] = "tx-D";
  struct MerkleTree t2;
  build(&t2, blocks, n);
  printf("Root after tampering with tx-d: %016llx\n", (unsigned long long)root(&t2));
  return 0;
}
