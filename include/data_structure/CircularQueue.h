#ifndef CIRCULAR_QUEUE_H
#define CIRCULAR_QUEUE_H

#include <iostream>
using namespace std;

// Fixed size circular queue, array based, built from scratch.
// We use this for round-robin fixture generation: load all the teams in,
// then keep rotating - the team at front moves to the back and we pair it
// with whoever is now at the front, round after round.
template <typename T>
class CircularQueue {
private:
    T* data;
    int capacity;
    int frontIndex;
    int rearIndex;
    int count;

public:
    CircularQueue(int cap) {
        capacity = cap;
        data = new T[capacity];
        frontIndex = 0;
        rearIndex = -1;
        count = 0;
    }

    ~CircularQueue() {
        delete[] data;
    }

    bool isFull() const {
        return count == capacity;
    }

    bool isEmpty() const {
        return count == 0;
    }

    int size() const {
        return count;
    }

    bool enqueue(const T& value) {
        if (isFull()) return false;
        rearIndex = (rearIndex + 1) % capacity;
        data[rearIndex] = value;
        count++;
        return true;
    }

    bool dequeue(T& out) {
        if (isEmpty()) return false;
        out = data[frontIndex];
        frontIndex = (frontIndex + 1) % capacity;
        count--;
        return true;
    }

    bool front(T& out) const {
        if (isEmpty()) return false;
        out = data[frontIndex];
        return true;
    }

    // moves the current front element to the back of the queue.
    // this is the core operation the round robin rotation needs -
    // everyone stays in the queue, they just rotate position.
    bool rotate() {
        T temp;
        if (!dequeue(temp)) return false;
        enqueue(temp);
        return true;
    }

    // lets us look at the i-th element without removing anything
    // (0 = current front). used when printing the queue order.
    T at(int i) const {
        int idx = (frontIndex + i) % capacity;
        return data[idx];
    }
};

#endif
