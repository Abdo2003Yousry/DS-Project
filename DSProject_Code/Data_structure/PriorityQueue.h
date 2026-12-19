#pragma once
#include "Node.h"

template <typename T>
class PriorityQueue
{
private:
    struct Entry { T item; double priority; Entry() : priority(0) {} };
    Node<Entry>* head;                

public:
    PriorityQueue() : head(nullptr) {}
    ~PriorityQueue() { T dummy; while (extractMax(dummy)) {} }

    bool isEmpty() const { return head == nullptr; }

    bool insert(const T& newItem, double priority)
    {
        Entry e; 
        e.item = newItem;
        e.priority = priority;
        Node<Entry>* n = new Node<Entry>(e);

        if (head == nullptr || priority > head->getItem().priority)
        {
            n->setNext(head);
            head = n;
            return true;
        }
        Node<Entry>* prev = head;
        while (prev->getNext() != nullptr &&prev->getNext()->getItem().priority >= priority)
               prev = prev->getNext();
        n->setNext(prev->getNext());
        prev->setNext(n);
        return true;
    }

    bool extractMax(T& maxItem)
    {
        if (head == nullptr) return false;
        Node<Entry>* temp = head;
        maxItem = head->getItem().item;
        head = head->getNext();
        delete temp;
        return true;
    }
};