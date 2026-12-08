#pragma once

#include "adt.hpp"
#include "std_stack.hpp"
#include "monitoring.hpp"
#include <atomic>
#include <mutex>

struct TreiberStackNode {
    // A01: You can add or remove fields as needed.
    int value;
    TreiberStackNode* next = nullptr;
    int index;
};

class TreiberStack: public Stack {
private:
    // A01: You can add or remove fields as needed.
    std::atomic<TreiberStackNode*> top;

    EventMonitor<TreiberStack, StdStack, StackOperator>* monitor;
    /// This lock can be used around the CAS operation, to insert the
    /// operation into the monitor at the linearization point. This is
    /// just one way to do it, you can also try alternative options.
    std::mutex cas_lock;
public:
    TreiberStack(EventMonitor<TreiberStack, StdStack, StackOperator>* monitor)
        : monitor(monitor)
    {
        // A01: Initiate the internal state
        top = new TreiberStackNode(EMPTY_STACK_VALUE, nullptr, 0);
    }

    ~TreiberStack() {
        // A01: Cleanup any memory that was allocated
        auto previous = top.load();
        auto current = top.load();

        while (current != nullptr) {
            current = current->next;
            delete previous;
            previous = current;
        }
    }

    int push(int value) override {
        int result = true;
        // A01: Add code to insert the element at the top of the stack.
        //      Make sure, to insert the event at the linearization point.
        //      You can use the `cas_lock` to ensure that the event is
        //      inserted at the linearization point.

        auto newTop {new TreiberStackNode(value, nullptr, -1)};
        while (true) {
            auto temporary {top.load()};
            newTop->next = temporary;
            newTop->index = temporary->index + 1;
            
            std::lock_guard lock(cas_lock);
            if (top.compare_exchange_strong(temporary, newTop)) {
                this->monitor->add(StackEvent(StackOperator::StackPush, value, result));
                return result;
            }
        }
    }

    int pop() override {
        int result = EMPTY_STACK_VALUE;
        // A01: Add code to pop the element at the top of the stack.
        //      Make sure, to insert the event at the linearization point.
        while (true) {
            TreiberStackNode* temporary;
            
            {
                std::lock_guard lock(cas_lock);
                // For an unsuccessful pop(), the linearization point is the point at which we've read the top.
                temporary = top.load();
                
                if (temporary->index == 0) {
                    result = EMPTY_STACK_VALUE;
                    this->monitor->add(StackEvent(StackOperator::StackPop, NO_ARGUMENT_VALUE, result));
                    return result;
                }
            }

            std::lock_guard lock(cas_lock);
            // For an successful pop(), the linearization point is the point at which the CAS operation succeedes.
            if (top.compare_exchange_strong(temporary, temporary->next)) {
                result = temporary->value;
                this->monitor->add(StackEvent(StackOperator::StackPop, NO_ARGUMENT_VALUE, result));
                return result;
            }
        }
    }

    int size() override {
        int result = 0;
        
        // A01: Add code to get the size of the stack.
        //      Make sure, to insert the event at the linearization point.
        std::lock_guard lock(cas_lock);
        result = top.load()->index;
        this->monitor->add(StackEvent(StackOperator::StackSize, NO_ARGUMENT_VALUE, result));
        return result;
    }

    void print_state() override {
        std::cout << "{";

        auto current {top.load()};

        if (current->index != 0) {
            std::cout << current->value;
        } 

        while (current->index != 0) {
            std::cout << ", " << current->value;
            current = current->next;
        }

        std::cout << "}";
    }
};