#pragma once
#include "freelibcxx/algorithm.hpp"
#include "freelibcxx/allocator.hpp"
#include "freelibcxx/assert.hpp"
#include "freelibcxx/extern.hpp"
#include "freelibcxx/formatter.hpp"
#include "freelibcxx/hash.hpp"
#include "freelibcxx/iterator.hpp"
#include "freelibcxx/span.hpp"
#include "freelibcxx/vector.hpp"
#include <cstddef>
#include <limits>
#include <type_traits>
#include <utility>

namespace freelibcxx
{

class string;

template <typename CE> class base_string_view
{
  private:
    template <typename U> friend class base_string_view;
    struct value_fn
    {
        CE *operator()(CE *val) { return val; }
    };
    struct random_fn
    {
        CE *operator[](ptrdiff_t index) { return val_ + index; }

        ptrdiff_t offset_of(CE *val) { return val_ - val; }

        CE *val_;
        random_fn(CE *val)
            : val_(val)
        {
        }
    };

  public:
    using iterator = base_random_access_iterator<CE *, value_fn, random_fn>;

    base_string_view()
        : ptr_(nullptr)
        , len_(0)
    {
    }
    base_string_view(CE *ptr, size_t len)
        : ptr_(ptr)
        , len_(len)
    {
    }
    // from cstr
    base_string_view(CE *ptr)
        : ptr_(ptr)
        , len_(strlen(ptr))
    {
    }

    base_string_view(::freelibcxx::span<CE> span)
        : ptr_(span.get())
        , len_(span.size())
    {
    }

    base_string_view(const base_string_view<CE> &rhs)
        : ptr_(rhs.ptr_)
        , len_(rhs.len_)
    {
    }

    template <typename U>
        requires std::is_same_v<CE, const char>
    base_string_view(const base_string_view<char> &rhs)
        : ptr_(rhs.ptr_)
        , len_(rhs.len_)
    {
    }

    CE *data() { return ptr_; }

    CE *data() const { return ptr_; }

    size_t size() const { return len_; }

    string to_string(Allocator *allocator) const;

    iterator begin() { return iterator(ptr_); }

    iterator end() { return iterator(ptr_ + len_); }

    CE &first()
    {
        CXXASSERT(len_ > 0);
        return ptr_[0];
    }

    CE &last()
    {
        CXXASSERT(len_ > 0);
        return ptr_[len_ - 1];
    }

    base_string_view substr(size_t pos, size_t len)
    {
        CXXASSERT(pos <= len_);
        CXXASSERT(len <= len_ - pos);
        return base_string_view(ptr_ + pos, len);
    }

    base_string_view substr(size_t pos)
    {
        CXXASSERT(pos <= len_);
        size_t len = len_ - pos;
        return base_string_view(ptr_ + pos, len);
    }

    template <size_t N> size_t split_n(char c, base_string_view views[N]);

    vector<base_string_view<CE>> split(char c, Allocator *vec_allocator);

    optional<int> to_int(int base = 10)
    {
        auto s = span();
        return str2int(s, base);
    }
    optional<unsigned int> to_uint(int base = 10)
    {
        auto s = span();
        return str2uint(s, base);
    }
    optional<int64_t> to_int64(int base = 10)
    {
        auto s = span();
        return str2int64(s, base);
    }
    optional<uint64_t> to_uint64(int base = 10)
    {
        auto s = span();
        return str2uint64(s, base);
    }

    bool operator==(const string &rhs) const;
    bool operator==(const base_string_view &rhs) const
    {
        if (len_ != rhs.len_)
        {
            return false;
        }
        if (len_ == 0)
        {
            return true;
        }
        return detail::memory_intrinsic_compare(ptr_, rhs.ptr_, len_) == 0;
    }

    bool operator==(const char *rhs) const
    {
        if (rhs == nullptr) [[unlikely]]
        {
            return size() == 0;
        }
        size_t len = strlen(rhs);
        if (len != len_)
        {
            return false;
        }
        return detail::memory_intrinsic_compare(ptr_, rhs, len) == 0;
    }

    bool operator!=(const string &rhs) const { return !operator==(rhs); }
    bool operator!=(const base_string_view &rhs) const { return !operator==(rhs); }
    bool operator!=(const char *rhs) const { return !operator==(rhs); }

    CE operator[](size_t index) const
    {
        CXXASSERT(index < len_);
        return ptr_[index];
    }

    CE &operator[](size_t index)
    {
        CXXASSERT(index < len_);
        return ptr_[index];
    }

    ::freelibcxx::span<CE> span() const { return ::freelibcxx::span<CE>(ptr_, len_); }

    iterator find(char ch);
    iterator rfind(char ch);

    // find substring in string_view
    iterator find_substr(base_string_view<const char> str);

    // find last substring in string_view
    iterator rfind_substr(base_string_view<const char> str);

    template <typename F = decltype(is_space)> base_string_view trim_begin(F f = is_space)
    {
        auto ptr = ptr_;
        auto len = len_;
        while (len > 0)
        {
            if (!f(*ptr))
            {
                break;
            }
            len--;
            ptr++;
        }
        return base_string_view(ptr, len);
    }

    template <typename F = decltype(is_space)> base_string_view trim_end(F f = is_space)
    {
        auto ptr = ptr_;
        auto len = len_;
        while (len > 0)
        {
            if (!f(ptr[len - 1]))
            {
                break;
            }
            len--;
        }
        return base_string_view(ptr, len);
    }

    template <typename F = decltype(is_space)> base_string_view trim(F f = is_space)
    {
        return trim_begin(f).trim_end(f);
    }

  private:
    //  Brute Force matching
    iterator strstr(base_string_view<const char> str);

    //  Brute Force matching from right side
    iterator rstrstr(base_string_view<const char> str);

  private:
    CE *ptr_;
    size_t len_;
};

using string_view = base_string_view<char>;
using const_string_view = base_string_view<const char>;

class string
{
  private:
    template <typename N> struct value_fn
    {
        N operator()(N val) { return val; }
    };

