#pragma once
#include "freelibcxx/allocator.hpp"
#include "freelibcxx/assert.hpp"
#include "freelibcxx/utils.hpp"
#include <cstddef>
#include <utility>

namespace freelibcxx
{

/// A single-reader/single-writer ring buffer of objects T.
///
/// One storage slot is kept free as a sentinel, so a buffer constructed with
/// size N can hold at most N - 1 elements.  Objects are constructed when
/// written and destroyed when read (or when the buffer is destroyed).
template <typename T> class circular_buffer
{
  private:
    // TODO: Prevent false sharing
    size_t read_off_;

    T *buffer_;
    size_t length_;
    Allocator *allocator_;
    size_t write_off_;

  public:
    circular_buffer(Allocator *allocator, size_t size)
        : read_off_(0)
        , buffer_(nullptr)
        , length_(size == 0 ? 1 : size)
        , allocator_(allocator)
        , write_off_(0)
    {
        buffer_ = reinterpret_cast<T *>(allocator->allocate(length_ * sizeof(T), alignof(T)));
        CXXASSERT(buffer_ != nullptr);
    }

    ~circular_buffer()
    {
        destroy_all();
        free();
    }

    circular_buffer &operator=(const circular_buffer &rhs) = delete;

    circular_buffer(circular_buffer &&rhs) noexcept { move_from(rhs); }

    circular_buffer &operator=(circular_buffer &&rhs) noexcept
    {
        if (this == &rhs) [[unlikely]]
        {
            return *this;
        }
        destroy_all();
        free();
        move_from(rhs);
        return *this;
    }

    circular_buffer(const circular_buffer &rhs) = delete;

    bool write(const T &t) { return write(&t, 1) == 1; }

    size_t write(const T *t, size_t len)
    {
        if (buffer_ == nullptr) [[unlikely]]
        {
            return 0;
        }
        len = min(capacity_writeable(), len);
        for (size_t i = 0; i < len; i++)
        {
            new (buffer_ + write_off_) T(t[i]);
            write_off_++;
            if (write_off_ == length_)
            {
                write_off_ = 0;
            }
        }
        return len;
    }

    size_t capacity() const { return length_; }

    size_t capacity_writeable() const { return length_ == 0 ? 0 : length_ - 1 - capacity_readable(); }

    size_t capacity_readable() const
    {
        if (length_ == 0)
        {
            return 0;
        }
        return (write_off_ + length_ - read_off_) % length_;
    }

    bool full() const { return capacity_writeable() == 0; }

    bool empty() const { return capacity_readable() == 0; }

    bool last(T *t)
    {
        if (empty()) [[unlikely]]
        {
            return false;
        }
        const size_t index = (write_off_ + length_ - 1) % length_;
        *t = buffer_[index];
        return true;
    }

    bool read(T *t) { return read(t, 1) == 1; }

    size_t read(T *t, size_t size)
    {
        if (buffer_ == nullptr) [[unlikely]]
        {
            return 0;
        }
        size = min(capacity_readable(), size);
        for (size_t i = 0; i < size; i++)
        {
            t[i] = std::move(buffer_[read_off_]);
            buffer_[read_off_].~T();
            read_off_++;
            if (read_off_ == length_)
            {
                read_off_ = 0;
            }
        }
        return size;
    }

  private:
    void destroy_all() noexcept
    {
        if (buffer_ == nullptr || length_ == 0)
        {
            return;
        }
        while (capacity_readable() != 0)
        {
            buffer_[read_off_].~T();
            read_off_++;
            if (read_off_ == length_)
            {
                read_off_ = 0;
            }
        }
    }

    void free() noexcept
    {
        if (buffer_ != nullptr) [[likely]]
        {
            allocator_->deallocate(buffer_);
            buffer_ = nullptr;
        }
        length_ = 0;
        read_off_ = 0;
        write_off_ = 0;
    }

    void move_from(circular_buffer &rhs) noexcept
    {
        read_off_ = rhs.read_off_;
        buffer_ = rhs.buffer_;
        length_ = rhs.length_;
        allocator_ = rhs.allocator_;
        write_off_ = rhs.write_off_;

        rhs.buffer_ = nullptr;
        rhs.length_ = 0;
        rhs.read_off_ = 0;
        rhs.write_off_ = 0;
    }
};

} // namespace freelibcxx
