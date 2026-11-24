#include "freelibcxx/trunk_buffer.hpp"
#include "common.hpp"
#include <catch2/catch_test_macros.hpp>
#include <string>

using namespace freelibcxx;

namespace
{
const std::byte *bytes_of(const std::string &text) { return reinterpret_cast<const std::byte *>(text.data()); }

std::string drain(trunk_buffer &buffer)
{
    std::string result;
    while (true)
    {
        size_t size = 0;
        std::byte *data = buffer.read_buffer(&size);
        if (size == 0)
        {
            break;
        }
        result.append(reinterpret_cast<const char *>(data), size);
    }
    return result;
}
} // namespace

TEST_CASE("trunk buffer first write", "trunk_buffer")
{
    trunk_buffer buffer(8, 4, trunk_buffer::strategy::no_wait, &LibAllocatorV, &LibAllocatorV);
    const std::string message = "hello world";
    REQUIRE(buffer.write(bytes_of(message), message.size()) == message.size());
    REQUIRE(drain(buffer) == message);
}

TEST_CASE("trunk buffer no_wait stops at capacity", "trunk_buffer")
{
    trunk_buffer buffer(8, 2, trunk_buffer::strategy::no_wait, &LibAllocatorV, &LibAllocatorV);
    const std::string message = "0123456789abcdefghijklmn";
    REQUIRE(buffer.write(bytes_of(message), message.size()) == 16);
    REQUIRE(drain(buffer) == message.substr(0, 16));
}

TEST_CASE("trunk buffer discard drops the tail", "trunk_buffer")
{
    trunk_buffer buffer(8, 2, trunk_buffer::strategy::discard, &LibAllocatorV, &LibAllocatorV);
    const std::string message = "0123456789abcdefghijklmn";
    REQUIRE(buffer.write(bytes_of(message), message.size()) == message.size());
    REQUIRE(drain(buffer) == message.substr(0, 16));
}

TEST_CASE("trunk buffer rewrite drops the oldest data", "trunk_buffer")
{
    trunk_buffer buffer(8, 2, trunk_buffer::strategy::rewrite, &LibAllocatorV, &LibAllocatorV);
    const std::string message = "0123456789abcdefghijklmn";
    REQUIRE(buffer.write(bytes_of(message), message.size()) == message.size());
    REQUIRE(drain(buffer) == message.substr(8, 16));
}

TEST_CASE("trunk buffer single trunk rewrite", "trunk_buffer")
{
    trunk_buffer buffer(8, 1, trunk_buffer::strategy::rewrite, &LibAllocatorV, &LibAllocatorV);
    const std::string message = "0123456789abcdef";
    REQUIRE(buffer.write(bytes_of(message), message.size()) == message.size());
    REQUIRE(drain(buffer) == message.substr(8, 8));
}