    template <typename N> struct random_fn
    {
        N operator[](ptrdiff_t index) { return val_ + index; }

        ptrdiff_t offset_of(N val) { return val_ - val; }

        N val_;
        random_fn(N val)
            : val_(val)
        {
        }
    };

    using CE = const char *;
    using NE = char *;

  public:
    using const_iterator = base_random_access_iterator<CE, value_fn<CE>, random_fn<CE>>;
    using iterator = base_random_access_iterator<NE, value_fn<NE>, random_fn<NE>>;

    string(const string &rhs) { copy(rhs); }

    string(string &&rhs) noexcept { move(std::move(rhs)); }

    ///\brief init empty string ""
    string(Allocator *allocator);

    ///\brief init from char array
    /// no_shared
    string(Allocator *allocator, const char *str, int len = -1) { init(allocator, str, len); }

    ///\brief init from char array lit
    /// readonly & shared
    static string from_cstr(const char *str)
    {
        string s(nullptr);
        s.init_lit(str, strlen(str));
        return s;
    }

    string(const_string_view view) { init_lit(view.data(), view.size()); }

    string(string_view view) { init_lit(view.data(), view.size()); }

    ~string() { free(); }

    string &operator=(const string &rhs);

    string &operator=(string &&rhs) noexcept;

    size_t size() const
    {
        if (is_sso()) [[likely]]
        {
            return stack_.size();
        }
        else
        {
            return heap_.size();
        }
    }

    size_t capacity() const
    {
        if (is_sso()) [[likely]]
        {
            return stack_.cap();
        }
        else
        {
            return heap_.cap();
        }
    }

    iterator begin() { return iterator(data()); }

    iterator end() { return iterator(data() + size()); }

    const_iterator begin() const { return const_iterator(data()); }

    const_iterator end() const { return const_iterator(data() + size()); }

    string_view view()
    {
        CXXASSERT(!is_shared());
        return string_view(data(), size());
    }

    const_string_view view() const { return const_string_view(data(), size()); }

    const_string_view const_view() const { return const_string_view(data(), size()); }

    const_string_view substr(size_t pos, size_t len) const { return view().substr(pos, len); }

    ::freelibcxx::span<const char> span() const { return ::freelibcxx::span(data(), size()); }

    ::freelibcxx::span<char> span()
    {
        CXXASSERT(!is_shared());
        return ::freelibcxx::span(data(), size());
    }

