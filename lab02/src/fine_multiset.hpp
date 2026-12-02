#pragma once

#include "monitoring.hpp"
#include "set.hpp"
#include "std_multiset.hpp"
#include <climits>
#include <format>
#include <mutex>

/// The node used for the linked list implementation of a multiset in the
/// [`FineMultiset`] class.
struct FineMultisetNode {
    // A05: You can add or remove fields as needed.
    int value;
    FineMultisetNode* next;
    std::mutex mutex;
};

/// A multiset implementation using a linked list with fine grained locking.
class FineMultiset: public Multiset {
private:
    // A05: You can add or remove fields as needed.
    FineMultisetNode* head;
    FineMultisetNode* tail;
    EventMonitor<FineMultiset, StdMultiset, MultisetOperator>* monitor;

    /// Find the node whose value is larger than element and the node before it.
    /// @return A pair containing the nodes (previous, current), where current is the 
    /// found node and previous is the node preceding it. 
    std::pair<FineMultisetNode*, FineMultisetNode*> search(int element) {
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
    FineMultiset(EventMonitor<FineMultiset, StdMultiset, MultisetOperator>* monitor) :
        monitor(monitor)
    {
        // A05: Initiate the internal state
        tail = new FineMultisetNode(INT_MAX, nullptr);
        head = new FineMultisetNode(INT_MIN, tail);
    }

    ~FineMultiset() override {
        // A05: Cleanup any memory that was allocated
        auto previous {head};
        auto current {head};
        while (current != nullptr) {
            previous = current;
            current = current->next;
            delete previous;
        }
    }

    int add(int elem) override {
        int result = true;
        // A05: Add code to insert the element into the set.
        //      Make sure, to insert the event inside the locked region of
        //      the linearization point.
        auto [beforeFoundNode, foundNode] {search(elem)};
        std::lock_guard guard1(beforeFoundNode->mutex, std::adopt_lock);
		std::lock_guard guard2(foundNode->mutex, std::adopt_lock);
        
        this->monitor->add(MultisetEvent(MultisetOperator::MSetAdd, elem, result));
        auto newNode {new FineMultisetNode(elem, foundNode)};
        beforeFoundNode->next = newNode;    

        return result;
    }

    int rmv(int elem) override {
        int result = false;
        // A05: Add code to remove the element from the set and update `result`.
        //      Also make sure, to insert the event inside the locked region of
        //      the linearization point.

        auto [previous, found] = search(elem);
        std::lock_guard guard1(previous->mutex, std::adopt_lock);
        
        if (found->value == elem) {
            result = true;
            this->monitor->add(MultisetEvent(MultisetOperator::MSetRemove, elem, result));

            previous->next = found->next;
            found->mutex.unlock();
            delete found;
        } else {
            this->monitor->add(MultisetEvent(MultisetOperator::MSetRemove, elem, result));
            found->mutex.unlock();
        }

        return result;
    }

    int ctn(int elem) override {
        int result = 0;
        // A05: Add code to count how often elem is inside the set and update `result`.
        //      Also make sure, to insert the event inside the locked region of
        //      the linearization point.
        //
        //      There are different ways to implement a multiset ADT. The 
        //      skeleton code provides `monitor->add()`, `monitor->reserve()`,
        //      and `event->complete()` functions for this purpose. One can
        //      use only `monitor->add() or a combination of `monitor->reserve()`
        //      and `event->complete()` depending on their multiset
        //      implementation. Go to `monitoring.hpp` and see the descriptions
        //      of these function.
        head->mutex.lock();
        auto previous {head};
        auto current {previous->next};
        current->mutex.lock();
    
        // This is done to find the first 
        while (current->value < elem) {
            previous->mutex.unlock();
            previous = current;
            current = current->next;
            current->mutex.lock();
        }
        
        auto event = this->monitor->reserve(MultisetEvent(MultisetOperator::MSetCount, elem, -1));
        
        while (current->next != nullptr) {
            previous->mutex.unlock();
            previous = current;

            if (current->value == elem) {
                ++result;
            }

            current = current->next;
            current->mutex.lock();
        }
        
        event->complete(result);
        
        previous->mutex.unlock();
        current->mutex.unlock();
        
        return result;
    }

    void print_state() override {
        // A05: Optionally, add code to print the state. This is useful for debugging,
        // but not part of the assignment
        std::cout << "{";

        head->mutex.lock();
        auto previous {head};
        auto current {previous->next};
        current->mutex.lock();

        while (current->next != nullptr) {
            previous->mutex.unlock();
            previous = current;

            if (current->value != INT_MAX) {
                auto element = current->next->value != INT_MAX 
                    ? std::format("{}, ", current->value) 
                    : std::format("{}", current->value);

                std::cout << element;
            }
            current = current->next;
            current->mutex.lock();
        }
        previous->mutex.unlock();
        current->mutex.unlock();
        std::cout << "}\n";
    }
};