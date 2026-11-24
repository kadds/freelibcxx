#pragma once
#include "freelibcxx/algorithm.hpp"
#include "freelibcxx/allocator.hpp"
#include "freelibcxx/assert.hpp"
#include "freelibcxx/iterator.hpp"
#include "freelibcxx/span.hpp"
#include "utils.hpp"
#include <cstddef>
#include <type_traits>
#include <utility>

namespace freelibcxx
{

/// A container like std::vector
template <typename E> class base_vector
{
    template <typename N> struct value_fn
    {
        N operator()(N val) const { return val; }
    };

    template <typename N> struct random_fn
    {
        N operator[](ptrdiff_t index) const { return val_ + index; }

        ptrdiff_t offset_of(N val) const { return val_ - val; }

        N val_;
        random_fn(N val)
            : val_(val)
        {
        }
    };

    using CE = const E *;
    using NE = E *;

  public:
    using const_iterator = base_random_access_iterator<CE, value_fn<CE>, random_fn<CE>>;
    using iterator = base_random_access_iterator<NE, value_fn<NE>, random_fn<NE>>;

    base_vector(Allocator *allocator)
        : buffer_(nullptr)
        , count_(0)
        , cap_(0)
        , allocator_(allocator)
    {
    }

    base_vector(Allocator *allocator, std::initializer_list<E> ilist)
        : base_vector(allocator)
    {
        if (!ensure(ilist.size()))
        {
            return;
        }
        size_t i = 0;
        for (const E &a : ilist)
        {
            new (buffer_ + i++) E(a);
        }
        count_ = i;
    }

    base_vector(const base_vector &rhs) { copy(rhs); }

    base_vector(base_vector &&rhs) noexcept { move(std::move(rhs)); }

    ~base_vector() { free(); }

    base_vector &operator=(const base_vector &rhs)
    {
        if (this == &rhs) [[unlikely]]
            return *this;
        free();
        copy(rhs);
        return *this;
    }

    base_vector &operator=(base_vector &&rhs) noexcept
    {
        if (this == &rhs) [[unlikely]]
            return *this;
        free();
        move(std::move(rhs));
        return *this;
    }

    template <typename... Args> iterator push_back(Args &&...args)
    {
        if (!ensure(count_ + 1)) [[unlikely]]
        {
            return end();
        }
        new (buffer_ + count_) E(std::forward<Args>(args)...);
        count_++;
        return iterator(buffer_ + count_ - 1);
    }

    template <typename... Args> iterator push_front(Args &&...args)
    {
        return insert_at(0, std::forward<Args>(args)...);
    }

    E pop_back()
    {
        CXXASSERT(count_ > 0);
        E e = std::move(buffer_[count_ - 1]);
        buffer_[count_ - 1].~E();
        count_--;
        return e;
    }

    E pop_front()
    {
        CXXASSERT(count_ > 0);
        E e = std::move(buffer_[0]);
        remove_at(0);
        return e;
    }

    E &back()
    {
        CXXASSERT(count_ > 0);
        return buffer_[count_ - 1];
    }
    E &front()
    {
        CXXASSERT(count_ > 0);
        return buffer_[0];
    }

    const E &back() const
    {
        CXXASSERT(count_ > 0);
        return buffer_[count_ - 1];
    }

    const E &front() const
    {
        CXXASSERT(count_ > 0);
        return buffer_[0];
    }

    ::freelibcxx::span<E> span() { return ::freelibcxx::span<E>(buffer_, count_); }

    ::freelibcxx::span<const E> cspan() const { return ::freelibcxx::span<const E>(buffer_, count_); }

    // insert before
    template <typename... Args> iterator insert_at(size_t index, Args &&...args)
    {
        CXXASSERT(index <= count_);
        if (index > count_) [[unlikely]]
        {
            return end();
        }

        // Inserting at the end must not build the temporary element that the
        // shifting algorithm uses below: it would move the old last element
        // out of the vector and then overwrite the temporary without
        // destroying it.
        if (index == count_)
        {
            if (!ensure(count_ + 1)) [[unlikely]]
            {
                return end();
            }
            new (buffer_ + count_) E(std::forward<Args>(args)...);
            count_++;
            return iterator(buffer_ + index);
        }

        if (!ensure(count_ + 1)) [[unlikely]]
        {
            return end();
        }

        if constexpr (std::is_nothrow_move_constructible_v<E>)
        {
            new (buffer_ + count_) E(std::move(buffer_[count_ - 1]));
        }
        else
        {
            new (buffer_ + count_) E(buffer_[count_ - 1]);
        }
        for (size_t i = count_ - 1; i > index; i--)
        {
            if constexpr (std::is_nothrow_move_assignable_v<E>)
            {
                buffer_[i] = std::move(buffer_[i - 1]);
            }
            else
            {
                buffer_[i] = buffer_[i - 1];
            }
        }
        buffer_[index].~E();

        new (buffer_ + index) E(std::forward<Args>(args)...);
        count_++;
        return iterator(buffer_ + index);
    }

    /// insert before iter
    template <typename... Args> iterator insert(iterator iter, Args &&...args)
    {
        size_t index = iter.get() - buffer_;
        return insert_at(index, std::forward<Args>(args)...);
    }

    /// remove at index
    iterator remove_at(size_t index)
    {
        remove_n_at(index, 1);
        return begin() + index;
    }

    /// remove current iter
    iterator remove(iterator iter)
    {
        size_t index = iter.get() - buffer_;
        return remove_at(index);
    }

    bool empty() const { return count_ == 0; }

    size_t size() const { return count_; }

    size_t capacity() const { return cap_; }

    const_iterator begin() const { return const_iterator(buffer_); }

    const_iterator end() const { return const_iterator(buffer_ + count_); }

    iterator begin() { return iterator(buffer_); }

    iterator end() { return iterator(buffer_ + count_); }

    E &at(size_t index)
    {
        CXXASSERT(index < count_);
        return buffer_[index];
    }

    const E &at(size_t index) const
    {
        CXXASSERT(index < count_);
        return buffer_[index];
    }

    E &operator[](size_t index) { return at(index); }

    const E &operator[](size_t index) const { return at(index); }

    void fitcapacity() { recapacity(count_); }

    void expand(size_t element_count, E &&val)
    {
        if (element_count <= count_) [[unlikely]]
            return;

        if (!ensure(element_count)) [[unlikely]]
        {
            return;
        }
        for (size_t i = count_; i < element_count; i++)
        {
            new (&buffer_[i]) E(val);
        }

        count_ = element_count;
    }

    void shrink(size_t element_count)
    {
        // Shrinking below size() would make recapacity() copy more elements
        // than the new allocation can hold.
        if (element_count < count_) [[unlikely]]
        {
            return;
        }
        recapacity(element_count);
    }

    void resize(size_t size, E &&val)
    {
        if (size < count_) [[unlikely]]
            truncate(size);
        else if (size == count_) [[unlikely]]
            return;
        else
            expand(size, std::move(val));
    }

    void truncate(size_t size)
    {
        CXXASSERT(size <= count_);
        if (size > count_) [[unlikely]]
        {
            return;
        }
        for (size_t i = size; i < count_; i++)
        {
            buffer_[i].~E();
        }
        count_ = size;
    }

    void remove_n_at(size_t index, size_t n)
    {
        CXXASSERT(index <= count_);
        CXXASSERT(n <= count_ - index);
        if (index > count_ || n > count_ - index) [[unlikely]]
        {
            return;
        }

        for (size_t i = index + n; i < count_; i++)
        {
            if constexpr (std::is_nothrow_move_assignable_v<E>)
            {
                buffer_[i - n] = std::move(buffer_[i]);
            }
            else
            {
                buffer_[i - n] = buffer_[i];
            }
        }

        // Destroy the trailing n elements (the old moved-from/copied-from
        // objects), not the same object n times.
        for (size_t i = count_ - n; i < count_; i++)
        {
            buffer_[i].~E();
        }

        count_ -= n;
    }

    /// remove the range [beg, end)
    iterator remove(iterator beg, iterator end)
    {
        size_t index = beg.get() - buffer_;
        size_t end_index = end.get() - buffer_;
        CXXASSERT(index <= end_index);
        CXXASSERT(end_index <= count_);
        remove_n_at(index, end_index - index);
        return begin() + index;
    }

    void clear() { truncate(0); }

    E *data() { return buffer_; }

    const E *data() const { return buffer_; }

    bool ensure(size_t new_cap)
    {
        if (new_cap <= cap_)
        {
            return true;
        }
        return recapacity(select_capacity(new_cap));
    }

  private:
    void free() noexcept
    {
        if (buffer_ != nullptr)
        {
            truncate(0);
            allocator_->deallocate(buffer_);
            buffer_ = nullptr;
        }
        count_ = 0;
        cap_ = 0;
    }

    void move(base_vector &&rhs) noexcept
    {
        buffer_ = rhs.buffer_;
        count_ = rhs.count_;
        cap_ = rhs.cap_;
        allocator_ = rhs.allocator_;
        rhs.buffer_ = nullptr;
        rhs.count_ = 0;
        rhs.cap_ = 0;
    }

    void copy(const base_vector &rhs)
    {
        count_ = 0;
        cap_ = 0;
        buffer_ = nullptr;
        allocator_ = rhs.allocator_;
        if (rhs.count_ == 0)
        {
            return;
        }
        buffer_ = reinterpret_cast<E *>(allocator_->allocate(rhs.count_ * sizeof(E), alignof(E)));
        if (buffer_ == nullptr) [[unlikely]]
        {
            return;
        }
        for (size_t i = 0; i < rhs.count_; i++)
        {
            new (buffer_ + i) E(rhs.buffer_[i]);
        }
        count_ = rhs.count_;
        cap_ = rhs.count_;
    }

    bool recapacity(size_t cap)
    {
        if (cap == cap_)
        {
            return true;
        }
        if (cap < count_) [[unlikely]]
        {
            return false;
        }

        E *buffer = nullptr;
        if (cap != 0)
        {
            buffer = reinterpret_cast<E *>(allocator_->allocate(cap * sizeof(E), alignof(E)));
            if (buffer == nullptr) [[unlikely]]
            {
                return false;
            }
        }

        for (size_t i = 0; i < count_; i++)
        {
            if constexpr (std::is_nothrow_move_constructible_v<E>)
            {
                new (buffer + i) E(std::move(buffer_[i]));
            }
            else
            {
                new (buffer + i) E(buffer_[i]);
            }
            buffer_[i].~E();
        }

        if (buffer_ != nullptr)
            allocator_->deallocate(buffer_);
        buffer_ = buffer;
        cap_ = cap;
        return true;
    }

  private:
    E *buffer_;
    size_t count_;
    size_t cap_;
    Allocator *allocator_;
};
template <typename T> using vector = base_vector<T>;

} // namespace freelibcxx
