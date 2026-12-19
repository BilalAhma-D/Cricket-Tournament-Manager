#ifndef STACK_H
#define STACK_H

#include <iostream>
using namespace std;

// Array based stack, built from scratch (STL stack is banned).
// We only ever use this for undo-last-ball, so it doesn't need to be huge,
// but it resizes itself anyway in case a long innings is played.
template <typename T>
class Stack {
private:
    T* data;
    int capacity;
    int topIndex; // index of the top element, -1 means empty

    void resize() {
        int newCapacity = capacity * 2;
        T* newData = new T[newCapacity];
        for (int i = 0; i <= topIndex; i++) newData[i] = data[i];
        delete[] data;
        data = newData;
        capacity = newCapacity;
    }

public:
    Stack(int initialCapacity = 16) {
        capacity = initialCapacity;
        data = new T[capacity];
        topIndex = -1;
    }

    ~Stack() {
        delete[] data;
    }

    void push(const T& value) {
        if (topIndex + 1 == capacity) resize();
        data[++topIndex] = value;
    }

    // returns true if something was popped, false if the stack was empty
    bool pop(T& out) {
        if (isEmpty()) return false;
        out = data[topIndex--];
        return true;
    }

    bool peek(T& out) const {
        if (isEmpty()) return false;
        out = data[topIndex];
        return true;
    }

    bool isEmpty() const {
        return topIndex == -1;
    }

    int size() const {
        return topIndex + 1;
    }
};

#endif
