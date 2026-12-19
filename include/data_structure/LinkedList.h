#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include <iostream>
using namespace std;

// Simple singly linked list, built from scratch (no STL list).
// Used for storing match history per team - we just need to keep
// adding records to the front and print them later, nothing fancy.
template <typename T>
class LinkedList {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& value) : data(value), next(nullptr) {}
    };

    Node* head;
    int count;

public:
    LinkedList() : head(nullptr), count(0) {}

    // Rule of three - we own raw pointers so we need our own copy logic
    LinkedList(const LinkedList& other) : head(nullptr), count(0) {
        copyFrom(other);
    }

    LinkedList& operator=(const LinkedList& other) {
        if (this != &other) {
            clear();
            copyFrom(other);
        }
        return *this;
    }

    ~LinkedList() {
        clear();
    }

    void insertFront(const T& value) {
        Node* node = new Node(value);
        node->next = head;
        head = node;
        count++;
    }

    // most of the time we want newest record first for match history,
    // but sometimes it's nicer to append at the end (keeps chronological order)
    void insertEnd(const T& value) {
        Node* node = new Node(value);
        if (head == nullptr) {
            head = node;
        } else {
            Node* temp = head;
            while (temp->next != nullptr) temp = temp->next;
            temp->next = node;
        }
        count++;
    }

    bool isEmpty() const {
        return head == nullptr;
    }

    int size() const {
        return count;
    }

    void clear() {
        Node* temp = head;
        while (temp != nullptr) {
            Node* toDelete = temp;
            temp = temp->next;
            delete toDelete;
        }
        head = nullptr;
        count = 0;
    }

    // calls the given function on every element, front to back
    template <typename Func>
    void forEach(Func f) const {
        Node* temp = head;
        while (temp != nullptr) {
            f(temp->data);
            temp = temp->next;
        }
    }

private:
    void copyFrom(const LinkedList& other) {
        // copy in order so the copy looks the same as the original
        Node* temp = other.head;
        Node* lastNew = nullptr;
        while (temp != nullptr) {
            Node* node = new Node(temp->data);
            if (head == nullptr) {
                head = node;
            } else {
                lastNew->next = node;
            }
            lastNew = node;
            temp = temp->next;
        }
        count = other.count;
    }
};

#endif
