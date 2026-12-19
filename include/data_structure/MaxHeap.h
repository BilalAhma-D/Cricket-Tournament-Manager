#ifndef MAX_HEAP_H
#define MAX_HEAP_H

#include <iostream>
using namespace std;

// Array based binary max-heap, built from scratch (priority_queue is banned).
// We use this for leaderboards: top run scorers and top wicket takers.
// The "key" we compare on is whatever KeyFunc(item) returns - so the same
// heap class works for runs or wickets, we just pass a different key function.
template <typename T, typename KeyFunc>
class MaxHeap {
private:
    T* data;
    int capacity;
    int count;
    KeyFunc getKey; // function/lambda that pulls the comparison value out of T

    int parent(int i) const { return (i - 1) / 2; }
    int leftChild(int i) const { return 2 * i + 1; }
    int rightChild(int i) const { return 2 * i + 2; }

    void resize() {
        int newCapacity = capacity * 2;
        T* newData = new T[newCapacity];
        for (int i = 0; i < count; i++) newData[i] = data[i];
        delete[] data;
        data = newData;
        capacity = newCapacity;
    }

    void swap(int i, int j) {
        T temp = data[i];
        data[i] = data[j];
        data[j] = temp;
    }

    // moves element at index i up until heap property is restored
    void bubbleUp(int i) {
        while (i > 0 && getKey(data[parent(i)]) < getKey(data[i])) {
            swap(i, parent(i));
            i = parent(i);
        }
    }

    // moves element at index i down until heap property is restored
    void bubbleDown(int i) {
        int largest = i;
        int left = leftChild(i);
        int right = rightChild(i);

        if (left < count && getKey(data[left]) > getKey(data[largest])) largest = left;
        if (right < count && getKey(data[right]) > getKey(data[largest])) largest = right;

        if (largest != i) {
            swap(i, largest);
            bubbleDown(largest);
        }
    }

public:
    MaxHeap(KeyFunc keyFunc, int initialCapacity = 16)
        : capacity(initialCapacity), count(0), getKey(keyFunc) {
        data = new T[capacity];
    }

    ~MaxHeap() {
        delete[] data;
    }

    void push(const T& value) {
        if (count == capacity) resize();
        data[count] = value;
        bubbleUp(count);
        count++;
    }

    // removes and returns the max element
    bool pop(T& out) {
        if (isEmpty()) return false;
        out = data[0];
        data[0] = data[count - 1];
        count--;
        if (count > 0) bubbleDown(0);
        return true;
    }

    bool peek(T& out) const {
        if (isEmpty()) return false;
        out = data[0];
        return true;
    }

    bool isEmpty() const { return count == 0; }
    int size() const { return count; }

    // Grabs the top n without destroying the heap - used for printing a
    // leaderboard while still keeping all the original stats around.
    // We just copy into a scratch heap and pop from that instead.
    void topN(int n, T* outArray, int& outCount) const {
        MaxHeap<T, KeyFunc> scratch(getKey, count > 0 ? count : 1);
        for (int i = 0; i < count; i++) scratch.push(data[i]);

        outCount = 0;
        T temp;
        while (outCount < n && scratch.pop(temp)) {
            outArray[outCount] = temp;
            outCount++;
        }
    }
};

#endif
