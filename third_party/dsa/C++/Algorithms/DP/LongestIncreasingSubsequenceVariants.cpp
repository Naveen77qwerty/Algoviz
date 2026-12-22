// Longest Increasing Subsequence - other ways to solve it (the existing
// LongestIncreasingSubsequence.cpp is the O(n^2) bottom-up table).
//   top-down      : memo[i] = LIS length that ENDS at index i, found by
//                   recursing on every earlier smaller element. O(n^2).
//   patience sort : keep tails[k] = smallest possible last value of an
//                   increasing subsequence of length k+1. tails stays
//                   sorted, so each element is placed with a binary
//                   search. O(n log n).
#include <algorithm>
#include <iostream>
#include <vector>
using namespace std;

/**
 * Length of the longest increasing subsequence that ends exactly at index i
 * (memoised).
 *
 * @param arr input sequence
 * @param i index the subsequence must end at
 * @param memo memo[i], -1 if not computed yet
 * @return LIS length ending at arr[i]
 */
int endingAt(const vector<int> &arr, int i, vector<int> &memo) {
    if (memo[i] != -1)
        return memo[i];
    int best = 1;  // the element alone
    for (int j = 0; j < i; j++)
        if (arr[j] < arr[i])
            best = max(best, endingAt(arr, j, memo) + 1);
    return memo[i] = best;
}

/**
 * LIS length via memoised recursion: best of endingAt(i) over all i. Time
 * O(n^2).
 *
 * @param arr input sequence
 * @return length of the longest strictly increasing subsequence
 */
int topDown(const vector<int> &arr) {
    vector<int> memo(arr.size(), -1);
    int best = 0;
    for (int i = 0; i < (int)arr.size(); i++)
        best = max(best, endingAt(arr, i, memo));
    return best;
}

/**
 * LIS length with the patience-sorting technique and binary search. Time O(n
 * log n), space O(n).
 *
 * @param arr input sequence
 * @return length of the longest strictly increasing subsequence
 */
int patience(const vector<int> &arr) {
    vector<int> tails;
    for (int x : arr) {
        // first tail >= x: replace it (or extend if none)
        auto it = lower_bound(tails.begin(), tails.end(), x);
        if (it == tails.end())
            tails.push_back(x);
        else
            *it = x;
    }
    return tails.size();
}

int main() {
    vector<int> arr = {10, 9, 2, 5, 3, 7, 101, 18};

    cout << "Top-down LIS length:  " << topDown(arr) << "\n";
    cout << "Patience LIS length:  " << patience(arr) << "\n";
    return 0;
}
