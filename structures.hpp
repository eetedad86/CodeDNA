#pragma once
#include <cstddef>
#include <string>
#include <stdexcept>

using Index = std::size_t;
using std::string;

// Fixed-size raw array with automatic cleanup. No growth or implicit copying.
template<class T>
class Array {
    T* data;
public:
    explicit Array(Index n) : data(new T[n]()) {}
    ~Array() { delete[] data; }
    Array(const Array&) = delete;
    Array& operator=(const Array&) = delete;
    T& operator[](Index i) { return data[i]; }
    const T& operator[](Index i) const { return data[i]; }
};

class HashMap {
    struct Node {
        string key;
        Index value;
        Node* next;
    };
    Index capacity, count = 0;
    Array<Node*> heads;

    Index hash(const string& key) const {
        Index h = 0;
        for (unsigned char c : key) h = (h * 131 + c) % capacity;
        return h;
    }
public:
    explicit HashMap(Index buckets) : capacity(buckets ? buckets : 1), heads(capacity) {}
    ~HashMap() {
        for (Index i = 0; i < capacity; ++i) {
            while (heads[i]) {
                Node* old = heads[i];
                heads[i] = old->next;
                delete old;
            }
        }
    }
    bool put(const string& key, Index value) {
        Node*& first = heads[hash(key)];
        for (Node* p = first; p; p = p->next) {
            if (p->key == key) {
                p->value = value;
                return false;
            }
        }
        first = new Node{key, value, first};
        ++count;
        return true;
    }
    bool find(const string& key, Index& value) const {
        for (const Node* p = heads[hash(key)]; p; p = p->next) {
            if (p->key == key) {
                value = p->value;
                return true;
            }
        }
        return false;
    }
    Index size() const { return count; }
    template<class Visitor>
    void visitKeys(Visitor visit) const {
        for (Index i = 0; i < capacity; ++i)
            for (const Node* p = heads[i]; p; p = p->next) visit(p->key);
    }
};

class HashSet {
    HashMap keys;
public:
    explicit HashSet(Index buckets) : keys(buckets) {}
    void add(const string& key) { keys.put(key, 1); }
    bool contains(const string& key) const {
        Index ignored;
        return keys.find(key, ignored);
    }
    Index size() const { return keys.size(); }
    Index common(const HashSet& other) const {
        Index matches = 0;
        keys.visitKeys([&](const string& key) {
            if (other.contains(key)) ++matches;
        });
        return matches;
    }
};

class Queue {
    struct Node { Index vertex; Node* next; };
    Node* front = nullptr;
    Node* back = nullptr;
public:
    Queue() = default;
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    ~Queue() { while (!empty()) pop(); }
    bool empty() const { return !front; }
    void push(Index vertex) {
        Node* node = new Node{vertex, nullptr};
        if (back) back->next = node;
        else front = node;
        back = node;
    }
    Index pop() {
        if (empty()) throw std::logic_error("empty queue");
        Node* old = front;
        Index result = old->vertex;
        front = old->next;
        if (!front) back = nullptr;
        delete old;
        return result;
    }
};

struct PairScore {
    Index a, b;
    double score;
};

class MaxHeap {
    Array<PairScore> items;
    Index limit, used = 0;
    static bool higher(PairScore x, PairScore y) {
        if (x.score != y.score) return x.score > y.score;
        if (x.a != y.a) return x.a < y.a;
        return x.b < y.b;
    }
public:
    explicit MaxHeap(Index n) : items(n), limit(n) {}
    bool empty() const { return used == 0; }
    void insert(PairScore x) {
        if (used == limit) throw std::logic_error("full heap");
        Index i = used++;
        while (i && higher(x, items[(i-1)/2])) {
            items[i] = items[(i-1)/2];
            i = (i-1)/2;
        }
        items[i] = x;
    }
    PairScore extractMax() {
        if (empty()) throw std::logic_error("empty heap");
        PairScore result = items[0], last = items[--used];
        Index i = 0;
        while (2*i + 1 < used) {
            Index child = 2*i + 1;
            if (child+1 < used && higher(items[child+1], items[child])) ++child;
            if (!higher(items[child], last)) break;
            items[i] = items[child];
            i = child;
        }
        items[i] = last;
        return result;
    }
};
