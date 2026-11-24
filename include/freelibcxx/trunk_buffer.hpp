#pragma once
#include "freelibcxx/allocator.hpp"
#include "freelibcxx/assert.hpp"
#include "freelibcxx/extern.hpp"
#include "freelibcxx/utils.hpp"
#include <cstddef>

namespace freelibcxx
{
/// A fixed ring of trunks.  Designed for one reader and one writer: write()
/// may be called by a single producer and read_buffer() by a single consumer.
/// The buffer returned by read_buffer() stays valid until the next call to
/// read_buffer() or destroy().
class trunk_buffer
{
  public:
    struct trunk
    {
        std::byte *buffer;
        size_t offset;
        size_t size;
        trunk *next;
    };
    enum class strategy
    {
        no_wait,
        discard,
        rewrite,
    };

  private:
    size_t trunk_size_;
    size_t max_trunk_count_;
    size_t trunk_count_;

    Allocator *node_allocator_;
    Allocator *allocator_;
    strategy full_strategy_;

    trunk *trunks_;
    size_t read_idx_;
    size_t write_idx_;

  public:
    trunk_buffer(size_t trunk_size, size_t max_trunk_count, strategy full_strategy, Allocator *list_node_allocator,
                 Allocator *trunk_allocator);

    ~trunk_buffer();

    trunk_buffer(const trunk_buffer &) = delete;
    trunk_buffer &operator=(const trunk_buffer &) = delete;

    size_t write(const std::byte *buffer, size_t size);

    std::byte *read_buffer(size_t *read_size);

  private:
    void advance_reader();
};

inline trunk_buffer::trunk_buffer(size_t trunk_size, size_t max_trunk_count, strategy full_strategy,
                                  Allocator *list_node_allocator, Allocator *trunk_allocator)
    : trunk_size_(trunk_size == 0 ? 1 : trunk_size)
    , max_trunk_count_(max_trunk_count == 0 ? 1 : max_trunk_count)
    , trunk_count_(0)
    , node_allocator_(list_node_allocator)
    , allocator_(trunk_allocator)
    , full_strategy_(full_strategy)
    , trunks_(nullptr)
    , read_idx_(0)
    , write_idx_(0)
{
    trunks_ = reinterpret_cast<trunk *>(node_allocator_->allocate(sizeof(trunk) * max_trunk_count_, alignof(trunk)));
    if (trunks_ == nullptr) [[unlikely]]
    {
        max_trunk_count_ = 0;
        return;
    }
    for (; trunk_count_ < max_trunk_count_; trunk_count_++)
    {
        trunk &t = trunks_[trunk_count_];
        t.buffer = reinterpret_cast<std::byte *>(allocator_->allocate(trunk_size_, 1));
        t.offset = 0;
        t.size = 0;
        t.next = nullptr;
        if (t.buffer == nullptr) [[unlikely]]
        {
            break;
        }
    }
    if (trunk_count_ == 0) [[unlikely]]
    {
        max_trunk_count_ = 0;
    }
}

inline trunk_buffer::~trunk_buffer()
{
    if (trunks_ == nullptr)
    {
        return;
    }
    for (size_t i = 0; i < trunk_count_; i++)
    {
        if (trunks_[i].buffer != nullptr)
        {
            allocator_->deallocate(trunks_[i].buffer);
        }
    }
    node_allocator_->deallocate(trunks_);
}

inline void trunk_buffer::advance_reader()
{
    while (read_idx_ != write_idx_ && trunks_[read_idx_].offset == trunks_[read_idx_].size)
    {
        read_idx_ = (read_idx_ + 1) % trunk_count_;
    }
}

inline size_t trunk_buffer::write(const std::byte *buffer, size_t size)
{
    if (trunk_count_ == 0 || size == 0) [[unlikely]]
    {
        return 0;
    }

    advance_reader();

    size_t written = 0;
    while (written < size)
    {
        trunk &current = trunks_[write_idx_];
        if (current.size == trunk_size_)
        {
            size_t next = (write_idx_ + 1) % trunk_count_;
            if (next == read_idx_)
            {
                if (full_strategy_ == strategy::no_wait) [[unlikely]]
                {
                    return written;
                }
                if (full_strategy_ == strategy::discard) [[unlikely]]
                {
                    return size;
                }
                // rewrite: drop the oldest trunk (including any unread data)
                read_idx_ = (read_idx_ + 1) % trunk_count_;
            }
            write_idx_ = (write_idx_ + 1) % trunk_count_;
            trunk &next_trunk = trunks_[write_idx_];
            next_trunk.offset = 0;
            next_trunk.size = 0;
        }

        trunk &target = trunks_[write_idx_];
        const size_t space = trunk_size_ - target.size;
        const size_t chunk = min(space, size - written);
        memcpy(target.buffer + target.size, buffer + written, chunk);
        target.size += chunk;
        written += chunk;
    }
    return written;
}

inline std::byte *trunk_buffer::read_buffer(size_t *read_size)
{
    if (trunk_count_ == 0) [[unlikely]]
    {
        *read_size = 0;
        return nullptr;
    }

    advance_reader();

    trunk &current = trunks_[read_idx_];
    if (current.offset == current.size)
    {
        *read_size = 0;
        return nullptr;
    }

    std::byte *buffer = current.buffer + current.offset;
    *read_size = current.size - current.offset;
    current.offset = current.size;
    return buffer;
}

} // namespace freelibcxx
