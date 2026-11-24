#include "freelibcxx/allocator.hpp"
#include "common.hpp"
#include <catch2/catch_test_macros.hpp>
#include <cstdlib>
#include <cstring>

using namespace freelibcxx;

namespace
{
struct counted_object
{
    static int live;
    int value;

    explicit counted_object(int value = 0)
        : value(value)
    {
        live++;
    }
    counted_object(const counted_object &rhs)
        : value(rhs.value)
    {
        live++;
    }
    ~counted_object() { live--; }
};
int counted_object::live = 0;

class counting_allocator : public Allocator
{
  public:
    size_t allocations = 0;
    size_t deallocations = 0;

    void *allocate(size_t size, size_t align) noexcept override
    {
        allocations++;
        void *ptr = nullptr;
        const size_t fixed_align = align < sizeof(void *) ? sizeof(void *) : align;
        if (posix_memalign(&ptr, fixed_align, size == 0 ? 1 : size) != 0)
        {
            return nullptr;
        }
        return ptr;
    }
    void deallocate(void *ptr) noexcept override
    {
        deallocations++;
        free(ptr);
    }
};
} // namespace

TEST_CASE("null allocator", "allocator")
{
    NullAllocator allocator;
    REQUIRE(allocator.allocate(16, 8) == nullptr);
    allocator.deallocate(nullptr);
    REQUIRE(allocator.New<counted_object>(1) == nullptr);
    REQUIRE(allocator.NewArray<counted_object>(4, 1) == nullptr);
    REQUIRE(counted_object::live == 0);
}

TEST_CASE("custom allocator", "allocator")
{
    alignas(16) char storage[16]{};
    CustomAllocator allocator(storage, sizeof(storage));
    REQUIRE(allocator.allocate(8, 1) == storage);
    REQUIRE(allocator.allocate(16, 16) == storage);
    REQUIRE(allocator.allocate(17, 1) == nullptr);
    allocator.deallocate(storage);
}

TEST_CASE("allocator new and delete", "allocator")
{
    counting_allocator allocator;
    REQUIRE(counted_object::live == 0);

    auto *object = allocator.New<counted_object>(42);
    REQUIRE(object != nullptr);
    REQUIRE(object->value == 42);
    REQUIRE(counted_object::live == 1);
    REQUIRE(allocator.allocations == 1);

    allocator.Delete(object);
    REQUIRE(counted_object::live == 0);
    REQUIRE(allocator.deallocations == 1);

    auto *array = allocator.NewArray<counted_object>(4, 7);
    REQUIRE(array != nullptr);
    REQUIRE(counted_object::live == 4);
    for (int i = 0; i < 4; i++)
    {
        REQUIRE(array[i].value == 7);
    }
    allocator.DeleteArray(4, array);
    REQUIRE(counted_object::live == 0);
    REQUIRE(allocator.deallocations == 2);

    allocator.Delete<counted_object>(nullptr);
    allocator.DeleteArray<counted_object>(0, nullptr);
    REQUIRE(allocator.deallocations == 2);
}
