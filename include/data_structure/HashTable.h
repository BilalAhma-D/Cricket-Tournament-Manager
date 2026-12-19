#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <iostream>
#include <cstring>
using namespace std;

// Hash table with separate chaining, written from scratch (unordered_map banned).
// Key is a string (player name), value is templated. We use this for
// "search player by name" while the AVL tree handles search by id.
template <typename ValueT>
class HashTable {
private:
    struct Entry {
        string key;
        ValueT value;
        Entry* next;
        Entry(const string& k, const ValueT& v) : key(k), value(v), next(nullptr) {}
    };

    Entry** buckets;
    int bucketCount;
    int entryCount;

    // simple polynomial rolling hash (djb2-ish), good enough spread for names
    unsigned long hashString(const string& s) const {
        unsigned long hash = 5381;
        for (char c : s) {
            hash = ((hash << 5) + hash) + (unsigned char)c; // hash*33 + c
        }
        return hash;
    }

    int bucketIndex(const string& key) const {
        return (int)(hashString(key) % bucketCount);
    }

    void rehash() {
        int oldCount = bucketCount;
        Entry** oldBuckets = buckets;

        bucketCount = bucketCount * 2;
        buckets = new Entry*[bucketCount];
        for (int i = 0; i < bucketCount; i++) buckets[i] = nullptr;

        // reinsert everything into the bigger table
        for (int i = 0; i < oldCount; i++) {
            Entry* e = oldBuckets[i];
            while (e != nullptr) {
                Entry* nextEntry = e->next;
                int idx = bucketIndex(e->key);
                e->next = buckets[idx];
                buckets[idx] = e;
                e = nextEntry;
            }
        }
        delete[] oldBuckets;
    }

public:
    HashTable(int initialBuckets = 101) {
        bucketCount = initialBuckets;
        buckets = new Entry*[bucketCount];
        for (int i = 0; i < bucketCount; i++) buckets[i] = nullptr;
        entryCount = 0;
    }

    ~HashTable() {
        clear();
        delete[] buckets;
    }

    // not allowing copies for now, we don't need to copy this anywhere in the project
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    void insert(const string& key, const ValueT& value) {
        // load factor above 1.5 is when we grow - keeps chains short
        if (entryCount > bucketCount * 3 / 2) rehash();

        int idx = bucketIndex(key);
        Entry* e = buckets[idx];
        while (e != nullptr) {
            if (e->key == key) {
                e->value = value; // key already exists, just update it
                return;
            }
            e = e->next;
        }

        Entry* newEntry = new Entry(key, value);
        newEntry->next = buckets[idx];
        buckets[idx] = newEntry;
        entryCount++;
    }

    ValueT* search(const string& key) {
        int idx = bucketIndex(key);
        Entry* e = buckets[idx];
        while (e != nullptr) {
            if (e->key == key) return &(e->value);
            e = e->next;
        }
        return nullptr;
    }

    bool remove(const string& key) {
        int idx = bucketIndex(key);
        Entry* e = buckets[idx];
        Entry* prev = nullptr;

        while (e != nullptr) {
            if (e->key == key) {
                if (prev == nullptr) {
                    buckets[idx] = e->next;
                } else {
                    prev->next = e->next;
                }
                delete e;
                entryCount--;
                return true;
            }
            prev = e;
            e = e->next;
        }
        return false;
    }

    bool contains(const string& key) {
        return search(key) != nullptr;
    }

    int size() const {
        return entryCount;
    }

    void clear() {
        for (int i = 0; i < bucketCount; i++) {
            Entry* e = buckets[i];
            while (e != nullptr) {
                Entry* toDelete = e;
                e = e->next;
                delete toDelete;
            }
            buckets[i] = nullptr;
        }
        entryCount = 0;
    }

    // for collecting every value matching a name (useful since two players
    // could technically share a name - we store them chained under the same key
    // by letting the caller handle duplicates with their own value type if needed)
    template <typename Func>
    void forEach(Func f) const {
        for (int i = 0; i < bucketCount; i++) {
            Entry* e = buckets[i];
            while (e != nullptr) {
                f(e->key, e->value);
                e = e->next;
            }
        }
    }
};

#endif
