#pragma once
#include <cstddef>

extern "C" void *memcpy(void *__restrict dest, const void *__restrict src, size_t n) noexcept;

extern "C" void *memmove(void *dest, const void *src, size_t n) noexcept;

extern "C" void *memset(void *dest, int val, size_t n) noexcept;

extern "C" size_t strlen(const char *s) noexcept;

extern "C" char *strcpy(char *dest, const char *src) noexcept;

extern "C" int memcmp(const void *a, const void *b, size_t size) noexcept;

namespace freelibcxx::detail
{
inline __attribute__((always_inline)) void *memory_intrinsic_copy(void *destination, const void *source,
                                                                  size_t size) noexcept
{
#if defined(NAOS_KASAN_SHADOW)
    return ::memcpy(destination, source, size);
#else
    return __builtin_memcpy(destination, source, size);
#endif
}

inline __attribute__((always_inline)) void *memory_intrinsic_move(void *destination, const void *source,
                                                                  size_t size) noexcept
{
#if defined(NAOS_KASAN_SHADOW)
    return ::memmove(destination, source, size);
#else
    return __builtin_memmove(destination, source, size);
#endif
}

inline __attribute__((always_inline)) int memory_intrinsic_compare(const void *left, const void *right,
                                                                   size_t size) noexcept
{
#if defined(NAOS_KASAN_SHADOW)
    return ::memcmp(left, right, size);
#else
    return __builtin_memcmp(left, right, size);
#endif
}
} // namespace freelibcxx::detail
