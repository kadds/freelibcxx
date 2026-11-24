#pragma once
#include "freelibcxx/iterator.hpp"
#include <stddef.h>
#include <stdint.h>
#include <utility>

namespace freelibcxx
{
template <typename T>
    requires bidirectional_iterator<T>
void reverse(T begin, T end)
{
    while (begin != end)
    {
        std::swap(*begin, *--end);

        if (begin == end)
        {
            break;
        }
        begin++;
    }
}
// Smallest power of two greater than or equal to t.  Values above 2^63 cannot
// be rounded up without overflowing and are returned unchanged.
static constexpr inline size_t next_pow_of_2(size_t t)
{
    constexpr size_t bits = sizeof(size_t) * 8;
    if (t <= 1)
    {
        return 1;
    }
    if (t > (size_t(1) << (bits - 1)))
    {
        return t;
    }
    return size_t(1) << (bits - __builtin_clzl(t - 1));
}

// Largest power of two less than or equal to t.
static constexpr inline size_t cur_pow_of_2(size_t t)
{
    constexpr size_t bits = sizeof(size_t) * 8;
    if (t <= 1)
    {
        return 1;
    }
    return size_t(1) << (bits - 1 - __builtin_clzl(t));
}

static constexpr inline size_t select_capacity(size_t capacity) { return next_pow_of_2(capacity); }

static constexpr inline bool is_space(char ch) { return ch == ' ' || ch == '\t'; }

template <typename T, typename E>
    requires forward_iterator<T>
T find(T beg, T end, const E &val)
{
    while (beg != end)
    {
        if (*beg == val)
        {
            return beg;
        }
        beg++;
    }
    return beg;
}

template <typename T, typename P>
    requires forward_iterator<T>
T find_if(T beg, T end, P p)
{
    while (beg != end)
    {
        if (p(*beg))
        {
            return beg;
        }
        beg++;
    }
    return beg;
}

template <typename T, typename E>
    requires random_access_iterator<T>
T lower_bound(T beg, T end, const E &val)
{
    while (beg != end)
    {
        auto m = beg + (end - beg) / 2;
        if (*m < val)
        {
            beg = m + 1;
        }
        else
        {
            end = m;
        }
    }
    return beg;
}

template <typename T, typename E>
    requires random_access_iterator<T>
T upper_bound(T beg, T end, const E &val)
{
    while (beg != end)
    {
        auto m = beg + (end - beg) / 2;
        if (*m <= val)
        {
            beg = m + 1;
        }
        else
        {
            end = m;
        }
    }
    return beg;
}

template <typename T>
    requires random_access_iterator<T>
void sort(T beg, T end)
{
    // Iterative heap sort: the previous recursive quicksort degenerated to
    // O(n) stack depth on already sorted / all-equal input and could overflow
    // even a large kernel stack.
    const ptrdiff_t count = end - beg;
    if (count < 2)
    {
        return;
    }

    auto at = [&beg](ptrdiff_t index) -> decltype(auto) { return *(beg + index); };
    auto sift_down = [&](ptrdiff_t root, ptrdiff_t size) {
        while (true)
        {
            ptrdiff_t child = root * 2 + 1;
            if (child >= size)
            {
                return;
            }
            if (child + 1 < size && at(child) < at(child + 1))
            {
                ++child;
            }
            if (!(at(root) < at(child)))
            {
                return;
            }
            std::swap(at(root), at(child));
            root = child;
        }
    };

    for (ptrdiff_t root = count / 2 - 1; root >= 0; --root)
    {
        sift_down(root, count);
    }
    for (ptrdiff_t last = count - 1; last > 0; --last)
    {
        std::swap(at(0), at(last));
        sift_down(0, last);
    }
}

} // namespace freelibcxx
