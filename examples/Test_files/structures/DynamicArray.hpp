#pragma once
#include <cstddef>
#include <utility>
#include <stdexcept>


template <typename T>
class DynamicArray
{
    T *data_ = nullptr;
    std::size_t size_ = 0, capacity_ = 0;
    void grow()
    {
        std::size_t next = capacity_ ? capacity_ * 2 : 4;
        T *p = new T[next];
        for (std::size_t i = 0; i < size_; ++i)
            p[i] = std::move(data_[i]);
        delete[] data_;
        data_ = p;
        capacity_ = next;
    }

public:
    DynamicArray() = default;
    ~DynamicArray() { delete[] data_; }
    DynamicArray(const DynamicArray &o) : data_(o.capacity_ ? new T[o.capacity_] : nullptr), size_(o.size_), capacity_(o.capacity_)
    {
        for (std::size_t i = 0; i < size_; ++i)
            data_[i] = o.data_[i];
    }
    DynamicArray &operator=(const DynamicArray &o)
    {
        if (this == &o)
            return *this;
        T *p = o.capacity_ ? new T[o.capacity_] : nullptr;
        for (std::size_t i = 0; i < o.size_; ++i)
            p[i] = o.data_[i];
        delete[] data_;
        data_ = p;
        size_ = o.size_;
        capacity_ = o.capacity_;
        return *this;
    }
    DynamicArray(DynamicArray &&o) noexcept : data_(o.data_), size_(o.size_), capacity_(o.capacity_)
    {
        o.data_ = nullptr;
        o.size_ = o.capacity_ = 0;
    }
    DynamicArray &operator=(DynamicArray &&o) noexcept
    {
        if (this != &o)
        {
            delete[] data_;
            data_ = o.data_;
            size_ = o.size_;
            capacity_ = o.capacity_;
            o.data_ = nullptr;
            o.size_ = o.capacity_ = 0;
        }
        return *this;
    }
    template <class U>
    void push_back(U &&v)
    {
        if (size_ == capacity_)
            grow();
        data_[size_++] = std::forward<U>(v);
    }
    bool pop_back(T *out = nullptr)
    {
        if (!size_)
            return false;
        --size_;
        if (out)
            *out = std::move(data_[size_]);
        return true;
    }
    T &operator[](std::size_t i)
    {
        if (i >= size_)
            throw std::out_of_range("DynamicArray index");
        return data_[i];
    }
    const T &operator[](std::size_t i) const
    {
        if (i >= size_)
            throw std::out_of_range("DynamicArray index");
        return data_[i];
    }
    template <class F>
    void for_each(F fn)
    {
        for (std::size_t i = 0; i < size_; ++i)
            fn(data_[i]);
    }
    template <class F>
    void for_each(F fn) const
    {
        for (std::size_t i = 0; i < size_; ++i)
            fn(data_[i]);
    }
    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }
    void clear() { size_ = 0; }
};
