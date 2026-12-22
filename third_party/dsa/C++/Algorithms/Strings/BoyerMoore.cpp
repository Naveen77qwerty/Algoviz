// Boyer-Moore string matching.
// Compare the pattern against the text right to left. On a mismatch, two
// heuristics each propose how far to slide the pattern and we take the
// larger:
//   bad character  - slide so the mismatched text char lines up with its
//                    last occurrence in the pattern (or skip past it).
//   good suffix    - slide so the already-matched suffix lines up with
//                    another occurrence of itself in the pattern.
// Often sub-linear in practice (skips text); worst case O(n*m) in theory.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

const int ALPHABET = 256;

/**
 * Builds the bad-character table: last position of every byte value in the
 * pattern.
 * last[c] = index of the last occurrence of c in the pattern, or -1
 *
 * @param pattern pattern being searched for
 */
vector<int> buildBadChar(const string &pattern) {
    vector<int> last(ALPHABET, -1);
    for (int i = 0; i < (int)pattern.size(); i++)
        last[(unsigned char)pattern[i]] = i;
    return last;
}

/**
 * Builds the good-suffix shift table with the border (failure) technique.
 * Time O(m).
 * shift[j] = how far to slide when the mismatch happens just before the
 * matched suffix starting at j. border[j] = start of the widest border of the
 * suffix starting at j.
 *
 * @param pattern pattern being searched for
 * @return the shift table (shift[j] = slide distance after a mismatch just before position j)
 */
vector<int> buildGoodSuffix(const string &pattern) {
    int m = pattern.size();
    vector<int> shift(m + 1, 0), border(m + 1, 0);

    // case 1: the matched suffix occurs elsewhere in the pattern
    int i = m, j = m + 1;
    border[i] = j;
    while (i > 0) {
        while (j <= m && pattern[i - 1] != pattern[j - 1]) {
            if (shift[j] == 0)
                shift[j] = j - i;
            j = border[j];
        }
        i--;
        j--;
        border[i] = j;
    }

    // case 2: only a prefix of the pattern matches part of the suffix
    j = border[0];
    for (i = 0; i <= m; i++) {
        if (shift[i] == 0)
            shift[i] = j;
        if (i == j)
            j = border[j];
    }
    return shift;
}

/**
 * Finds every occurrence of pattern in text. Best case about O(n / m), worst
 * case O(n * m).
 *
 * @param text text to search in
 * @param pattern pattern to find
 * @return start index of every match, in increasing order
 */
vector<int> boyerMoore(const string &text, const string &pattern) {
    vector<int> matches;
    int n = text.size(), m = pattern.size();
    if (m == 0 || m > n)
        return matches;

    vector<int> last = buildBadChar(pattern);
    vector<int> shift = buildGoodSuffix(pattern);

    int s = 0;  // current alignment of pattern against text
    while (s <= n - m) {
        int j = m - 1;
        while (j >= 0 && pattern[j] == text[s + j])
            j--;

        if (j < 0) {
            matches.push_back(s);
            s += shift[0];
        } else {
            int badChar = j - last[(unsigned char)text[s + j]];
            s += max(badChar, shift[j + 1]);
        }
    }
    return matches;
}

int main() {
    string text = "ABAAABCDABAAABAAABAB";
    string pattern = "ABAAAB";

    vector<int> matches = boyerMoore(text, pattern);
    if (matches.empty())
        cout << "Pattern not found\n";
    for (int idx : matches)
        cout << "Pattern found at index " << idx << "\n";
    return 0;
}
