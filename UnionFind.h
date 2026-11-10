/* Gădălean David, gdim2533, 521/1
UnionFind.h
I wrote this in year 1, semester 2, for DSA2 and reworked it
*/

#pragma once
#include <cassert>
#include <cstddef>
#include <numeric>
#include <utility>
#include <vector>

// disjoint-set forest with union by size and path compression
// the elements are the integers 0 ... n-1.
class UnionFind {
    std::vector<std::size_t> mParent;
    std::vector<std::size_t> mSize;  // only meaningful for roots
    std::size_t mComponents;

public:
    explicit UnionFind(std::size_t n) : mParent(n), mSize(n, 1), mComponents{n} {
        std::iota(mParent.begin(), mParent.end(), 0);
    }

    // representative (root) of x's set
    std::size_t find(std::size_t x) {
        assert(x < mParent.size());

        std::size_t root{x};
        while (mParent[root] != root) root = mParent[root];

        // path compression: point every node on the way directly at the root
        while (x != root) {
            const std::size_t next{mParent[x]};
            mParent[x] = root;
            x = next;
        }

        return root;
    }

    // merges the sets of x and y; returns false if they were already in the same set
    bool unite(std::size_t x, std::size_t y) {
        std::size_t xRoot{find(x)};
        std::size_t yRoot{find(y)};
        if (xRoot == yRoot) return false;

        // union by size: the smaller tree goes under the larger one
        if (mSize[xRoot] < mSize[yRoot]) std::swap(xRoot, yRoot);
        mParent[yRoot] = xRoot;
        mSize[xRoot] += mSize[yRoot];
        --mComponents;

        return true;
    }

    bool sameSet(std::size_t x, std::size_t y) { return find(x) == find(y); }

    // number of disjoint sets left; 1 means everything is connected
    [[nodiscard]] std::size_t componentCount() const { return mComponents; }
};
