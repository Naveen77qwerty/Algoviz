// Bloom Filter.
// A compact probabilistic set. Adding an item sets k bits in a bit array
// (chosen by k hash functions); checking an item looks at those same k
// bits. If any bit is 0 the item is DEFINITELY not in the set; if all are
// 1 it is PROBABLY in the set - other items may have set those bits by
// coincidence (a false positive). False negatives are impossible, and
// items cannot be removed. Memory is a few bits per item no matter how
// large the item is.
// The k hashes are derived from two base hashes: h_i = h1 + i*h2.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BITS 256
#define NUM_HASHES 3

/** Fixed-size Bloom filter for strings (no false negatives, some false positives). */
struct BloomFilter {
  unsigned char bits[BITS / 8];
};

/**
 * First base hash (djb2).
 * djb2
 *
 * @param s string to hash
 * @return hash value
 */
unsigned long hash1(const char *s) {
  unsigned long h = 5381;
  while (*s)
    h = h * 33 + (unsigned char)*s++;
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
unsigned long hash2(const char *s) {
  unsigned long h = 2166136261UL;
  while (*s) {
    h ^= (unsigned char)*s++;
    h *= 16777619UL;
  }
  return h | 1;  // odd, so it never degenerates to the same slot each round
}

/**
 * Sets bit i in the bit array.
 *
 * @param bf the filter
 * @param i bit position
 */
void setBit(struct BloomFilter *bf, unsigned long i) {
  bf->bits[i / 8] |= 1 << (i % 8);
}

/**
 * Reads bit i of the bit array.
 *
 * @param bf the filter
 * @param i bit position
 * @return 1 if set, 0 otherwise
 */
int getBit(struct BloomFilter *bf, unsigned long i) {
  return (bf->bits[i / 8] >> (i % 8)) & 1;
}

/**
 * Adds an item by setting its NUM_HASHES bits.
 *
 * @param bf the filter
 * @param item string to add
 */
void add(struct BloomFilter *bf, const char *item) {
  unsigned long h1 = hash1(item), h2 = hash2(item);
  for (int i = 0; i < NUM_HASHES; i++)
    setBit(bf, (h1 + i * h2) % BITS);
}

/**
 * Membership test: false means definitely absent, true means probably
 * present.
 *
 * @param bf the filter
 * @param item string to test
 * @return false if any of the item's bits is clear
 */
int mightContain(struct BloomFilter *bf, const char *item) {
  unsigned long h1 = hash1(item), h2 = hash2(item);
  for (int i = 0; i < NUM_HASHES; i++)
    if (!getBit(bf, (h1 + i * h2) % BITS))
      return 0;  // one empty bit is proof of absence
  return 1;
}

int main() {
  struct BloomFilter bf;
  memset(&bf, 0, sizeof(bf));

  const char *added[] = {"apple", "banana", "cherry"};
  for (int i = 0; i < 3; i++)
    add(&bf, added[i]);

  const char *queries[] = {"apple", "banana", "cherry", "grape", "mango"};
  for (int i = 0; i < 5; i++)
    printf("%-7s -> %s\n", queries[i],
           mightContain(&bf, queries[i]) ? "probably present" : "definitely absent");
  return 0;
}
