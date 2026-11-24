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

  protected:
    template <typename CE, typename NE> struct base_holder
    {
        CE table;
        CE end_table;
        NE node;
        base_holder(CE table, CE end_table, NE node)
            : table(table)
            , end_table(end_table)
            , node(node)
        {
        }
        bool operator==(const base_holder &rhs) const
        {
            return table == rhs.table && end_table == rhs.end_table && node == rhs.node;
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
            for (;;)
            {
                holder.table++;
                if (holder.table == holder.end_table)
                {
                    break;
                }
                if (holder.table->next != nullptr)
                {
                    holder.node = holder.table->next;
                    break;
                }
            }
            return holder;
        }
    };

    using holder = base_holder<entry *, node_t *>;
    using const_holder = base_holder<const entry *, const node_t *>;
    using K = typename P::Key;

  public:
    using const_iterator =
        base_forward_iterator<const_holder, value_fn<const_holder, const P *>, next_fn<const_holder>>;
    using iterator = base_forward_iterator<holder, value_fn<holder, P *>, next_fn<holder>>;

    base_hash_map(Allocator *allocator, size_t capacity)
        : size_(0)
        , table_(nullptr)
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
        for (node_t *node = table_[hash].next; node != nullptr; previous = node, node = node->next)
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
                table_[hash].next = replacement;
            }
            allocator_->Delete(node);
            return iterator(holder(&table_[hash], table_ + cap_, replacement));
        }

        node_t *node = allocator_->New<node_t>(nullptr, std::move(content));
        if (node == nullptr) [[unlikely]]
        {
            return end();
        }
        node->next = table_[hash].next;
        table_[hash].next = node;
        size_++;
        return iterator(holder(&table_[hash], table_ + cap_, node));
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
        for (const node_t *it = table_[hash].next; it != nullptr; it = it->next)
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
        for (auto it = table_[hash].next; it != nullptr;)
        {
            if (it->content.key == key)
            {
                auto cur_node = it;
                it = it->next;

                if (prev) [[likely]]
                    prev->next = it;
                else
                    table_[hash].next = it;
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
        for (auto *node = table_[hash].next; node != nullptr; node = node->next)
        {
            if (node->content.key != key)
            {
                previous = node;
                continue;
            }
            if (previous != nullptr)
                previous->next = node->next;
            else
                table_[hash].next = node->next;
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
        node->next = table_[hash].next;
        table_[hash].next = node;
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
            for (auto it = table_[i].next; it != nullptr;)
            {
                auto n = it;
                it = it->next;
                allocator_->Delete<>(n);
            }
            table_[i].next = nullptr;
        }
        size_ = 0;
    }

    size_t capacity() const { return cap_; }

    iterator begin()
    {
        if (table_ == nullptr || size_ == 0) [[unlikely]]
        {
            return end();
        }
        const auto last = table_ + cap_;
        entry *table = table_;
        node_t *node = nullptr;
        for (; table != last; table++)
        {
            node = table->next;
            if (node != nullptr)
            {
                break;
            }
        }
        return iterator(holder(table, last, node));
    }

    iterator end() { return iterator(holder(table_ + cap_, table_ + cap_, nullptr)); }

    const_iterator begin() const
    {
        if (table_ == nullptr || size_ == 0) [[unlikely]]
        {
            return end();
        }
        const auto last = table_ + cap_;
        const entry *table = table_;
        const node_t *node = nullptr;
        for (; table != last; table++)
        {
            node = table->next;
            if (node != nullptr)
            {
                break;
            }
        }
        return const_iterator(const_holder(table, last, node));
    }

    const_iterator end() const { return const_iterator(const_holder(table_ + cap_, table_ + cap_, nullptr)); }

  protected:
    size_t size_;
    entry *table_;
    size_t cap_;
    Allocator *allocator_;

    node_t *find_node(const K &key)
    {
        if (size_ == 0 || table_ == nullptr || cap_ == 0) [[unlikely]]
            return nullptr;
        const size_t hash = hash_key(key);
        for (node_t *it = table_[hash].next; it != nullptr; it = it->next)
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
        for (const node_t *it = table_[hash].next; it != nullptr; it = it->next)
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
        auto new_table = allocator_->NewArray<entry>(new_capacity);
        if (new_table == nullptr) [[unlikely]]
        {
            return false;
        }
        if (table_ != nullptr)
        {
            for (size_t i = 0; i < cap_; i++)
            {
                for (auto it = table_[i].next; it != nullptr;)
                {
                    size_t hash = hash_func()(it->content.key) % new_capacity;
                    auto next_it = it->next;
                    auto next_node = new_table[hash].next;
                    new_table[hash].next = it;
                    it->next = next_node;
                    it = next_it;
                }
            }
            allocator_->DeleteArray(cap_, table_);
        }
        table_ = new_table;
        cap_ = new_capacity;
        return true;
    }

    size_t hash_key(const K &key) const
    {
        if (cap_ == 0) [[unlikely]]
            return 0;
        return hash_func()(key) % cap_;
    }

    bool ensure(size_t new_count)
    {
        if (cap_ == 0) [[unlikely]]
        {
            return recapacity(select_capacity(max<size_t>(1, new_count)));
        }
        if (new_count * 100 >= cap_ * 75)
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
            allocator_->DeleteArray(cap_, table_);
            table_ = nullptr;
        }
        size_ = 0;
        cap_ = 0;
    }

    void copy(const base_hash_map &rhs)
    {
        allocator_ = rhs.allocator_;
        size_ = 0;
        table_ = nullptr;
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
        size_ = rhs.size_;
        cap_ = rhs.cap_;
        rhs.table_ = nullptr;
        rhs.size_ = 0;
        rhs.cap_ = 0;
    }

  public:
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
