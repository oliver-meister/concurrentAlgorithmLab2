#pragma once

#include "set.hpp"
#include "std_set.hpp"
#include <climits>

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

    std::mutex lock;

    /// Default constructor which sets value and next to 0 and NULL respectively.
    OptimisticSetNode() : value(0), next(NULL) {}
    OptimisticSetNode(int v, OptimisticSetNode* n) : value(v), next(n) {}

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
        tail = new OptimisticSetNode {INT_MAX, nullptr};
        head = new OptimisticSetNode {INT_MIN, tail};
        // A01: Initiate the internal state
    }

    ~OptimisticSet() override {
        // A01: Cleanup any memory that was allocated
        // This is optional for the optimistic set since it might be tricky to implement and is out
        // of scope for the exercise, but remember to document this in your report.
        OptimisticSetNode* curr = head;
        while(curr != nullptr){
            OptimisticSetNode* next = curr -> next;
            delete curr;
            curr = next;
        }
        head = nullptr;
        tail = nullptr;
    }

private:
    bool validate(OptimisticSetNode* p, OptimisticSetNode* c) {
        // A01: Implement the `validate` function used during
        // optimistic synchronization.
        OptimisticSetNode* n = head;
        while(n->value < p->value)
        {
            n = n->next.load();
        }
        if((n==p) and (n->next.load() == c)){
            return true;
        }else{
            return false;
        }
    }

public:
    bool add(int elem) override {
        bool result = false;
        // A01: Add code to insert the element into the set and update `result`.
        OptimisticSetNode* p;
        OptimisticSetNode* c;
        while(true){
            p = head;
            c = p->next.load();
            while(c->value < elem){
                p = c;
                c = c->next.load();
            }
            p->lock.lock();
            c->lock.lock();
            if(validate(p,c)){
                if(c->value == elem){
                    result = false;
                    break;
                }else{
                    OptimisticSetNode* n = new OptimisticSetNode{elem,nullptr};
                    n->next.store(c);
                    p->next.store(n);
                    result = true;
                    break;
                }
            }else{
                p->lock.unlock();
                c->lock.unlock();
            }
        }
        p->lock.unlock();
        c->lock.unlock();
        return result;
    }

    bool rmv(int elem) override {
        bool result = false;
        // A01: Add code to remove the element from the set and update `result`.
        OptimisticSetNode* p;
        OptimisticSetNode* c;
        while(true){
            p = head;
            c = p->next.load();
            while(c->value < elem){
                p = c;
                c = c->next.load();
            }
            p->lock.lock();
            c->lock.lock();
            if(validate(p,c)){
                if(c->value == elem){
                    p->next.store(c->next.load());
                    result = true;
                    break;
                }else{
                    result = false;
                    break;
                }
            }else{
                p->lock.unlock();
                c->lock.unlock();
            }
        }
        p->lock.unlock();
        c->lock.unlock();
        return result;
    }

    bool ctn(int elem) override {
        bool result = false;
        // A01: Add code to check if the element is inside the set and update `result`.
        OptimisticSetNode* n = head;
        while(n->value < elem){
            n = n->next.load();
        }
        if(n->value == elem){
            result = true;
        }else{
            result = false;
        }

        return result;
    }

    void print_state() override {
        // A01: Optionally, add code to print the state. This is useful for debugging,
        // but not part of the assignment
        std::cout << "OptimisticSet {...}";
    }
};

