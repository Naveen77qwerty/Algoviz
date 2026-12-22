// Merkle Tree.
// A binary tree of hashes. Each leaf is the hash of one data block; each
// parent is the hash of its two children concatenated. The root hash
// therefore commits to every block: change any block and the root changes.
// To prove one block belongs to the set you only need the O(log n)
// "sibling" hashes along its path to the root, not the other blocks.
// Used in Git, Bitcoin, BitTorrent, certificate transparency.
// NOTE: the hash here is 64-bit FNV-1a so the file stays self-contained.
// It is NOT cryptographically secure; real systems use SHA-256 or similar.
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

typedef uint64_t Hash;

/**
 * 64-bit FNV-1a hash of a byte buffer (not cryptographically secure).
 *
 * @param data bytes to hash
 * @param len number of bytes
 * @return hash value
 */
Hash fnv1a(const void *data, size_t len) {
    const unsigned char *p = static_cast<const unsigned char *>(data);
    Hash h = 14695981039346656037ULL;
    for (size_t i = 0; i < len; i++) {
        h ^= p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

/**
 * Hashes one data block (a leaf).
 *
 * @param s block contents
 * @return leaf hash
 */
Hash hashBlock(const string &s) { return fnv1a(s.data(), s.size()); }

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

/**
 * Formats a hash as 16 hex digits.
 *
 * @param h hash to format
 * @return hex string
 */
string hex(Hash h) {
    char buf[17];
    snprintf(buf, sizeof(buf), "%016llx", (unsigned long long)h);
    return buf;
}

/** Merkle hash tree; level 0 holds leaf hashes and the last level holds the root. */
class MerkleTree {
    vector<vector<Hash>> levels;  // levels[0] = leaves, back() = {root}

public:
    MerkleTree(const vector<string> &blocks) {
        vector<Hash> cur;
        for (const string &b : blocks)
            cur.push_back(hashBlock(b));
        levels.push_back(cur);

        while (levels.back().size() > 1) {
            const vector<Hash> &prev = levels.back();
            vector<Hash> next;
            for (size_t i = 0; i < prev.size(); i += 2) {
                // an odd node out is paired with itself
                Hash right = (i + 1 < prev.size()) ? prev[i + 1] : prev[i];
                next.push_back(hashPair(prev[i], right));
            }
            levels.push_back(next);
        }
    }

    /**
     * The root hash, which commits to every block.
     *
     * @return root hash
     */
    Hash root() const { return levels.back()[0]; }

    /**
     * Collects the sibling hash at each level on the path from a leaf to the
     * root. O(log n).
     * the sibling hash at each level on the way up from leaf `index`
     *
     * @param index 0-based leaf index
     * @return the sibling hashes from leaf level up to just below the root
     */
    vector<Hash> getProof(size_t index) const {
        vector<Hash> proof;
        for (size_t l = 0; l + 1 < levels.size(); l++) {
            size_t sibling = (index % 2 == 0) ? index + 1 : index - 1;
            if (sibling >= levels[l].size())
                sibling = index;  // odd node out was paired with itself
            proof.push_back(levels[l][sibling]);
            index /= 2;
        }
        return proof;
    }

    /**
     * Recomputes the root from one block and its proof and compares it with
     * the expected root.
     * recompute the root from one block + its proof, compare with the known
     * root
     *
     * @param block block contents being proven
     * @param index 0-based leaf index of that block
     * @param proof sibling hashes from getProof
     * @param expectedRoot trusted root hash
     * @return true if the block belongs to the tree with that root
     */
    static bool verify(const string &block, size_t index, const vector<Hash> &proof, Hash expectedRoot) {
        Hash h = hashBlock(block);
        for (Hash sibling : proof) {
            // even index = we are the left child, odd = right child
            h = (index % 2 == 0) ? hashPair(h, sibling) : hashPair(sibling, h);
            index /= 2;
        }
        return h == expectedRoot;
    }
};

int main() {
    vector<string> blocks = {"tx-a", "tx-b", "tx-c", "tx-d", "tx-e"};
    MerkleTree tree(blocks);
    cout << "Merkle root: " << hex(tree.root()) << "\n";

    vector<Hash> proof = tree.getProof(2);  // prove "tx-c" is in the tree
    cout << "Proof for tx-c has " << proof.size() << " hashes\n";
    cout << "Verify tx-c : " << (MerkleTree::verify("tx-c", 2, proof, tree.root()) ? "valid" : "INVALID") << "\n";
    cout << "Verify tx-x : " << (MerkleTree::verify("tx-x", 2, proof, tree.root()) ? "valid" : "INVALID") << "\n";

    // tamper with one block and rebuild: the root changes
    blocks[3] = "tx-D";
    MerkleTree tampered(blocks);
    cout << "Root after tampering with tx-d: " << hex(tampered.root()) << "\n";
    return 0;
}
