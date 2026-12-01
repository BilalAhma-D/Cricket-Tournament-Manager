#ifndef AVL_TREE_H
#define AVL_TREE_H

#include <iostream>
using namespace std;

// Self balancing BST (AVL), written from scratch - no STL map/set allowed.
// We use this to store players keyed by their player ID, so lookup by id
// stays O(log n) even with 1000+ players and insertion order doesn't matter.
//
// Key is assumed to be an int (player id). Value is whatever we are storing
// (a Player object, or really anything, since it's templated).
template <typename ValueT>
class AVLTree {
private:
    struct Node {
        int key;
        ValueT value;
        Node* left;
        Node* right;
        int height;

        Node(int k, const ValueT& v)
            : key(k), value(v), left(nullptr), right(nullptr), height(1) {}
    };

    Node* root;
    int nodeCount;

    int height(Node* n) const {
        return n == nullptr ? 0 : n->height;
    }

    int balanceFactor(Node* n) const {
        return n == nullptr ? 0 : height(n->left) - height(n->right);
    }

    void updateHeight(Node* n) {
        int lh = height(n->left);
        int rh = height(n->right);
        n->height = 1 + (lh > rh ? lh : rh);
    }

    // standard right rotation, used when the tree is left heavy
    Node* rotateRight(Node* y) {
        Node* x = y->left;
        Node* t2 = x->right;

        x->right = y;
        y->left = t2;

        updateHeight(y);
        updateHeight(x);

        return x; // new subtree root
    }

    // standard left rotation, used when the tree is right heavy
    Node* rotateLeft(Node* x) {
        Node* y = x->right;
        Node* t2 = y->left;

        y->left = x;
        x->right = t2;

        updateHeight(x);
        updateHeight(y);

        return y;
    }

    Node* insert(Node* node, int key, const ValueT& value, bool& inserted) {
        if (node == nullptr) {
            inserted = true;
            nodeCount++;
            return new Node(key, value);
        }

        if (key < node->key) {
            node->left = insert(node->left, key, value, inserted);
        } else if (key > node->key) {
            node->right = insert(node->right, key, value, inserted);
        } else {
            // duplicate id - we just update the value instead of inserting again,
            // since player IDs are supposed to be unique
            node->value = value;
            inserted = false;
            return node;
        }

        updateHeight(node);
        return rebalance(node);
    }

    Node* rebalance(Node* node) {
        int bf = balanceFactor(node);

        // left heavy
        if (bf > 1) {
            if (balanceFactor(node->left) < 0) {
                node->left = rotateLeft(node->left); // left-right case
            }
            return rotateRight(node); // left-left case
        }

        // right heavy
        if (bf < -1) {
            if (balanceFactor(node->right) > 0) {
                node->right = rotateRight(node->right); // right-left case
            }
            return rotateLeft(node); // right-right case
        }

        return node;
    }

    Node* findMin(Node* node) const {
        while (node->left != nullptr) node = node->left;
        return node;
    }

    Node* remove(Node* node, int key, bool& removed) {
        if (node == nullptr) {
            removed = false;
            return nullptr;
        }

        if (key < node->key) {
            node->left = remove(node->left, key, removed);
        } else if (key > node->key) {
            node->right = remove(node->right, key, removed);
        } else {
            // found the node to delete
            removed = true;
            if (node->left == nullptr || node->right == nullptr) {
                Node* child = (node->left != nullptr) ? node->left : node->right;
                delete node;
                nodeCount--;
                return child; // could be nullptr if it was a leaf
            } else {
                // two children - replace with inorder successor (smallest in right subtree)
                Node* successor = findMin(node->right);
                node->key = successor->key;
                node->value = successor->value;
                bool dummy;
                node->right = remove(node->right, successor->key, dummy);
            }
        }

        if (node == nullptr) return nullptr;

        updateHeight(node);
        return rebalance(node);
    }

    Node* find(Node* node, int key) const {
        if (node == nullptr) return nullptr;
        if (key == node->key) return node;
        if (key < node->key) return find(node->left, key);
        return find(node->right, key);
    }

    void destroy(Node* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    template <typename Func>
    void inorder(Node* node, Func f) const {
        if (node == nullptr) return;
        inorder(node->left, f);
        f(node->value);
        inorder(node->right, f);
    }

    Node* copyTree(Node* node) {
        if (node == nullptr) return nullptr;
        Node* newNode = new Node(node->key, node->value);
        newNode->height = node->height;
        newNode->left = copyTree(node->left);
        newNode->right = copyTree(node->right);
        return newNode;
    }

public:
    AVLTree() : root(nullptr), nodeCount(0) {}

    AVLTree(const AVLTree& other) : root(nullptr), nodeCount(other.nodeCount) {
        root = copyTree(other.root);
    }

    AVLTree& operator=(const AVLTree& other) {
        if (this != &other) {
            destroy(root);
            root = copyTree(other.root);
            nodeCount = other.nodeCount;
        }
        return *this;
    }

    ~AVLTree() {
        destroy(root);
    }

    // returns true if this was a brand new key, false if it overwrote an existing one
    bool insert(int key, const ValueT& value) {
        bool inserted = false;
        root = insert(root, key, value, inserted);
        return inserted;
    }

    bool remove(int key) {
        bool removed = false;
        root = remove(root, key, removed);
        return removed;
    }

    // returns a pointer to the stored value, or nullptr if the key isn't found.
    // caller should not delete this pointer - it's owned by the tree.
    ValueT* search(int key) {
        Node* n = find(root, key);
        return n == nullptr ? nullptr : &(n->value);
    }

    bool contains(int key) const {
        return find(root, key) != nullptr;
    }

    int size() const {
        return nodeCount;
    }

    bool isEmpty() const {
        return root == nullptr;
    }

    // visits every value in ascending key order, calling f(value) on each.
    // handy for printing all players sorted by id, or building the leaderboard.
    template <typename Func>
    void inorderTraverse(Func f) const {
        inorder(root, f);
    }

    int treeHeight() const {
        return height(root);
    }
};

#endif
