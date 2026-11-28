#pragma once
#include "DynamicArray.hpp"
#include "Queue.hpp"
#include <cstddef>


class RoutePoint
{
    DynamicArray<DynamicArray<unsigned char>> edges_;

public:
    void add_vertex()
    {
        DynamicArray<unsigned char> row;
        for (std::size_t i = 0; i < edges_.size(); ++i)
        {
            row.push_back(0);
            edges_[i].push_back(0);
        }
        row.push_back(0);
        edges_.push_back(static_cast<DynamicArray<unsigned char> &&>(row));
    }
    std::size_t vertex_count() const { return edges_.size(); }
    bool add_edge(std::size_t from, std::size_t to)
    {
        if (from >= edges_.size() || to >= edges_.size())
            return false;
        edges_[from][to] = 1;
        return true;
    }
    bool has_edge(std::size_t from, std::size_t to) const { return from < edges_.size() && to < edges_.size() && edges_[from][to] != 0; }
    
    bool reachable(std::size_t start, std::size_t target) const
    {
        if (start >= edges_.size() || target >= edges_.size())
            return false;
        DynamicArray<unsigned char> seen;
        for (std::size_t i = 0; i < edges_.size(); ++i)
            seen.push_back(0);
        Queue<std::size_t> q;
        q.enqueue(start);
        seen[start] = 1;
        while (!q.empty())
        {
            std::size_t v = 0;
            q.dequeue(&v);
            if (v == target)
                return true;
            for (std::size_t n = 0; n < edges_.size(); ++n)
                if (edges_[v][n] && !seen[n])
                {
                    seen[n] = 1;
                    q.enqueue(n);
                }
        }
        return false;
    }
};