    bool is_shared() const
    {
        if (is_sso()) [[likely]]
        {
            return false;
        }
        else
        {
            return heap_.allocator() == nullptr;
        }
    }

    char *data()
    {
        CXXASSERT(!is_shared());
        if (is_sso()) [[likely]]
        {
            return stack_.buffer();
        }
        else
        {
            return heap_.buffer();
        }
    }
    const char *cdata() const { return data(); }

    const char *data() const
    {
        if (is_sso()) [[likely]]
        {
            return stack_.buffer();
        }
        else
        {
            return heap_.buffer();
        }
    }

    void append(const string &rhs) { append_buffer(rhs.data(), rhs.size()); }

    void append_buffer(const char *buf, size_t length);

    void append_string_view(const_string_view sv) { append_buffer(sv.data(), sv.size()); }

    void push_back(char ch);

    char pop_back();
    char pop_front();

    void remove_at(size_t index, size_t end_index)
    {
        CXXASSERT(index <= end_index);
        CXXASSERT(end_index <= size());
        if (index > end_index || end_index > size())
        {
            return;
        }
        remove_n(index, end_index - index);
    }
    void remove_n(size_t index, size_t chars);

    void remove(iterator beg, iterator end)
    {
        size_t index = beg.get() - data();
        size_t index_end = end.get() - data();
        remove_at(index, index_end);
    }

    char at(size_t index) const
    {
        CXXASSERT(index < size());
        return data()[index];
    }

    const_iterator find(char ch) const
    {
        auto v = view();
        auto iter = v.find(ch);
        return begin() + (iter - v.begin());
    }

    const_iterator rfind(char ch) const
    {
        auto v = view();
        auto iter = v.rfind(ch);
        return begin() + (iter - v.begin());
    }

    string &operator+=(const string &rhs)
    {
        append(rhs);
        return *this;
    }
    string &operator+=(const char *rhs)
    {
        append_buffer(rhs, (size_t)strlen(rhs));
        return *this;
    }
    string &operator+=(char ch)
    {
        append_buffer(&ch, 1);
        return *this;
    }

    bool operator==(const string &rhs) const;
    bool operator==(const char *rhs) const;
    bool operator==(const_string_view rhs) const
    {
        auto lhs = const_view();
        if (lhs.size() != rhs.size())
            return false;
        return lhs.size() == 0 || detail::memory_intrinsic_compare(lhs.data(), rhs.data(), lhs.size()) == 0;
    }

    bool operator!=(const string &rhs) const { return !operator==(rhs); }
    bool operator!=(const char *rhs) const { return !operator==(rhs); }
    bool operator!=(const_string_view rhs) const { return !operator==(rhs); }

    void clear() { resize(0); }
    void resize(size_t size);

    bool ensure(size_t cap);

    void insert(iterator iter, const char *buf, size_t len) { insert_at(iter - begin(), buf, len); }

    void insert_at(size_t index, const char *buf, size_t len);

    void from_int(int val, int base = 10)
    {
        char buf[16];
        ::freelibcxx::span<char> span(buf, sizeof(buf));
        int len = int2str(span, val, base).value_or(0);
        append_buffer(buf, len);
    }

    void from_uint(unsigned int val, int base = 10)
    {
        char buf[16];
        ::freelibcxx::span<char> span(buf, sizeof(buf));
        int len = uint2str(span, val, base).value_or(0);
        append_buffer(buf, len);
    }

    void from_int64(int64_t val, int base = 10)
    {
        char buf[32];
        ::freelibcxx::span<char> span(buf, sizeof(buf));
        int len = int642str(span, val, base).value_or(0);
        append_buffer(buf, len);
    }

    void from_uint64(uint64_t val, int base = 10)
    {
        char buf[32];
        ::freelibcxx::span<char> span(buf, sizeof(buf));
        int len = uint642str(span, val, base).value_or(0);
        append_buffer(buf, len);
    }

    // replace all 'source' substring to 'target'
    string replace(const_string_view source, const_string_view target) const
    {
        return replace_n(source, target, std::numeric_limits<size_t>::max());
    }

    string replace_n(const_string_view source, const_string_view target, size_t n) const;

