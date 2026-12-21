// Priority queue backed by a plain unsorted vector. That makes insert
// free - O(1) since we just append - but peeking/extracting the max has
// to scan everything, so it's O(n). Fine for small queues or infrequent
// extracts; a binary heap (see HeapPriorityQueue) beats this once you're
// doing extracts often, trading O(1) insert for O(log n) on both ends.
#include <iostream>
#include <vector>
using namespace std;

class PriorityQueue
{
private:
    vector<int> arr;

public:
    bool isEmpty() { return arr.empty(); }

    void insert(int value) { arr.push_back(value); }

    int peekMax()
    {
        if (isEmpty())
        {
            cout << "Queue is empty\n";
            return -1;
        }
        // linear scan for the max since nothing here is kept sorted
        int maxIndex = 0;
        for (size_t i = 1; i < arr.size(); i++)
            if (arr[i] > arr[maxIndex])
                maxIndex = i;
        return arr[maxIndex];
    }

    int extractMax()
    {
        if (isEmpty())
        {
            cout << "Queue is empty\n";
            return -1;
        }
        int maxIndex = 0;
        for (size_t i = 1; i < arr.size(); i++)
            if (arr[i] > arr[maxIndex])
                maxIndex = i;

        int maxValue = arr[maxIndex];
        arr.erase(arr.begin() + maxIndex); // O(n) shift to close the gap
        return maxValue;
    }

    void display()
    {
        if (isEmpty())
        {
            cout << "Queue is empty\n";
            return;
        }
        for (int value : arr)
            cout << value << " ";
        cout << endl;
    }
};
