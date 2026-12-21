// Bucket sort - only makes sense for input you know is spread roughly
// uniformly over a range (here [0, 1)). Scatter the values into "size"
// buckets by which slice of the range they fall in, sort each bucket
// with something simple, then concatenate. Average case O(n + k) when
// the distribution cooperates, degrades to O(n^2) if everything lands
// in one bucket.
#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

void print(vector<float>& arr) {
    for (float x : arr)
        cout << x << " ";
    cout << endl;
}

void bucket_sort(vector<float>& arr) {
    int size = arr.size();
    vector<vector<float>> buckets(size);

    // multiplying by size maps a [0,1) value onto a bucket index in
    // [0, size) - values right at 1.0 would overflow past the last
    // bucket, hence the clamp below
    for (int i = 0; i < size; i++) {
        int index = (int)(arr[i] * size);
        if (index >= size)
            index = size - 1;
        buckets[index].push_back(arr[i]);
    }

    // buckets are already in range order, so sorting each one internally
    // and writing them out in order gives a fully sorted array
    int k = 0;
    for (int i = 0; i < size; i++) {
        sort(buckets[i].begin(), buckets[i].end());
        for (float x : buckets[i])
            arr[k++] = x;
    }
}

int main() {
    vector<float> arr = {0.897, 0.565, 0.656, 0.1234, 0.665, 0.3434};

    bucket_sort(arr);
    print(arr);
    return 0;
}
