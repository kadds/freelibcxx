#pragma once
#include "freelibcxx/allocator.hpp"
#include "freelibcxx/assert.hpp"
#include "freelibcxx/extern.hpp"
#include "freelibcxx/utils.hpp"
#include <cstddef>

namespace freelibcxx
{

inline constexpr size_t bit_set_npos = static_cast<size_t>(-1);

class const_bit_set_operation
{
  public:
    using BaseType = size_t;
    static constexpr size_t BITS = sizeof(BaseType) * 8;

    explicit const_bit_set_operation(const BaseType *ptr)
        : data_(ptr)
    {
    }

    bool get_bit(size_t index) const { return (data_[index / BITS] >> (index % BITS)) & 1; }

    /// scan [offset, offset+max_len) for the first zero bit
    size_t scan_zero(size_t offset, size_t max_len) const;
    /// scan [offset, offset+max_len) for the first set bit
    size_t scan_lead(size_t offset, size_t max_len) const;

  private:
    size_t scan_impl(size_t offset, size_t max_len, bool zero) const;

    const BaseType *data_;
};

class bit_set_operation
{
  public:
    using BaseType = size_t;
    static constexpr size_t BITS = sizeof(BaseType) * 8;

    explicit bit_set_operation(BaseType *ptr)
        : data_(ptr)
    {
    }

    void set_bit(size_t index) { data_[index / BITS] |= (BaseType(1) << (index % BITS)); }

    void reset_bit(size_t index) { data_[index / BITS] &= ~(BaseType(1) << (index % BITS)); }

    void xor_bit(size_t index, bool val) { data_[index / BITS] ^= (static_cast<BaseType>(val) << (index % BITS)); }

    /// set [0, element_count) to 1
    void set_all(size_t element_count) { set_all(0, element_count); }

    /// set [start, start+element_count) to 1
    void set_all(size_t start, size_t element_count) { set_range(start, element_count, true); }

    /// set [0, element_count) to 0
    void reset_all(size_t element_count) { reset_all(0, element_count); }

    /// set [start, start+element_count) to 0
    void reset_all(size_t start, size_t element_count) { set_range(start, element_count, false); }

  private:
    void set_range(size_t start, size_t count, bool value);

    BaseType *data_;
};

#define FREELIBCXX_BITSET_FN                                                                                           \
    void reset_all()                                                                                                   \
    {                                                                                                                  \
        bit_set_operation op(data_);                                                                                   \
        op.reset_all(element_count_);                                                                                  \
    }                                                                                                                  \
    void set_all()                                                                                                     \
    {                                                                                                                  \
        bit_set_operation op(data_);                                                                                   \
        op.set_all(element_count_);                                                                                    \
    }                                                                                                                  \
    bool get_bit(size_t index) const                                                                                   \
    {                                                                                                                  \
        CXXASSERT(index < element_count_);                                                                             \
        const_bit_set_operation op(data_);                                                                             \
        return op.get_bit(index);                                                                                      \
    }                                                                                                                  \
    bool operator[](size_t index) const { return get_bit(index); }                                                     \
    void set_bit(size_t index)                                                                                         \
    {                                                                                                                  \
        CXXASSERT(index < element_count_);                                                                             \
        bit_set_operation op(data_);                                                                                   \
        op.set_bit(index);                                                                                             \
    }                                                                                                                  \
    void set_all(size_t index, size_t count)                                                                           \
    {                                                                                                                  \
        CXXASSERT(index <= element_count_);                                                                            \
        CXXASSERT(count <= element_count_ - index);                                                                    \
        bit_set_operation op(data_);                                                                                   \
        op.set_all(index, count);                                                                                      \
    }                                                                                                                  \
    void xor_bit(size_t index, bool val)                                                                               \
    {                                                                                                                  \
        CXXASSERT(index < element_count_);                                                                             \
        bit_set_operation op(data_);                                                                                   \
        op.xor_bit(index, val);                                                                                        \
    }                                                                                                                  \
    void reset_bit(size_t index)                                                                                       \
    {                                                                                                                  \
        CXXASSERT(index < element_count_);                                                                             \
        bit_set_operation op(data_);                                                                                   \
        op.reset_bit(index);                                                                                           \
    }                                                                                                                  \
    void reset_all(size_t index, size_t count)                                                                         \
    {                                                                                                                  \
        CXXASSERT(index <= element_count_);                                                                            \
        CXXASSERT(count <= element_count_ - index);                                                                    \
        bit_set_operation op(data_);                                                                                   \
        op.reset_all(index, count);                                                                                    \
    }                                                                                                                  \
    size_t scan_zero(size_t offset, size_t max_len) const                                                              \
    {                                                                                                                  \
        CXXASSERT(offset <= element_count_);                                                                           \
        CXXASSERT(max_len <= element_count_ - offset);                                                                 \
        const_bit_set_operation op(data_);                                                                             \
        return op.scan_zero(offset, max_len);                                                                          \
    }                                                                                                                  \
    size_t scan_zero() const                                                                                           \
    {                                                                                                                  \
        const_bit_set_operation op(data_);                                                                             \
        return op.scan_zero(0, element_count_);                                                                        \
    }                                                                                                                  \
    size_t scan_lead(size_t offset, size_t max_len) const                                                              \
    {                                                                                                                  \
        CXXASSERT(offset <= element_count_);                                                                           \
        CXXASSERT(max_len <= element_count_ - offset);                                                                 \
        const_bit_set_operation op(data_);                                                                             \
        return op.scan_lead(offset, max_len);                                                                          \
    }                                                                                                                  \
    size_t scan_lead() const                                                                                           \
    {                                                                                                                  \
        const_bit_set_operation op(data_);                                                                             \
        return op.scan_lead(0, element_count_);                                                                        \
    }                                                                                                                  \
    size_t count() const { return element_count_; }

class bit_set
{
  public:
    static constexpr size_t BITS = sizeof(size_t) * 8;

