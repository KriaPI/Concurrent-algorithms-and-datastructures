#pragma once

#include "set.hpp"
#include "std_set.hpp"

#include <climits>
#include <mutex>

// A03: Copy your `FineSet` implementation from Lab 01 into this file and
// remove all references to the monitor. We want to benchmark the data
// structure and monitoring the performed operation would influence the
// results. 

struct FineSetNode {
    // A04: You can add or remove fields as needed.
    int value;
    FineSetNode* next;
    std::mutex mutex;
};


/// A set implementation using a linked list with fine grained locking.
class FineSet: public Set {
private:
    // A04: You can add or remove fields as needed. Just having the `head`
    // pointer should be sufficient for task 4
    FineSetNode* head;
    FineSetNode* tail;

    /// Find the node whose value is larger than element and the node before it.
    /// @return A pair containing the nodes (previous, current), where current is the 
    /// found node and previous is the node preceding it. 
    std::pair<FineSetNode*, FineSetNode*> search(int element) {
        head->mutex.lock();
        auto previous {head};
        auto current {previous->next};
        current->mutex.lock();

        while (current->value < element) {
            previous->mutex.unlock();
            previous = current;
            current = current->next;
            current->mutex.lock();
        }
        return std::pair(previous, current);
    }

public:
    FineSet() {
        // A04: Initiate the internal state
        tail = new FineSetNode(INT_MAX, nullptr);        
        head = new FineSetNode(INT_MIN, tail);        
    }

    ~FineSet() override {
        // A04: Cleanup any memory that was allocated
        auto previous {head};
        auto current {head};
        while (current != nullptr) {
            previous = current;
            current = current->next;
            delete previous;
        }
    }

    bool add(int elem) override {
        bool result = false;
        // A04: Add code to insert the element into the set and update `result`.
        //      Also make sure, to insert the event inside the locked region of
        //      the linearization point.
        auto [beforeFoundNode, foundNode] {search(elem)};
        std::lock_guard guard1(beforeFoundNode->mutex, std::adopt_lock);
		std::lock_guard guard2(foundNode->mutex, std::adopt_lock);

        if (foundNode->value != elem) {
            result = true;
            auto newNode {new FineSetNode(elem, foundNode)};
            beforeFoundNode->next = newNode;    
        }
        
        return result;
    }

    bool rmv(int elem) override {
        bool result = false;
        // A04: Add code to remove the element from the set and update `result`.
        //      Also make sure, to insert the event inside the locked region of
        //      the linearization point.
        auto [beforeFoundNode, foundNode] {search(elem)};
        std::lock_guard guard1(beforeFoundNode->mutex, std::adopt_lock);

        if (foundNode->value == elem) {
            result = true;
            auto afterFoundNode {foundNode->next};
            beforeFoundNode->next = afterFoundNode;
            
            // Note that we must unlock it before we delete it because it is otherwise undefined
            // behaviour.
            foundNode->mutex.unlock();
            delete foundNode;
        } else {
            foundNode->mutex.unlock();
        }

        return result;
    }

    bool ctn(int elem) override {
        bool result = false;
        // A04: Add code to check if the element is inside the set and update `result`.
        //      Also make sure, to insert the event inside the locked region of
        //      the linearization point.

        auto [beforeFoundNode, foundNode] {search(elem)};
        std::lock_guard guard1(beforeFoundNode->mutex, std::adopt_lock);
		std::lock_guard guard2(foundNode->mutex, std::adopt_lock);

        if (foundNode->value == elem) {
            result = true;
        }

        return result;
    }

    void print_state() override {
        // A04: Optionally, add code to print the state. This is useful for debugging,
        // but not part of the assignment
        std::cout << "FineSet {...}";
    }
};