  private:
    // little endian machine
    //      0x0
    // |-----------------|---------------|
    // |  count(63)      |  char(64) 8   |
    // | flag_shared(1)  |               |
    // |-----------------|---------------|
    // | buffer(64)     |  char(64) 8    |
    // |----------------|----------------|
    // | cap(63)        |  char(56) 7    |
    // | none(1)        |   count(5)     |
    // |----------------|----------------|
    // |  flag_type(1)0 |  flag_type(1)1 |
    // |  allocator(63) |  allocator(63) |
    // |----------------|----------------|
    // 0x1F

    struct heap_t
    {
        size_t size_;
        char *buffer_;
        size_t cap_;
        Allocator *allocator_;
        size_t size() const { return size_; }
        void set_size(size_t c) { size_ = c; };

        size_t cap() const { return cap_; }
        void set_cap(size_t c) { cap_ = c; }

        char *buffer() { return buffer_; }
        const char *buffer() const { return buffer_; }
        void set_buffer(char *b) { buffer_ = b; }

        Allocator *allocator() const { return allocator_; }
        void set_allocator(Allocator *a)
        {
            CXXASSERT((reinterpret_cast<uintptr_t>(a) & 0x1) == 0); // bit 0
            allocator_ = a;
        }
        void init()
        {
            size_ = 0;
            buffer_ = nullptr;
            cap_ = 0;
            allocator_ = 0;
        }
    };

    struct stack_t
    {
        char data_[24];
        Allocator *allocator_;

      public:
        size_t size() const { return cap() - static_cast<uint8_t>(data_[23]); }
        void set_size(size_t c)
        {
            CXXASSERT(c <= cap());
            data_[23] = static_cast<uint8_t>(cap() - c);
        }
        size_t cap() const { return 23; }
        char *buffer() { return data_; }
        const char *buffer() const { return data_; }

        Allocator *allocator() const
        {
            return reinterpret_cast<Allocator *>(reinterpret_cast<uintptr_t>(allocator_) & ~0x1);
        }
        void set_allocator(Allocator *alc)
        {
            allocator_ = reinterpret_cast<Allocator *>(reinterpret_cast<uintptr_t>(alc) | 0x1);
        }

        bool is_stack() const { return reinterpret_cast<uintptr_t>(allocator_) & 0x1; }
        void init()
        {
            allocator_ = 0;
            set_size(0);
        }
    };
    union
    {
        stack_t stack_;
        heap_t heap_;
    };

    static_assert(sizeof(stack_t) == sizeof(heap_t));

  private:
    void free() noexcept;

    void copy(const string &rhs);

    void move(string &&rhs) noexcept;

    void init(Allocator *allocator, const char *str, int len = -1);

    void init_lit(const char *str, size_t len);

    char *buffer_impl() { return is_sso() ? stack_.buffer() : heap_.buffer(); }
    const char *buffer_impl() const { return is_sso() ? stack_.buffer() : heap_.buffer(); }
    Allocator *current_allocator() const { return is_sso() ? stack_.allocator() : heap_.allocator(); }
    void set_size(size_t size)
    {
        if (is_sso())
        {
            stack_.set_size(size);
        }
        else
        {
            heap_.set_size(size);
        }
    }

