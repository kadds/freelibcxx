#include "freelibcxx/circular_buffer.hpp"
#include "common.hpp"
#include <catch2/catch_test_macros.hpp>

using namespace freelibcxx;

TEST_CASE("create circular buffer", "circular_buffer")
{
    circular_buffer<int> buf(&LibAllocatorV, 1024);
    REQUIRE(buf.capacity() == 1024);
    REQUIRE(buf.empty());
    REQUIRE(!buf.full());
}

TEST_CASE("read&write circular buffer", "circular_buffer")
{
    char data[10];
    circular_buffer<char> buf(&LibAllocatorV, 4);
    buf.write("123", 3);
    REQUIRE(buf.full());

    data[buf.read(data, sizeof(data))] = 0;
    REQUIRE(strcmp(data, "123") == 0);

    buf.write("45", 2);
    REQUIRE(buf.capacity_readable() == 2);
    REQUIRE(buf.capacity_writeable() == 1);

    data[buf.read(data, sizeof(data))] = 0;
    REQUIRE(strcmp(data, "45") == 0);

    buf.write("67890", 5);
    data[buf.read(data, sizeof(data))] = 0;
    REQUIRE(strcmp(data, "678") == 0);

    data[buf.read(data, sizeof(data))] = 0;
    REQUIRE(strcmp(data, "") == 0);
}

namespace
{
struct circular_object
{
    static int live;
    int value;

    explicit circular_object(int value = 0)
        : value(value)
    {
        live++;
    }
    circular_object(const circular_object &rhs)
        : value(rhs.value)
    {
        live++;
    }
    circular_object &operator=(const circular_object &rhs)
    {
        value = rhs.value;
        return *this;
    }
    ~circular_object() { live--; }
};
int circular_object::live = 0;
} // namespace

TEST_CASE("circular buffer move", "circular_buffer")
{
    circular_buffer<int> source(&LibAllocatorV, 8);
    source.write(42);

    circular_buffer<int> moved(std::move(source));
    int value = 0;
    REQUIRE(moved.read(&value));
    REQUIRE(value == 42);
    REQUIRE(source.empty());
    REQUIRE(source.capacity() == 0);

    circular_buffer<int> first(&LibAllocatorV, 8);
    circular_buffer<int> second(&LibAllocatorV, 8);
    first.write(7);
    second.write(9);
    second = std::move(first);
    REQUIRE(second.read(&value));
    REQUIRE(value == 7);
    REQUIRE(first.empty());
}

TEST_CASE("circular buffer object lifetime", "circular_buffer")
{
    REQUIRE(circular_object::live == 0);
    {
        circular_buffer<circular_object> buffer(&LibAllocatorV, 4);
        circular_object input(5);
        REQUIRE(buffer.write(input));
        circular_object output;
        REQUIRE(buffer.read(&output));
        REQUIRE(output.value == 5);
        REQUIRE(circular_object::live == 2); // input and output
    }
    REQUIRE(circular_object::live == 0);
}

TEST_CASE("zero sized circular buffer", "circular_buffer")
{
    circular_buffer<int> buffer(&LibAllocatorV, 0);
    REQUIRE(buffer.capacity() == 1);
    REQUIRE(buffer.capacity_writeable() == 0);
    REQUIRE(buffer.capacity_readable() == 0);
    REQUIRE(buffer.write(1) == 0);

    int value = 0;
    REQUIRE(!buffer.last(&value));
}

TEST_CASE("circular buffer last", "circular_buffer")
{
    circular_buffer<int> buffer(&LibAllocatorV, 4);
    int value = 0;
    REQUIRE(!buffer.last(&value));
    REQUIRE(buffer.write(5));
    REQUIRE(buffer.last(&value));
    REQUIRE(value == 5);
    REQUIRE(buffer.read(&value));
    REQUIRE(!buffer.last(&value));
}
