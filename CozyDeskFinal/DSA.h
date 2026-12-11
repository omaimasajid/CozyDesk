#pragma once
#include <QStringList>

//stack for notes
template <typename T>
class Stack {
    struct Node { T data; Node* next; };
    Node* topNode = NULL;
    int count = 0;
public:
    Stack() = default;
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;
    ~Stack() { clear(); }

    void push(const T& v) { 
        topNode = new Node{ v, topNode }; 
        ++count; 
    }
    T pop() {
        Node* n = topNode;
        T v = n->data;
        topNode = n->next;
        delete n;
        --count;
        return v;
    }
    const T& top() const {
        return topNode->data;
    }
    bool isEmpty() const { 
        return topNode == NULL;
    }
    int size() const {
        return count;
    }
    void clear() { 
        while (!isEmpty())
            pop();
    }
};

//queue for music player
template <typename T>
class Queue {
    struct Node { 
        T data; 
        Node* next;
    };
    Node* front = NULL;
    Node* rear = NULL;
    int count = 0;
public:
    Queue() = default;
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    ~Queue() {
        clear();
    }

    void enqueue(const T& v) {
        Node* n = new Node{ v, NULL };
        if (rear) 
            rear->next = n;
        else 
            front = n;
        rear = n;
        ++count;
    }
    T dequeue() {
        Node* n = front;
        T v = n->data;
        front = n->next;
        if (!front) rear = NULL;
        delete n;
        --count;
        return v;
    }
    bool isEmpty() const { 
        return front == NULL; }
    int size() const {
        return count;
    }
    void clear() { 
        while (!isEmpty()) 
            dequeue();
    }
};

//sorting for qstring list
inline void mergeSort(QStringList& a, int l, int r) {
    if (l >= r)
        return;
    int m = (l + r) / 2;
    mergeSort(a, l, m);
    mergeSort(a, m + 1, r);

    QStringList tmp;
    int i = l, j = m + 1;
    while (i <= m && j <= r) {
        tmp << (a[i].toLower() <= a[j].toLower() ? a[i++] : a[j++]);
    }
    while (i <= m)
        tmp << a[i++];
    while (j <= r)
        tmp << a[j++];
    for (int k = 0; k < tmp.size(); ++k)
        a[l + k] = tmp[k];
}