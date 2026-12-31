// Kadane's algorithm - maximum sum of a contiguous subarray, in one pass.
// At each position we ask: is it better to extend the running subarray,
// or cut our losses and restart fresh from here? A negative running sum
// can never help a future subarray, so the moment it drags us down more
// than starting over would, we drop it. O(n), O(1) extra space.
#include <algorithm>
#include <iostream>
#include <vector>
using namespace std;

int kadane(vector<int> &arr) {
    if (arr.empty())
        return 0;

    int maxSum = arr[0];
    int currSum = arr[0];

    for (size_t i = 1; i < arr.size(); i++) {
        // either keep building on what we have, or start over at arr[i]
        currSum = max(arr[i], currSum + arr[i]);
        maxSum = max(maxSum, currSum);
    }

    return maxSum;
}

int main() {
    vector<int> arr = {-2, 1, -3, 4, -1, 2, 1, -5, 4};

    cout << "Maximum subarray sum: " << kadane(arr) << endl;
    return 0;
}
