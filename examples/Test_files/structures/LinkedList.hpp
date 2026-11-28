#pragma once
#include <cstddef>
#include <utility>
#include <stdexcept>


template <typename T>
class LinkedList {
    struct Node {
        T value;
        Node* next;
        template<class U> explicit Node(U&& v) : value(std::forward<U>(v)), next(nullptr) {}
    };
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
public:
    LinkedList() = default;
    ~LinkedList() { clear(); }
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;
    LinkedList(LinkedList&& other) noexcept : head_(other.head_), tail_(other.tail_), size_(other.size_) {
        other.head_ = other.tail_ = nullptr; other.size_ = 0;
    }
    LinkedList& operator=(LinkedList&& other) noexcept {
        if (this != &other) { clear(); head_ = other.head_; tail_ = other.tail_; size_ = other.size_; other.head_ = other.tail_ = nullptr; other.size_ = 0; }
        return *this;
    }
    template<class U> void push_back(U&& value) {
        Node* n = new Node(std::forward<U>(value));
        if (tail_) tail_->next = n; else head_ = n;
        tail_ = n; ++size_;
    }
    template<class U> void push_front(U&& value) {
        Node* n = new Node(std::forward<U>(value)); n->next = head_; head_ = n;
        if (!tail_) tail_ = n;
        ++size_;
    }
    template<class Predicate> bool erase_first_if(Predicate predicate) {
        Node* prev = nullptr; Node* cur = head_;
        while (cur) {
            if (predicate(cur->value)) {
                if (prev) prev->next = cur->next; else head_ = cur->next;
                if (tail_ == cur) tail_ = prev;
                delete cur; --size_; return true;
            }
            prev = cur; cur = cur->next;
        }
        return false;
    }
    template<class Predicate> std::size_t erase_if(Predicate predicate) {
        std::size_t removed = 0; Node* prev = nullptr; Node* cur = head_;
        while (cur) { Node* next = cur->next; if (predicate(cur->value)) { if (prev) prev->next = next; else head_ = next; if (tail_ == cur) tail_ = prev; delete cur; --size_; ++removed; } else { prev = cur; } cur = next; }
        return removed;
    }
    bool pop_front(T* out = nullptr) {
        if (!head_) return false;
        Node* old = head_; if (out) *out = std::move(old->value);
        head_ = old->next; if (!head_) tail_ = nullptr;
        delete old; --size_; return true;
    }
    T* front() { return head_ ? &head_->value : nullptr; }
    const T* front() const { return head_ ? &head_->value : nullptr; }
    template<class F> void for_each(F fn) { for (Node* n=head_; n; n=n->next) fn(n->value); }
    template<class F> void for_each(F fn) const { for (const Node* n=head_; n; n=n->next) fn(n->value); }
    void clear() noexcept { while (head_) { Node* n=head_; head_=head_->next; delete n; } tail_=nullptr; size_=0; }
    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }
};