    bit_set(Allocator *allocator, size_t element_count)
        : data_(nullptr)
        , element_count_(element_count)
        , allocator_(allocator)
    {
        CXXASSERT(element_count != 0);
        const size_t bytes = ((element_count + BITS - 1) / BITS) * sizeof(size_t);
        data_ = reinterpret_cast<size_t *>(allocator->allocate(bytes, alignof(size_t)));
        if (data_ == nullptr) [[unlikely]]
        {
            element_count_ = 0;
            return;
        }
        memset(data_, 0, bytes);
    }

    bit_set(const bit_set &v) = delete;
    bit_set &operator=(const bit_set &v) = delete;

    ~bit_set()
    {
        if (data_ != nullptr)
        {
            allocator_->deallocate(data_);
        }
    }

    FREELIBCXX_BITSET_FN;

  private:
    size_t *data_;
    size_t element_count_;
    Allocator *allocator_;
};

template <size_t ElementCount> class bit_set_inplace
{
    static_assert(ElementCount != 0, "bit_set_inplace requires at least one bit");

    static constexpr size_t bits_per_word = sizeof(size_t) * 8;
    size_t data_[(ElementCount + bits_per_word - 1) / bits_per_word];
    static constexpr size_t element_count_ = ElementCount;

  public:
    bit_set_inplace() { memset(data_, 0, sizeof(data_)); };
    explicit bit_set_inplace(size_t map) { set_to(map); }

    ~bit_set_inplace() = default;

    size_t *get_ptr() { return data_; }

    /// Set the first word; for sets narrower than a word the high bits are
    /// masked off, and for wider sets the remaining words are cleared.
    void set_to(size_t map)
    {
        if constexpr (ElementCount < bits_per_word)
        {
            data_[0] = map & ((size_t(1) << ElementCount) - 1);
        }
        else
        {
            memset(data_, 0, sizeof(data_));
            data_[0] = map;
        }
    }

    FREELIBCXX_BITSET_FN;
};

inline void bit_set_operation::set_range(size_t start, size_t count, bool value)
{
    if (count == 0)
    {
        return;
    }
    CXXASSERT(start + count > start); // no size_t overflow
    const size_t end = start + count;
    const size_t first_idx = start / BITS;
    const size_t last_idx = (end - 1) / BITS;
    const size_t first_bits = start % BITS;
    const size_t last_bits = end % BITS;
    const BaseType first_mask = ~BaseType(0) << first_bits;
    const BaseType last_mask = last_bits == 0 ? ~BaseType(0) : (BaseType(1) << last_bits) - 1;

    if (first_idx == last_idx)
    {
        const BaseType mask = first_mask & last_mask;
        if (value)
        {
            data_[first_idx] |= mask;
        }
        else
        {
            data_[first_idx] &= ~mask;
        }
        return;
    }

    if (value)
    {
        data_[first_idx] |= first_mask;
    }
    else
    {
        data_[first_idx] &= ~first_mask;
    }
    for (size_t i = first_idx + 1; i < last_idx; i++)
    {
        data_[i] = value ? ~BaseType(0) : 0;
    }
    if (value)
    {
        data_[last_idx] |= last_mask;
    }
    else
    {
        data_[last_idx] &= ~last_mask;
    }
}

inline size_t const_bit_set_operation::scan_impl(size_t offset, size_t max_len, bool zero) const
{
    if (max_len == 0)
    {
        return bit_set_npos;
    }
    CXXASSERT(offset + max_len > offset); // no size_t overflow
    const size_t end = offset + max_len;
    size_t pos = offset;
    while (pos < end)
    {
        const size_t idx = pos / BITS;
        const size_t bit = pos % BITS;
        BaseType candidates = zero ? ~data_[idx] : data_[idx];
        candidates &= ~BaseType(0) << bit;
        const size_t remaining = end - pos;
        if (remaining < BITS - bit)
        {
            candidates &= (BaseType(1) << remaining) - 1;
        }
        if (candidates != 0)
        {
            return idx * BITS + static_cast<size_t>(__builtin_ctzl(candidates));
        }
        pos = (idx + 1) * BITS;
    }
    return bit_set_npos;
}

inline size_t const_bit_set_operation::scan_lead(size_t offset, size_t max_len) const
{
    return scan_impl(offset, max_len, false);
}

inline size_t const_bit_set_operation::scan_zero(size_t offset, size_t max_len) const
{
    return scan_impl(offset, max_len, true);
}

} // namespace freelibcxx
