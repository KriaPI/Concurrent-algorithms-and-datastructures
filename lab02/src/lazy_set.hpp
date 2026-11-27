#pragma once

#include "set.hpp"
#include "std_set.hpp"

#include <mutex>
#include <atomic>

/// The node used for the linked list implementation of a set in the [`LazySet`] class.
struct LazySetNode {
    // A02: You can add or remove fields as needed.
    int value;

    /// See this Stack Overflow thread for explonations of atomics in c++: <https://stackoverflow.com/questions/31978324/what-exactly-is-stdatomic>.
    /// See also the documentation for std::atomic: <https://en.cppreference.com/w/cpp/atomic/atomic>
    std::atomic<bool> mark;
    std::atomic<LazySetNode*> next;

    std::mutex mutex;

    /// Default constructor which sets value and next to 0 and NULL respectively.
};

/// A set implementation using a linked list with optimistic syncronization.
class LazySet: public Set {
private:
    // A02: You can add or remove fields as needed. Just having the `head`
    // pointer should be sufficient for this task
    std::atomic<LazySetNode*> head;
    std::atomic<LazySetNode*> tail;


public:
    LazySet()
    {
        // A02: Initiate the internal state
        tail = new LazySetNode(INT_MAX, false, nullptr);
        head = new LazySetNode(INT_MIN, false, tail.load());
    }

    ~LazySet() override {
        // A02: Cleanup any memory that was allocated
        // This is optional for the lazy set since it might be tricky to implement and is out
        // of scope for this exercise, but remember to document this in your report.
        auto previous {head.load()};
        auto current {head.load()};
        while (current != nullptr) {
            previous = current;
            current = current->next;
            delete previous;
        }
    }

private:
    std::pair<LazySetNode*, LazySetNode*> locate(int element) {
        // A02: Implement the `locate` function used for lazy synchronization.
        while (true) {
            auto previous {head.load()};
            auto current {previous->next.load()};

            while (current->value < element) {
                previous = current;
                current = current->next;
            }
            previous->mutex.lock();
            current->mutex.lock();

            if (!previous->mark && !current->mark && previous->next == current) {
                return std::pair(previous, current);
            } else {
                previous->mutex.unlock();
                current->mutex.unlock();
            }
        }
    }

public:
    bool add(int elem) override {
        // A02: Add code to insert the element into the set and update `result`.
        auto [beforeFoundNode, foundNode] {locate(elem)};
		std::lock_guard guard1(beforeFoundNode->mutex, std::adopt_lock);
		std::lock_guard guard2(foundNode->mutex, std::adopt_lock);
		
		if (foundNode->value != elem) {
        	auto newNode {new LazySetNode(elem, false, foundNode)};
        	beforeFoundNode->next = newNode;
			return true;
        } else {
			return false;
		}
    }

    bool rmv(int elem) override {
        // A02: Add code to remove the element from the set and update `result`.
        auto [beforeFoundNode, foundNode] {locate(elem)};
		std::lock_guard guard1(beforeFoundNode->mutex, std::adopt_lock);
		std::lock_guard guard2(foundNode->mutex, std::adopt_lock);
        
        if (foundNode->value == elem) {
            foundNode->mark = true;
            auto afterFoundNode {foundNode->next.load()};
            beforeFoundNode->next = afterFoundNode;
            // We don't free this memory because that would cause a lot of headache and the solution is generally complex. 
            //delete foundNode;
		    return true;
        } else {
			return false;
        }
    }

    bool ctn(int elem) override {
        // A02: Add code to check if the element is inside the set and update `result`.
        auto previous {head.load()};
        auto current {previous->next.load()};

        while (current->value < elem) {
            previous = current;
            current = current->next;
        }

        return !current->mark && current->value == elem;
    }

    void print_state() override {
        // A02: Optionally, add code to print the state. This is useful for debugging,
        // but not part of the assignment
        std::cout << "LazySet {...}";
    }
};

