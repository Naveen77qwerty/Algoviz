// Bloom Filter.
// A compact probabilistic set. Adding an item sets k bits in a bit array
// (chosen by k hash functions); checking an item looks at those same k
// bits. If any bit is 0 the item is DEFINITELY not in the set; if all are
// 1 it is PROBABLY in the set - other items may have set those bits by
// coincidence (a false positive). False negatives are impossible, and
// items cannot be removed. Memory is a few bits per item no matter how
// large the item is.
// The k hashes are derived from two base hashes: h_i = h1 + i*h2.
#include <bitset>
#include <iostream>
#include <string>
using namespace std;

/** Fixed-size Bloom filter for strings (no false negatives, some false positives). */
class BloomFilter {
    static const size_t BITS = 256;
    static const int NUM_HASHES = 3;
    bitset<BITS> bits;

    /**
     * First base hash (djb2).
     * djb2
     *
     * @param s string to hash
     * @return hash value
     */
    static size_t hash1(const string &s) {
        size_t h = 5381;
        for (unsigned char c : s)
            h = h * 33 + c;
        return h;
    }

    /**
     * Second base hash (FNV-1a), forced odd so it never stalls the double
     * hashing.
     * FNV-1a
     *
     * @param s string to hash
     * @return hash value
     */
    static size_t hash2(const string &s) {
        size_t h = 2166136261UL;
        for (unsigned char c : s) {
            h ^= c;
            h *= 16777619UL;
        }
        return h | 1;  // odd, so it never degenerates to the same slot each round
    }

public:
    /**
     * Adds an item by setting its NUM_HASHES bits.
     *
     * @param item string to add
     */
    void add(const string &item) {
        size_t h1 = hash1(item), h2 = hash2(item);
        for (int i = 0; i < NUM_HASHES; i++)
            bits.set((h1 + i * h2) % BITS);
    }

    /**
     * Membership test: false means definitely absent, true means probably
     * present.
     *
     * @param item string to test
     * @return false if any of the item's bits is clear
     */
    bool mightContain(const string &item) const {
        size_t h1 = hash1(item), h2 = hash2(item);
        for (int i = 0; i < NUM_HASHES; i++)
            if (!bits.test((h1 + i * h2) % BITS))
                return false;  // one empty bit is proof of absence
        return true;
    }
};

int main() {
    BloomFilter bf;
    for (string s : {"apple", "banana", "cherry"})
        bf.add(s);

    for (string q : {"apple", "banana", "cherry", "grape", "mango"})
        cout << q << " -> " << (bf.mightContain(q) ? "probably present" : "definitely absent") << "\n";
    return 0;
}
