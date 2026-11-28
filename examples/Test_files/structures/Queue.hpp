#pragma once
#include <cstddef>
#include <utility>


template <typename T>
class Queue
{
    struct Node
    {
        T value;
        Node *next;
        template <class U>
        explicit Node(U &&v) : value(std::forward<U>(v)), next(nullptr) {}
    };
    Node *head_ = nullptr;
    Node *tail_ = nullptr;
    std::size_t size_ = 0;

public:
    Queue() = default;
    ~Queue() { clear(); }
    Queue(const Queue &) = delete;
    Queue &operator=(const Queue &) = delete;
    Queue(Queue &&o) noexcept : head_(o.head_), tail_(o.tail_), size_(o.size_)
    {
        o.head_ = o.tail_ = nullptr;
        o.size_ = 0;
    }
    Queue &operator=(Queue &&o) noexcept
    {
        if (this != &o)
        {
            clear();
            head_ = o.head_;
            tail_ = o.tail_;
            size_ = o.size_;
            o.head_ = o.tail_ = nullptr;
            o.size_ = 0;
        }
        return *this;
    }
    template <class U>
    void enqueue(U &&value)
    {
        Node *n = new Node(std::forward<U>(value));
        if (tail_)
            tail_->next = n;
        else
            head_ = n;
        tail_ = n;
        ++size_;
    }
    bool dequeue(T *out = nullptr)
    {
        if (!head_)
            return false;
        Node *n = head_;
        if (out)
            *out = std::move(n->value);
        head_ = n->next;
        if (!head_)
            tail_ = nullptr;
        delete n;
        --size_;
        return true;
    }
    T *front() { return head_ ? &head_->value : nullptr; }
    const T *front() const { return head_ ? &head_->value : nullptr; }
    template <class F>
    void for_each(F fn)
    {
        for (Node *n = head_; n; n = n->next)
            fn(n->value);
    }
    template <class F>
    void for_each(F fn) const
    {
        for (const Node *n = head_; n; n = n->next)
            fn(n->value);
    }
    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    void clear()
    {
        while (head_)
        {
            Node *n = head_;
            head_ = head_->next;
            delete n;
        }
        tail_ = nullptr;
        size_ = 0;
    }
};