  private:
    bool is_sso() const { return stack_.is_stack(); }
};

template <typename CE> typename base_string_view<CE>::iterator base_string_view<CE>::find(char ch)
{
    iterator beg = begin();
    iterator e = end();
    while (beg != e)
    {
        if (*beg == ch)
        {
            return beg;
        }
        beg++;
    }
    return e;
    // TODO: make strchr faster
}

template <typename CE> typename base_string_view<CE>::iterator base_string_view<CE>::rfind(char ch)
{
    if (len_ == 0) [[unlikely]]
    {
        return end();
    }
    iterator beg = begin();
    iterator e = end();
    do
    {
        e--;
        if (*e == ch)
        {
            return e;
        }
    } while (beg != e);
    return end();
}

template <typename CE> typename base_string_view<CE>::iterator base_string_view<CE>::find_substr(const_string_view str)
{
    size_t n = len_;
    size_t m = str.len_;
    if (n < m) [[unlikely]]
    {
        return end();
    }
    if (m == 0) [[unlikely]]
    {
        return begin();
    }
    if (m == 1) [[unlikely]]
    {
        return find(str[0]);
    }

    if (m <= 5) [[likely]]
    {
        return strstr(str);
    }

    // Rabin-Karp Algorithm
    constexpr uint64_t P = 16777619;
    const char *haystack = ptr_;
    const char *needle = str.ptr_;

    size_t hash_m = 0;
    size_t hash_n = 0;
    size_t pow = 1;
    size_t q = P;

    size_t i = 0;
    for (; i < m; i++)
    {
        hash_m = hash_m * P + needle[i];
        hash_n = hash_n * P + haystack[i];
    }
    if (hash_m == hash_n)
    {
        if (substr(i - m, m) == str)
        {
            return begin() + i - m;
        }
    }

    for (size_t j = m; j > 0; j >>= 1)
    {
        if (j & 0x1)
        {
            pow *= q;
        }
        q *= q;
    }

    while (i < n)
    {
        size_t v = i - m;
        hash_n *= P;
        hash_n += haystack[i];
        hash_n -= pow * haystack[v];
        i++;
        v++;
        if (hash_m == hash_n)
        {
            if (substr(v, m) == str)
            {
                return begin() + v;
            }
        }
    }
    return end();
}

template <typename CE> typename base_string_view<CE>::iterator base_string_view<CE>::rfind_substr(const_string_view str)
{
    size_t n = len_;
    size_t m = str.len_;
    if (n < m) [[unlikely]]
    {
        return end();
    }
    if (m == 0) [[unlikely]]
    {
        return begin();
    }

    // rstrstr() is a straightforward backward search, which keeps the
    // boundary handling simple.  The previous Rabin-Karp branch computed a
    // window index of SIZE_MAX for a match ending exactly at the end of the
    // view.
    return rstrstr(str);
}

template <typename CE> typename base_string_view<CE>::iterator base_string_view<CE>::strstr(const_string_view str)
{
    size_t n = len_;
    size_t m = str.len_;
    const char *haystack = ptr_;
    const char *needle = str.ptr_;
    for (size_t i = 0; i + m <= n; i++)
    {
        bool found = true;
        for (size_t j = 0; j < m; j++)
        {
            if (haystack[i + j] != needle[j])
            {
                found = false;
                break;
            }
        }

        if (found) [[unlikely]]
        {
            return begin() + i;
        }
    }

    return end();
}

template <typename CE> typename base_string_view<CE>::iterator base_string_view<CE>::rstrstr(const_string_view str)
{
    const size_t n = len_;
    const size_t m = str.len_;
    if (m == 0)
    {
        return begin();
    }
    if (n < m)
    {
        return end();
    }

    const char *haystack = ptr_;
    const char *needle = str.ptr_;
    size_t pos = n - m + 1;
    while (pos-- > 0)
    {
        bool found = true;
        for (size_t j = 0; j < m; j++)
        {
            if (haystack[pos + j] != needle[j])
            {
                found = false;
                break;
            }
        }
        if (found) [[unlikely]]
        {
            return begin() + pos;
        }
    }

    return end();
}

template <typename CE> template <size_t N> size_t base_string_view<CE>::split_n(char c, base_string_view views[N])
{
    static_assert(N > 0, "split_n needs at least one output slot");

    if (len_ == 0)
    {
        return 0;
    }

    // Similar to Go's strings.SplitN: at most N fields, and the last field
    // receives the unsplit remainder.
    size_t count = 0;
    size_t start = 0;
    while (count + 1 < N)
    {
        auto rest = substr(start);
        auto it = rest.find(c);
        if (it == rest.end())
        {
            break;
        }
        const size_t offset = static_cast<size_t>(it - rest.begin());
        views[count++] = rest.substr(0, offset);
        start += offset + 1;
    }
    views[count++] = substr(start);
    return count;
}

template <typename CE> vector<base_string_view<CE>> base_string_view<CE>::split(char c, Allocator *vec_allocator)
{
    vector<base_string_view<CE>> vec(vec_allocator);
    auto iter = begin();
    const auto e = end();
    base_string_view sv = *this;
    while (iter != e)
    {
        sv = sv.substr(iter - sv.begin());
        auto new_iter = sv.find(c);
        vec.push_back(sv.substr(0, new_iter - sv.begin()));
        if (new_iter == e)
        {
            return vec;
        }
        iter = new_iter + 1;
    }
    if (sv.size() > 0)
    {
        vec.push_back(sv.substr(sv.size() - 1, 0));
    }
    return vec;
}

template <typename CE> string base_string_view<CE>::to_string(Allocator *allocator) const
{
    return string(allocator, ptr_, len_);
}

template <typename CE> bool base_string_view<CE>::operator==(const string &rhs) const
{
    return operator==(rhs.const_view());
}

// string impl

inline string::string(Allocator *allocator)
{
    stack_.init();
    stack_.set_allocator(allocator);
    stack_.buffer()[0] = 0;
}

inline string &string::operator=(const string &rhs)
{
    if (this == &rhs)
        return *this;
    free();
    copy(rhs);
    return *this;
}

inline string &string::operator=(string &&rhs) noexcept
{
    if (this == &rhs)
        return *this;
    free();
    move(std::move(rhs));
    return *this;
}

inline void string::append_buffer(const char *buf, size_t length)
{
    if (length == 0)
    {
        return;
    }
    insert_at(size(), buf, length);
}

inline void string::push_back(char ch) { append_buffer(&ch, 1); }

inline char string::pop_back()
{
    const size_t length = size();
    CXXASSERT(length > 0);
    if (length == 0) [[unlikely]]
    {
        return 0;
    }
    char c = buffer_impl()[length - 1];
    remove_n(length - 1, 1);
    return c;
}

inline char string::pop_front()
{
    const size_t length = size();
    CXXASSERT(length > 0);
    if (length == 0) [[unlikely]]
    {
        return 0;
    }
    char c = buffer_impl()[0];
    remove_n(0, 1);
    return c;
}

inline void string::remove_n(size_t index, size_t chars)
{
    CXXASSERT(!is_shared());
    if (is_shared()) [[unlikely]]
    {
        return;
    }
    const size_t s = size();
    CXXASSERT(index <= s);
    CXXASSERT(chars <= s - index);
    if (index > s || chars > s - index || chars == 0) [[unlikely]]
    {
        return;
    }

    const size_t new_size = s - chars;
    char *buf = buffer_impl();
    detail::memory_intrinsic_move(buf + index, buf + index + chars, new_size - index);
    set_size(new_size);
    buf[new_size] = 0;
}

inline bool string::operator==(const string &rhs) const
{
    if (&rhs == this) [[likely]]
        return true;
    size_t lc = size();
    size_t rc = rhs.size();
    if (lc != rc)
    {
        return false;
    }
    if (lc == 0)
    {
        return true;
    }
    const char *l = data();
    const char *r = rhs.data();
    return detail::memory_intrinsic_compare(l, r, lc) == 0;
}

inline bool string::operator==(const char *rhs) const
{
    size_t len = strlen(rhs);
    if (len != size())
    {
        return false;
    }
    if (len == 0)
    {
        return true;
    }
    return detail::memory_intrinsic_compare(data(), rhs, len) == 0;
}

inline void string::resize(size_t size)
{
    CXXASSERT(!is_shared());
    if (is_shared()) [[unlikely]]
    {
        return;
    }
    if (size == static_cast<size_t>(-1)) [[unlikely]]
    {
        return;
    }
    if (!ensure(size + 1)) [[unlikely]]
    {
        return;
    }

    const size_t old_size = this->size();
    char *buf = buffer_impl();
    if (buf == nullptr) [[unlikely]]
    {
        // A moved-from heap string has no storage but is still a valid empty
        // string; resizing to zero must not write through the null buffer.
        CXXASSERT(size == 0);
        set_size(0);
        return;
    }
    if (size > old_size)
    {
        memset(buf + old_size, 0, size - old_size);
    }
    set_size(size);
    buf[size] = 0;
}

inline void string::insert_at(size_t index, const char *buf, size_t len)
{
    CXXASSERT(!is_shared());
    if (is_shared() || len == 0 || buf == nullptr) [[unlikely]]
    {
        return;
    }

    const size_t s = size();
    CXXASSERT(index <= s);
    CXXASSERT(len <= static_cast<size_t>(-1) - s);
    if (index > s || len > static_cast<size_t>(-1) - s) [[unlikely]]
    {
        return;
    }
    const size_t total_size = s + len;
    if (total_size == static_cast<size_t>(-1)) [[unlikely]]
    {
        return;
    }

    // If the source aliases this string's storage, snapshot it before
    // ensure() can reallocate (and before the shift below overwrites it).
    char *old_buf = buffer_impl();
    char local[128];
    char *allocated = nullptr;
    Allocator *temp_allocator = nullptr;
    const char *src = buf;
    if (old_buf != nullptr && buf >= old_buf && buf < old_buf + s)
    {
        if (len <= sizeof(local))
        {
            detail::memory_intrinsic_copy(local, buf, len);
            src = local;
        }
        else
        {
            temp_allocator = current_allocator();
            CXXASSERT(temp_allocator != nullptr);
            if (temp_allocator == nullptr) [[unlikely]]
            {
                return;
            }
            allocated = reinterpret_cast<char *>(temp_allocator->allocate(len, 1));
            if (allocated == nullptr) [[unlikely]]
            {
                return;
            }
            detail::memory_intrinsic_copy(allocated, buf, len);
            src = allocated;
        }
    }

    if (!ensure(total_size + 1)) [[unlikely]]
    {
        if (allocated != nullptr)
        {
            temp_allocator->deallocate(allocated);
        }
        return;
    }

    char *b = buffer_impl();
    detail::memory_intrinsic_move(b + index + len, b + index, s - index);
    detail::memory_intrinsic_copy(b + index, src, len);
    b[total_size] = 0;
    set_size(total_size);

    if (allocated != nullptr)
    {
        temp_allocator->deallocate(allocated);
    }
}

inline bool string::ensure(size_t cap)
{
    if (is_shared()) [[unlikely]]
    {
        return false;
    }

    constexpr size_t sso_bytes = sizeof(stack_t::data_);

    if (is_sso()) [[likely]]
    {
        if (cap <= sso_bytes)
        {
            return true;
        }
        Allocator *allocator = stack_.allocator();
        if (allocator == nullptr) [[unlikely]]
        {
            return false;
        }
        const size_t new_cap = select_capacity(cap) - 1;
        char *buf = reinterpret_cast<char *>(allocator->allocate(new_cap + 1, 1));
        if (buf == nullptr) [[unlikely]]
        {
            return false;
        }
        const size_t old_size = stack_.size();
        detail::memory_intrinsic_copy(buf, stack_.buffer(), old_size + 1);
        heap_.set_allocator(allocator);
        heap_.set_buffer(buf);
        heap_.set_size(old_size);
        heap_.set_cap(new_cap);
        return true;
    }

    if (cap <= heap_.cap() + 1)
    {
        return true;
    }
    Allocator *allocator = heap_.allocator();
    if (allocator == nullptr) [[unlikely]]
    {
        return false;
    }
    const size_t new_cap = select_capacity(cap) - 1;
    char *buf = reinterpret_cast<char *>(allocator->allocate(new_cap + 1, 1));
    if (buf == nullptr) [[unlikely]]
    {
        return false;
    }
    const size_t old_size = heap_.size();
    if (old_size != 0)
    {
        detail::memory_intrinsic_copy(buf, heap_.buffer(), old_size);
    }
    buf[old_size] = 0;
    if (heap_.buffer() != nullptr)
    {
        allocator->deallocate(heap_.buffer());
    }
    heap_.set_buffer(buf);
    heap_.set_cap(new_cap);
    return true;
}

inline void string::free() noexcept
{
    if (is_sso()) [[likely]]
    {
        stack_.set_size(0);
        stack_.buffer()[0] = 0;
    }
    else
    {
        if (heap_.buffer() != nullptr)
        {
            Allocator *allocator = heap_.allocator();
            if (allocator != nullptr)
            {
                allocator->deallocate(heap_.buffer());
            }
            heap_.set_buffer(nullptr);
        }
        heap_.set_size(0);
        heap_.set_cap(0);
    }
}

inline void string::copy(const string &rhs)
{
    if (rhs.is_sso()) [[likely]]
    {
        stack_ = rhs.stack_;
        return;
    }

    Allocator *allocator = rhs.heap_.allocator();
    if (allocator == nullptr) [[unlikely]]
    {
        // Shared (literal / view) string: keep it shared.  A copy of a
        // shared string stays read-only, which is intentional.
        heap_.init();
        heap_.set_allocator(nullptr);
        heap_.set_buffer(const_cast<char *>(rhs.heap_.buffer()));
        heap_.set_size(rhs.heap_.size());
        heap_.set_cap(rhs.heap_.cap());
        return;
    }

    stack_.init();
    stack_.set_allocator(allocator);
    stack_.buffer()[0] = 0;
    const size_t rhs_size = rhs.heap_.size();
    if (rhs_size != 0)
    {
        append_buffer(rhs.heap_.buffer(), rhs_size);
    }
}

inline void string::move(string &&rhs) noexcept
{
    if (rhs.is_sso()) [[likely]]
    {
        stack_ = rhs.stack_;
        rhs.stack_.set_size(0);
        rhs.stack_.buffer()[0] = 0;
    }
    else
    {
        heap_ = rhs.heap_;
        rhs.heap_.set_size(0);
        rhs.heap_.set_buffer(nullptr);
        rhs.heap_.set_cap(0);
    }
}

inline void string::init(Allocator *allocator, const char *str, int len)
{
    const size_t length = str == nullptr ? 0 : (len < 0 ? strlen(str) : static_cast<size_t>(len));

    stack_.init();
    stack_.set_allocator(allocator);
    stack_.buffer()[0] = 0;

    if (length != 0)
    {
        CXXASSERT(str != nullptr);
        append_buffer(str, length);
    }
}

inline void string::init_lit(const char *str, size_t len)
{
    if (str == nullptr)
    {
        len = 0;
    }
    heap_.init();
    heap_.set_allocator(nullptr);
    heap_.set_buffer(const_cast<char *>(str));
    heap_.set_size(len);
    heap_.set_cap(len);
}

inline string string::replace_n(const_string_view source, const_string_view target, size_t n) const
{
    Allocator *allocator = current_allocator();
    if (allocator == nullptr) [[unlikely]]
    {
        // Shared strings have no allocator and cannot produce an owned
        // replacement; preserve the read-only value instead of crashing.
        return *this;
    }
    if (source.size() == 0) [[unlikely]]
    {
        // Replacing an empty pattern is undefined for the previous
        // implementation (it appended forever); treat it as a no-op.
        return *this;
    }

    string str(allocator);

    const_string_view sv = view();
    const auto e = sv.end();
    size_t times = 0;

    while (sv.size() > 0 && times < n)
    {
        auto new_iter = sv.find_substr(source);
        auto pos = new_iter - sv.begin();
        if (new_iter != e)
        {
            str.append_string_view(sv.substr(0, pos));
            str.append_string_view(target);
            sv = sv.substr(pos + source.size());
            times++;
        }
        else
        {
            break;
        }
    }
    str.append_string_view(sv);

    return str;
}

inline string &operator<<(string &s, int val)
{
    char buf[16];
    auto len = int2str(span(buf, sizeof(buf) - 1), val);
    if (len.has_value())
    {
        s.append_buffer(buf, *len);
    }
    return s;
}

inline string &operator<<(string &s, unsigned int val)
{
    char buf[16];
    auto len = uint2str(span(buf, sizeof(buf) - 1), val);
    if (len.has_value())
    {
        s.append_buffer(buf, *len);
    }
    return s;
}

inline string &operator<<(string &s, uint64_t val)
{
    char buf[32];
    auto len = uint642str(span(buf, sizeof(buf) - 1), val);
    if (len.has_value())
    {
        s.append_buffer(buf, *len);
    }
    return s;
}

inline string &operator<<(string &s, int64_t val)
{
    char buf[32];
    auto len = int642str(span(buf, sizeof(buf) - 1), val);
    if (len.has_value())
    {
        s.append_buffer(buf, *len);
    }
    return s;
}

template <> struct hasher<string>
{
    size_t operator()(const string &t) const { return detail::murmur_hash2_64(t.data(), t.size(), 0); }
};

template <> struct hasher<string_view>
{
    size_t operator()(const string_view &t) const { return detail::murmur_hash2_64(t.data(), t.size(), 0); }
};

template <> struct hasher<const_string_view>
{
    size_t operator()(const const_string_view &t) const { return detail::murmur_hash2_64(t.data(), t.size(), 0); }
};

} // namespace freelibcxx
