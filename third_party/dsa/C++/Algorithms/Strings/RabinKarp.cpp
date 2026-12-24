// Rabin-Karp string matching.
// Instead of comparing the pattern to every window of the text character
// by character, compare hashes. The hash of the next window is derived
// from the previous one in O(1) (rolling hash): drop the leading char,
// shift, add the trailing char. Only when hashes match do we compare the
// actual characters, since different strings can collide.
// Average O(n + m), worst case O(n*m) when collisions are constant.
#include <iostream>
#include <string>
#include <vector>
using namespace std;

const int BASE = 256;   // size of the alphabet
const int PRIME = 101;  // modulus, small prime keeps the demo easy to follow

/**
 * Finds every occurrence of pattern in text using a rolling hash. Average O(n
 * + m), worst case O(n * m).
 *
 * @param text text to search in
 * @param pattern pattern to find
 * @return start index of every match, in increasing order
 */
vector<int> rabinKarp(const string &text, const string &pattern) {
    vector<int> matches;
    int n = text.size(), m = pattern.size();
    if (m == 0 || m > n)
        return matches;

    // weight of the leading character in a window: BASE^(m-1) % PRIME
    int highPower = 1;
    for (int i = 0; i < m - 1; i++)
        highPower = (highPower * BASE) % PRIME;

    // chars are read as unsigned: a signed char above 127 is negative, and a
    // negative first hash never equals a rolled one, which is kept positive
    int patHash = 0, winHash = 0;
    for (int i = 0; i < m; i++) {
        patHash = (BASE * patHash + (unsigned char)pattern[i]) % PRIME;
        winHash = (BASE * winHash + (unsigned char)text[i]) % PRIME;
    }

    for (int i = 0; i <= n - m; i++) {
        // equal hash is only a hint - confirm with a real comparison
        if (patHash == winHash && text.compare(i, m, pattern) == 0)
            matches.push_back(i);

        if (i < n - m) {
            winHash = (BASE * (winHash - (unsigned char)text[i] * highPower) + (unsigned char)text[i + m]) % PRIME;
            if (winHash < 0)
                winHash += PRIME;  // % can go negative
        }
    }
    return matches;
}

int main() {
    string text = "GEEKS FOR GEEKS";
    string pattern = "GEEK";

    vector<int> matches = rabinKarp(text, pattern);
    if (matches.empty())
        cout << "Pattern not found\n";
    for (int idx : matches)
        cout << "Pattern found at index " << idx << "\n";
    return 0;
}
