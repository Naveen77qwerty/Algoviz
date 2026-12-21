// Binary max-heap stored flat in a vector - no pointers needed since
// for any index i, children live at 2i+1/2i+2 and the parent at
// (i-1)/2. Guarantees O(log n) insert and extract-max regardless of
// input order, which is what the BST version above can't promise.
#include <iostream>
#include <vector>
using namespace std;

class PriorityQueue
{
private:
    vector<int> heap;

    // new element goes on the end, then bubbles up while it's bigger
    // than its parent - fixes the one spot that could violate the heap property
    void heapifyUp(int index)
    {
        while (index > 0)
        {
            int parent = (index - 1) / 2;
            if (heap[index] <= heap[parent])
                break;
            swap(heap[index], heap[parent]);
            index = parent;
        }
    }

    // pushes a node down by repeatedly swapping with its larger child
    // until both children are smaller or it hits a leaf
    void heapifyDown(int index)
    {
        int size = heap.size();
        while (true)
        {
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            int largest = index;

            if (left < size && heap[left] > heap[largest])
                largest = left;
            if (right < size && heap[right] > heap[largest])
                largest = right;

            if (largest == index)
                break;

            swap(heap[index], heap[largest]);
            index = largest;
        }
    }

public:
    bool isEmpty() { return heap.empty(); }

    void insert(int value)
    {
        heap.push_back(value);
        heapifyUp(heap.size() - 1);
    }

    int peekMax()
    {
        if (isEmpty())
        {
            cout << "Queue is empty\n";
            return -1;
        }
        return heap[0];
    }

    int extractMax()
    {
        if (isEmpty())
        {
            cout << "Queue is empty\n";
            return -1;
        }
        int maxValue = heap[0];
        // move the last element to the root and sink it back into place -
        // way cheaper than shifting the whole array to close the gap
        heap[0] = heap.back();
        heap.pop_back();
        if (!heap.empty())
            heapifyDown(0);
        return maxValue;
    }

    void display()
    {
        if (isEmpty())
        {
            cout << "Queue is empty\n";
            return;
        }
        for (int value : heap)
            cout << value << " ";
        cout << endl;
    }
};
