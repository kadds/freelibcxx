#pragma once
#include "freelibcxx/algorithm.hpp"
#include "freelibcxx/allocator.hpp"
#include "freelibcxx/hash.hpp"
#include "freelibcxx/iterator.hpp"
#include "freelibcxx/optional.hpp"
#include "freelibcxx/utils.hpp"
#include <type_traits>
#include <utility>

namespace freelibcxx
{

template <typename K> struct hash_set_pair
{
    using Key = K;
    K key;
    template <typename... Args>
    hash_set_pair(Args &&...args)
        : key(std::forward<Args>(args)...)
    {
    }
};

template <typename K, typename V> struct hash_map_pair : hash_set_pair<K>
{
    V value;
    template <typename... Args>
    hash_map_pair(K key, Args &&...args)
        : hash_set_pair<K>(key)
        , value(std::forward<Args>(args)...)
    {
    }
};

template <typename T>
concept hash_map_has_value = requires(T t) { t.value; };

template <typename P, typename hash_func> class base_hash_map
{
  public:
    struct node_t;
    struct entry;

    struct node_t
    {
        P content;
        node_t *next;
        P &operator*() { return content; }

        template <typename... Args>
        node_t(node_t *next, Args &&...args)
            : content(std::forward<Args>(args)...)
            , next(next) {};
    };

    struct entry
    {
        node_t *next;
        entry()
            : next(nullptr)
        {
        }
    };

  protected:
    template <typename M, typename NE> struct base_holder
    {
        M map;
        size_t bucket_index;
        size_t end_bucket_index;
        NE node;
        base_holder(M map, size_t bucket_index, size_t end_bucket_index, NE node)
            : map(map)
            , bucket_index(bucket_index)
            , end_bucket_index(end_bucket_index)
            , node(node)
        {
        }
        bool operator==(const base_holder &rhs) const
        {
            return map == rhs.map && bucket_index == rhs.bucket_index && end_bucket_index == rhs.end_bucket_index &&
                   node == rhs.node;
        }
        bool operator!=(const base_holder &rhs) const { return !operator==(rhs); }
    };

    template <typename H, typename E> struct value_fn
    {
        E operator()(H val) const { return &val.node->content; }
    };
    template <typename H> struct next_fn
    {
        H operator()(H val) const
        {
            H holder = val;
            if (holder.node == nullptr)
            {
                return holder;
            }
            if (holder.node->next != nullptr)
            {
                holder.node = holder.node->next;
                return holder;
            }
            holder.node = nullptr;
            for (++holder.bucket_index; holder.bucket_index < holder.end_bucket_index; ++holder.bucket_index)
            {
                auto *bucket = holder.map->bucket_at(holder.bucket_index);
                if (bucket->next != nullptr)
                {
                    holder.node = bucket->next;
                    break;
                }
            }
            return holder;
        }
    };

    using holder = base_holder<base_hash_map *, node_t *>;
    using const_holder = base_holder<const base_hash_map *, const node_t *>;
    using K = typename P::Key;

  public:
    using const_iterator =
        base_forward_iterator<const_holder, value_fn<const_holder, const P *>, next_fn<const_holder>>;
    using iterator = base_forward_iterator<holder, value_fn<holder, P *>, next_fn<holder>>;

    static constexpr size_t bucket_segment_bytes = 4096;
    static constexpr size_t buckets_per_segment = bucket_segment_bytes / sizeof(node_t *);

    class bucket_reservation
    {
        friend class base_hash_map;

      public:
        bucket_reservation() = default;
        bucket_reservation(const bucket_reservation &) = delete;
        bucket_reservation &operator=(const bucket_reservation &) = delete;
        bucket_reservation(bucket_reservation &&rhs) noexcept { move_from(rhs); }
        bucket_reservation &operator=(bucket_reservation &&rhs) noexcept
        {
            if (this != &rhs)
            {
                reset();
                move_from(rhs);
            }
            return *this;
        }
        ~bucket_reservation() { reset(); }

        size_t capacity() const { return capacity_; }

      private:
        Allocator *allocator_ = nullptr;
        entry **table_ = nullptr;
        size_t segment_count_ = 0;
        size_t capacity_ = 0;

        void reset() noexcept
        {
            if (table_ != nullptr)
            {
                for (size_t segment = 0; segment < segment_count_; segment++)
                    allocator_->DeleteArray(buckets_per_segment, table_[segment]);
                allocator_->DeleteArray(segment_count_, table_);
            }
            allocator_ = nullptr;
            table_ = nullptr;
            segment_count_ = 0;
            capacity_ = 0;
        }

        void move_from(bucket_reservation &rhs) noexcept
        {
            allocator_ = rhs.allocator_;
            table_ = rhs.table_;
            segment_count_ = rhs.segment_count_;
            capacity_ = rhs.capacity_;
            rhs.allocator_ = nullptr;
            rhs.table_ = nullptr;
            rhs.segment_count_ = 0;
            rhs.capacity_ = 0;
        }
    };

    base_hash_map(Allocator *allocator, size_t capacity)
        : size_(0)
        , table_(nullptr)
        , table_segment_count_(0)
        , cap_(0)
        , allocator_(allocator)
    {
        if (capacity != 0 && !recapacity(select_capacity(capacity))) [[unlikely]]
        {
            // Leave the map empty; the next insert retries the allocation.
        }
    }

    base_hash_map(Allocator *allocator, std::initializer_list<P> il)
        : base_hash_map(allocator, il.size())
    {
        for (auto e : il)
        {
            insert(std::move(e));
        }
    }

    explicit base_hash_map(Allocator *allocator)
        : base_hash_map(allocator, 0)
    {
    }

    ~base_hash_map() { free(); }

    base_hash_map(const base_hash_map &rhs) { copy(rhs); }

    base_hash_map(base_hash_map &&rhs) noexcept { move(std::move(rhs)); }

    base_hash_map &operator=(const base_hash_map &rhs)
    {
        if (&rhs == this)
            return *this;

        free();
        copy(rhs);
        return *this;
    }

    base_hash_map &operator=(base_hash_map &&rhs) noexcept
    {
        if (&rhs == this)
            return *this;

        free();
        move(std::move(rhs));
        return *this;
    }

    template <typename... Args> iterator insert(Args &&...args)
    {
        P content(std::forward<Args>(args)...);
        if (!ensure(size_ + 1) || table_ == nullptr) [[unlikely]]
        {
            return end();
        }

        const size_t hash = hash_key(content.key);
        node_t *previous = nullptr;
        auto *bucket = bucket_at(hash);
        for (node_t *node = bucket->next; node != nullptr; previous = node, node = node->next)
        {
            if (!(node->content.key == content.key))
            {
                continue;
            }
            // Replacing an existing key keeps the map unique.
            node_t *replacement = allocator_->New<node_t>(nullptr, std::move(content));
            if (replacement == nullptr) [[unlikely]]
            {
                return end();
            }
            replacement->next = node->next;
            if (previous != nullptr)
            {
                previous->next = replacement;
            }
            else
            {
                bucket->next = replacement;
            }
            allocator_->Delete(node);
            return iterator(holder(this, hash, cap_, replacement));
        }

        node_t *node = allocator_->New<node_t>(nullptr, std::move(content));
        if (node == nullptr) [[unlikely]]
        {
            return end();
        }
        node->next = bucket->next;
        bucket->next = node;
        size_++;
        return iterator(holder(this, hash, cap_, node));
    }

    bool has(const K &key) const { return find_node(key) != nullptr; }

    int key_count(const K &key) const
    {
        if (size_ == 0 || table_ == nullptr || cap_ == 0) [[unlikely]]
        {
            return 0;
        }
        const size_t hash = hash_key(key);
        int i = 0;
        for (const node_t *it = bucket_at(hash)->next; it != nullptr; it = it->next)
        {
            if (it->content.key == key)
                i++;
        }
        return i;
    }

    void remove(const K &key)
    {
        if (size_ == 0 || table_ == nullptr || cap_ == 0) [[unlikely]]
        {
            return;
        }
        size_t hash = hash_key(key);
        node_t *prev = nullptr;
        auto *bucket = bucket_at(hash);
        for (auto it = bucket->next; it != nullptr;)
        {
            if (it->content.key == key)
            {
                auto cur_node = it;
                it = it->next;

                if (prev) [[likely]]
                    prev->next = it;
                else
                    bucket->next = it;
                allocator_->Delete<>(cur_node);
                size_--;
                return;
            }
            prev = it;
            it = it->next;
        }
    }

    // Detach preserves the node allocation so a caller can reattach it
    // without performing another allocation. This is used by ownership
    // transactions whose rollback must remain infallible.
    node_t *detach(const K &key)
    {
        if (size_ == 0 || table_ == nullptr || cap_ == 0) [[unlikely]]
            return nullptr;
        const size_t hash = hash_key(key);
        node_t *previous = nullptr;
        auto *bucket = bucket_at(hash);
        for (auto *node = bucket->next; node != nullptr; node = node->next)
        {
            if (node->content.key != key)
            {
                previous = node;
                continue;
            }
            if (previous != nullptr)
                previous->next = node->next;
            else
                bucket->next = node->next;
            node->next = nullptr;
            size_--;
            return node;
        }
        return nullptr;
    }

    // Attach consumes a node previously returned by detach. It deliberately
    // does not grow the hash table: rollback paths must not allocate.
    bool attach(node_t *node)
    {
        if (node == nullptr || table_ == nullptr || cap_ == 0 || has(node->content.key))
            return false;
        const size_t hash = hash_key(node->content.key);
        auto *bucket = bucket_at(hash);
        node->next = bucket->next;
        bucket->next = node;
        size_++;
        return true;
    }

    void destroy_detached(node_t *node)
    {
        if (node != nullptr)
            allocator_->Delete<>(node);
    }

    size_t size() const { return size_; }

    void clear() noexcept
    {
        if (table_ == nullptr)
        {
            size_ = 0;
            return;
        }
        for (size_t i = 0; i < cap_; i++)
        {
            auto *bucket = bucket_at(i);
            for (auto it = bucket->next; it != nullptr;)
            {
                auto n = it;
                it = it->next;
                allocator_->Delete<>(n);
            }
            bucket->next = nullptr;
        }
        size_ = 0;
    }

    size_t capacity() const { return cap_; }

    /// Calculate the bucket capacity needed to hold new_count entries while
    /// preserving the map's load-factor policy. Callers may compute this while
    /// holding their own read lock, allocate a reservation without the map
    /// write lock, then retry commit if another writer grew the map meanwhile.
    size_t capacity_for_count(size_t new_count) const
    {
        if (cap_ != 0 && new_count < cap_ - cap_ / 4)
            return cap_;

        size_t minimum_capacity = max<size_t>(1, new_count);
        if (cap_ != 0)
            minimum_capacity = max(cap_ + 1, minimum_capacity);

        size_t required_capacity = select_capacity(minimum_capacity);
        if (new_count >= required_capacity - required_capacity / 4)
        {
            required_capacity = select_capacity(required_capacity + 1);
        }
        return required_capacity;
    }

    /// Allocate all bucket storage for a future growth without changing the
    /// live map. Every bucket segment is at most one page. This method must be
    /// called outside the lock protecting the map.
    bool prepare_capacity(size_t desired_capacity, bucket_reservation &reservation) const
    {
        reservation.reset();
        if (desired_capacity == 0)
            return true;
        reservation.allocator_ = allocator_;
        reservation.capacity_ = desired_capacity;
        reservation.segment_count_ =
            desired_capacity / buckets_per_segment + (desired_capacity % buckets_per_segment != 0);
        reservation.table_ = allocator_->NewArray<entry *>(reservation.segment_count_);
        if (reservation.table_ == nullptr)
        {
            reservation.reset();
            return false;
        }
        for (size_t segment = 0; segment < reservation.segment_count_; segment++)
        {
            reservation.table_[segment] = allocator_->NewArray<entry>(buckets_per_segment);
            if (reservation.table_[segment] != nullptr)
                continue;
            reservation.reset();
            return false;
        }
        return true;
    }

    /// Insert a caller-allocated node and publish prepared bucket storage when
    /// growth is needed. No allocation or deallocation occurs here. On false,
    /// the live map and node remain unchanged and the caller retains the node.
    bool insert_prepared(node_t *node, bucket_reservation &reservation)
    {
        if (node == nullptr || has(node->content.key))
            return false;
        const size_t required_capacity = capacity_for_count(size_ + 1);
        if (required_capacity > cap_)
        {
            if (reservation.table_ == nullptr || reservation.capacity_ < required_capacity)
                return false;
            for (size_t i = 0; i < cap_; i++)
            {
                for (auto it = bucket_at(i)->next; it != nullptr;)
                {
                    const size_t hash = hash_func()(it->content.key) & (reservation.capacity_ - 1);
                    auto next_node = it->next;
                    auto *bucket = &reservation.table_[hash / buckets_per_segment][hash % buckets_per_segment];
                    it->next = bucket->next;
                    bucket->next = it;
                    it = next_node;
                }
            }
            auto *old_table = table_;
            const size_t old_segment_count = table_segment_count_;
            const size_t old_capacity = cap_;
            table_ = reservation.table_;
            table_segment_count_ = reservation.segment_count_;
            cap_ = reservation.capacity_;
            reservation.table_ = old_table;
            reservation.segment_count_ = old_segment_count;
            reservation.capacity_ = old_capacity;
            reservation.allocator_ = allocator_;
        }
        const size_t hash = hash_key(node->content.key);
        auto *bucket = bucket_at(hash);
        node->next = bucket->next;
        bucket->next = node;
        size_++;
        return true;
    }

    iterator begin()
    {
        if (table_ == nullptr || size_ == 0) [[unlikely]]
        {
            return end();
        }
        for (size_t bucket_index = 0; bucket_index < cap_; ++bucket_index)
        {
            auto *node = bucket_at(bucket_index)->next;
            if (node != nullptr)
                return iterator(holder(this, bucket_index, cap_, node));
        }
        return end();
    }

    iterator end() { return iterator(holder(this, cap_, cap_, nullptr)); }

    const_iterator begin() const
    {
        if (table_ == nullptr || size_ == 0) [[unlikely]]
        {
            return end();
        }
        for (size_t bucket_index = 0; bucket_index < cap_; ++bucket_index)
        {
            const auto *node = bucket_at(bucket_index)->next;
            if (node != nullptr)
                return const_iterator(const_holder(this, bucket_index, cap_, node));
        }
        return end();
    }

    const_iterator end() const { return const_iterator(const_holder(this, cap_, cap_, nullptr)); }

  protected:
    size_t size_;
    entry **table_;
    size_t table_segment_count_;
    size_t cap_;
    Allocator *allocator_;

    entry *bucket_at(size_t index) { return &table_[index / buckets_per_segment][index % buckets_per_segment]; }

    const entry *bucket_at(size_t index) const
    {
        return &table_[index / buckets_per_segment][index % buckets_per_segment];
    }

    node_t *find_node(const K &key)
    {
        if (size_ == 0 || table_ == nullptr || cap_ == 0) [[unlikely]]
            return nullptr;
        const size_t hash = hash_key(key);
        for (node_t *it = bucket_at(hash)->next; it != nullptr; it = it->next)
        {
            if (it->content.key == key)
                return it;
        }
        return nullptr;
    }

    const node_t *find_node(const K &key) const
    {
        if (size_ == 0 || table_ == nullptr || cap_ == 0) [[unlikely]]
            return nullptr;
        const size_t hash = hash_key(key);
        for (const node_t *it = bucket_at(hash)->next; it != nullptr; it = it->next)
        {
            if (it->content.key == key)
                return it;
        }
        return nullptr;
    }

    bool recapacity(size_t new_capacity)
    {
        if (new_capacity == 0)
            new_capacity = 1;
        if (new_capacity == cap_) [[unlikely]]
        {
            return true;
        }
        const size_t new_segment_count = new_capacity / buckets_per_segment + (new_capacity % buckets_per_segment != 0);
        auto new_table = allocator_->NewArray<entry *>(new_segment_count);
        if (new_table == nullptr) [[unlikely]]
        {
            return false;
        }
        for (size_t segment = 0; segment < new_segment_count; segment++)
        {
            new_table[segment] = allocator_->NewArray<entry>(buckets_per_segment);
            if (new_table[segment] != nullptr)
                continue;
            for (size_t allocated = 0; allocated < segment; allocated++)
                allocator_->DeleteArray(buckets_per_segment, new_table[allocated]);
            allocator_->DeleteArray(new_segment_count, new_table);
            return false;
        }
        if (table_ != nullptr)
        {
            for (size_t i = 0; i < cap_; i++)
            {
                for (auto it = bucket_at(i)->next; it != nullptr;)
                {
                    size_t hash = hash_func()(it->content.key) & (new_capacity - 1);
                    auto next_it = it->next;
                    auto *new_bucket = &new_table[hash / buckets_per_segment][hash % buckets_per_segment];
                    auto next_node = new_bucket->next;
                    new_bucket->next = it;
                    it->next = next_node;
                    it = next_it;
                }
            }
            for (size_t segment = 0; segment < table_segment_count_; segment++)
                allocator_->DeleteArray(buckets_per_segment, table_[segment]);
            allocator_->DeleteArray(table_segment_count_, table_);
        }
        table_ = new_table;
        table_segment_count_ = new_segment_count;
        cap_ = new_capacity;
        return true;
    }

    size_t hash_key(const K &key) const
    {
        if (cap_ == 0) [[unlikely]]
            return 0;
        return hash_func()(key) & (cap_ - 1);
    }

    bool ensure(size_t new_count)
    {
        if (cap_ == 0) [[unlikely]]
        {
            return recapacity(select_capacity(max<size_t>(1, new_count)));
        }
        if (new_count >= cap_ - cap_ / 4)
        {
            return recapacity(select_capacity(max(cap_ + 1, new_count)));
        }
        return true;
    }

    void free() noexcept
    {
        if (table_ != nullptr)
        {
            clear();
            for (size_t segment = 0; segment < table_segment_count_; segment++)
                allocator_->DeleteArray(buckets_per_segment, table_[segment]);
            allocator_->DeleteArray(table_segment_count_, table_);
            table_ = nullptr;
            table_segment_count_ = 0;
        }
        size_ = 0;
        cap_ = 0;
    }

    void copy(const base_hash_map &rhs)
    {
        allocator_ = rhs.allocator_;
        size_ = 0;
        table_ = nullptr;
        table_segment_count_ = 0;
        cap_ = 0;
        if (rhs.size_ == 0) [[unlikely]]
        {
            return;
        }
        if (!recapacity(select_capacity(rhs.size_))) [[unlikely]]
        {
            return;
        }
        auto iter = rhs.begin();
        while (iter != rhs.end())
        {
            const P &v = *iter;
            insert(v);
            iter++;
        }
    }

    void move(base_hash_map &&rhs) noexcept
    {
        allocator_ = rhs.allocator_;
        table_ = rhs.table_;
        table_segment_count_ = rhs.table_segment_count_;
        size_ = rhs.size_;
        cap_ = rhs.cap_;
        rhs.table_ = nullptr;
        rhs.table_segment_count_ = 0;
        rhs.size_ = 0;
        rhs.cap_ = 0;
    }
};

template <typename K, typename V, typename hash_func = hasher<K>>
class hash_map : public base_hash_map<hash_map_pair<K, V>, hash_func>
{
  private:
    using Parent = base_hash_map<hash_map_pair<K, V>, hash_func>;

  public:
    using Parent::Parent;

    optional<V> get(const K &key) const
    {
        auto *node = this->find_node(key);
        if (node == nullptr) [[unlikely]]
        {
            return nullopt;
        }
        return node->content.value;
    }

    /// \warning The returned pointer is invalidated by insert/remove/clear.
    V *get_ref(const K &key) { return get_ptr(key); }

    const V *get_ref(const K &key) const { return get_ptr(key); }

    V *get_ptr(const K &key)
    {
        auto *node = this->find_node(key);
        if (node == nullptr) [[unlikely]]
        {
            return nullptr;
        }
        return &node->content.value;
    }

    const V *get_ptr(const K &key) const
    {
        auto *node = this->find_node(key);
        if (node == nullptr) [[unlikely]]
        {
            return nullptr;
        }
        return &node->content.value;
    }
};

template <typename K, typename hash_func = hasher<K>> class hash_set : public base_hash_map<hash_set_pair<K>, hash_func>
{
  private:
    using Parent = base_hash_map<hash_set_pair<K>, hash_func>;

  public:
    using Parent::Parent;
};

} // namespace freelibcxx
