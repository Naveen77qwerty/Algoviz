// Knuth-Morris-Pratt string matching.
// Naive matching restarts from scratch after a mismatch. KMP instead
// precomputes, for every prefix of the pattern, the length of its longest
// proper prefix that is also a suffix (the LPS table). On a mismatch that
// table says how far the pattern can slide without re-reading text we have
// already matched, so the text pointer never moves backwards.
// O(n + m) time, O(m) extra space.
#include <iostream>
#include <string>
#include <vector>
using namespace std;

/**
 * Builds the longest-proper-prefix-that-is-also-a-suffix table for every
 * prefix of the pattern. Time O(m).
 *
 * @param pattern pattern being searched for
 * @return the LPS table
 */
vector<int> buildLPS(const string &pattern) {
    int m = pattern.size();
    vector<int> lps(m, 0);
    int len = 0;  // length of the current matching prefix-suffix

    for (int i = 1; i < m;) {
        if (pattern[i] == pattern[len]) {
            lps[i++] = ++len;
        } else if (len > 0) {
            // fall back to the next shorter prefix-suffix; don't advance i
            len = lps[len - 1];
        } else {
            lps[i++] = 0;
        }
    }
    return lps;
}

/**
 * Finds every occurrence of pattern in text. Time O(n + m).
 * returns every index where pattern occurs in text
 *
 * @param text text to search in
 * @param pattern pattern to find
 * @return start index of every match, in increasing order
 */
vector<int> kmpSearch(const string &text, const string &pattern) {
    vector<int> matches;
    int n = text.size(), m = pattern.size();
    if (m == 0 || m > n)
        return matches;

    vector<int> lps = buildLPS(pattern);

    for (int i = 0, j = 0; i < n;) {
        if (text[i] == pattern[j]) {
            i++;
            j++;
            if (j == m) {
                matches.push_back(i - j);
                j = lps[j - 1];  // keep going, overlapping matches are allowed
            }
        } else if (j > 0) {
            j = lps[j - 1];
        } else {
            i++;
        }
    }
    return matches;
}

int main() {
    string text = "ABABDABACDABABCABABABAB";
    string pattern = "ABABCABAB";

    vector<int> matches = kmpSearch(text, pattern);
    if (matches.empty())
        cout << "Pattern not found\n";
    for (int idx : matches)
        cout << "Pattern found at index " << idx << "\n";
    return 0;
}
