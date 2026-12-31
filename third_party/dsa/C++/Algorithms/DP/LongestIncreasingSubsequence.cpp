// Longest Increasing Subsequence, O(n^2) DP version (there's an
// O(n log n) approach using patience sorting, but this is the simpler
// one to follow). dp[i] = length of the longest increasing subsequence
// that ends exactly at index i.
#include <algorithm>
#include <iostream>
#include <vector>
using namespace std;

int longestIncreasingSubsequence(vector<int> &arr) {
    int n = arr.size();
    if (n == 0)
        return 0;

    vector<int> dp(n, 1);  // every element is a subsequence of length 1 on its own
    int maxLen = 1;

    for (int i = 1; i < n; i++) {
        // check every earlier element that could precede arr[i] in an
        // increasing run, and take whichever gives the longest chain
        for (int j = 0; j < i; j++) {
            if (arr[j] < arr[i])
                dp[i] = max(dp[i], dp[j] + 1);
        }
        maxLen = max(maxLen, dp[i]);
    }

    return maxLen;
}

int main() {
    vector<int> arr = {10, 9, 2, 5, 3, 7, 101, 18};

    cout << "Length of LIS: " << longestIncreasingSubsequence(arr) << endl;
    return 0;
}
