#pragma once

#include "set.hpp"

#include <climits>
#include <iostream>
#include <mutex>
#include <atomic>

/// The node used for the linked list implementation of a set in the [`OptimisticSet`]
/// class.
struct OptimisticSetNode {
    // A01: You can add or remove fields as needed.
    int value;

    /// See this Stack Overflow thread for explonations of atomics in c++: <https://stackoverflow.com/questions/31978324/what-exactly-is-stdatomic>.
    /// See also the documentation for std::atomic: <https://en.cppreference.com/w/cpp/atomic/atomic>
    std::atomic<OptimisticSetNode*> next;

    std::mutex mutex;
};

/// A set implementation using a linked list with optimistic syncronization.
class OptimisticSet: public Set {
private:
    // A01: You can add or remove fields as needed. Just having the `head`
    // pointer should be sufficient for this task
    std::atomic<OptimisticSetNode*> head;
    std::atomic<OptimisticSetNode*> tail;

public:
    OptimisticSet()
    {
        // A01: Initiate the internal state
        tail = new OptimisticSetNode(INT_MAX, nullptr);
        head = new OptimisticSetNode(INT_MIN, tail.load());
    }

    ~OptimisticSet() override {
        // A01: Cleanup any memory that was allocated
        // This is optional for the optimistic set since it might be tricky to implement and is out
        // of scope for the exercise, but remember to document this in your report.
        auto previous {head.load()};
        auto current {head.load()};
        while (current != nullptr) {
            previous = current;
            current = current->next;
            delete previous;
        }
    }

private:
    /// Find the node whose value is larger than element and the node before it.
    /// @return A pair containing the nodes (previous, current), where current is the 
    /// found node and previous is the node preceding it. 
    std::pair<OptimisticSetNode*, OptimisticSetNode*> search(int element) {
        auto previous {head.load()};
        auto current {previous->next.load()};

        while (current->value < element) {
            previous = current;
            current = current->next;
        }

        return std::pair(previous, current);
    }

    bool validate(OptimisticSetNode* p, OptimisticSetNode* c) {
        // A01: Implement the `validate` function used during
        // optimistic synchronization.
        auto node {head.load()};
        auto value = p->value;

        while (node->value < value) { 
            node = node->next.load();
        }

        return node == p && node->next == c;
    }

public:
    bool add(int elem) override {
        // A01: Add code to insert the element into the set and update `result`.
        while (true) {
            auto [beforeFoundNode, foundNode] {search(elem)};
			std::lock_guard guard1(beforeFoundNode->mutex);
			std::lock_guard guard2(foundNode->mutex);
			
			if (validate(beforeFoundNode, foundNode)) {
				if (foundNode->value != elem) {
        	    	auto newNode {new OptimisticSetNode(elem, foundNode)};
        	    	beforeFoundNode->next = newNode;
					return true;
        		} else {
					return false;
				}
			}
        }
    }

    bool rmv(int elem) override {
        // A01: Add code to remove the element from the set and update `result`.
		while (true) {
			auto [beforeFoundNode, foundNode] {search(elem)};
			std::lock_guard guard1(beforeFoundNode->mutex);
			foundNode->mutex.lock();

        	if (validate(beforeFoundNode, foundNode)) {
				if (foundNode->value == elem) {
        		    auto afterFoundNode {foundNode->next.load()};
        		    beforeFoundNode->next = afterFoundNode;
                    
        		    foundNode->mutex.unlock();
                    // We don't free this memory because that would cause a lot of headache and the solution is generally complex. 
        		    //delete foundNode;
				    return true;
        		} else {
        		    foundNode->mutex.unlock();
					return false;
        		}
			}
            foundNode->mutex.unlock();
		}
    }

    bool ctn(int elem) override {
        // A01: Add code to check if the element is inside the set and update `result`.
        while (true) {
            auto [beforeFoundNode, foundNode] {search(elem)};
            std::lock_guard guard1(beforeFoundNode->mutex);
		    std::lock_guard guard2(foundNode->mutex);

            if (validate(beforeFoundNode, foundNode)) {
                if (foundNode->value == elem) {
                    return true;
                } else {
                    return false;
                }
            }
        }
    }

    void print_state() override {
        // A01: Optionally, add code to print the state. This is useful for debugging,
        // but not part of the assignment
        std::cout << "OptimisticSet {...}";
    }
};

