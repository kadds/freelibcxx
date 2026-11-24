#pragma once
#include "freelibcxx/optional.hpp"
#include "freelibcxx/span.hpp"

namespace freelibcxx
{

inline optional<char32_t> utf8_to_unicode(span<const char> data)
{
    if (data.size() == 0) [[unlikely]]
    {
        return nullopt;
    }

    const unsigned char byte0 = static_cast<unsigned char>(data[0]);
    size_t bytes = 0;
    char32_t min_code = 0;
    if (byte0 < 0x80)
    {
        bytes = 1;
    }
    else if (byte0 >= 0xC2 && byte0 <= 0xDF)
    {
        bytes = 2;
        min_code = 0x80;
    }
    else if (byte0 >= 0xE0 && byte0 <= 0xEF)
    {
        bytes = 3;
        min_code = 0x800;
    }
    else if (byte0 >= 0xF0 && byte0 <= 0xF4)
    {
        bytes = 4;
        min_code = 0x10000;
    }
    else
    {
        // continuation byte, overlong lead, or > U+10FFFF
        return nullopt;
    }

    if (data.size() < bytes) [[unlikely]]
    {
        return nullopt;
    }

    char32_t code = byte0 & ((char32_t(1) << (8 - bytes)) - 1);
    for (size_t i = 1; i < bytes; i++)
    {
        const unsigned char d = static_cast<unsigned char>(data[i]);
        if ((d & 0b1100'0000) != 0b1000'0000) [[unlikely]]
        {
            return nullopt;
        }
        code = (code << 6) | (d & 0b0011'1111);
    }

    if (code < min_code) [[unlikely]]
    {
        return nullopt; // overlong encoding
    }
    if (code >= 0xD800 && code <= 0xDFFF) [[unlikely]]
    {
        return nullopt; // UTF-16 surrogate half
    }
    if (code > 0x10'FFFF) [[unlikely]]
    {
        return nullopt;
    }
    return code;
}

/// Return the next UTF-8 code point (or a single byte for malformed input) and
/// advance the stream past it.
inline optional<span<const char>> advance_utf8(span<const char> &utf8stream)
{
    if (utf8stream.size() == 0) [[unlikely]]
    {
        return nullopt;
    }

    const unsigned char first = static_cast<unsigned char>(utf8stream[0]);
    size_t length = 1;
    if (first >= 0xC2 && first <= 0xDF)
    {
        length = 2;
    }
    else if (first >= 0xE0 && first <= 0xEF)
    {
        length = 3;
    }
    else if (first >= 0xF0 && first <= 0xF4)
    {
        length = 4;
    }

    if (length > utf8stream.size())
    {
        length = utf8stream.size();
    }
    for (size_t i = 1; i < length; i++)
    {
        if ((static_cast<unsigned char>(utf8stream[i]) & 0b1100'0000) != 0b1000'0000)
        {
            length = 1;
            break;
        }
    }

    auto token = utf8stream.subspan(0, length);
    utf8stream = utf8stream.subspan(length);
    return token;
}

inline optional<span<char>> unicode_to_utf8(char32_t codepoint, span<char> buffer)
{
    if (codepoint > 0x10'FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF))
    {
        return nullopt;
    }
    if (codepoint > 0xFFFF)
    {
        if (buffer.size() < 4)
        {
            return nullopt;
        }
        buffer.get()[3] = static_cast<char>(0b1000'0000 | (codepoint & 0b11'1111));
        codepoint >>= 6;
        buffer.get()[2] = static_cast<char>(0b1000'0000 | (codepoint & 0b11'1111));
        codepoint >>= 6;
        buffer.get()[1] = static_cast<char>(0b1000'0000 | (codepoint & 0b11'1111));
        codepoint >>= 6;
        buffer.get()[0] = static_cast<char>(0b1111'0000 | codepoint);
        return buffer.subspan(0, 4);
    }
    else if (codepoint > 0x07FF)
    {
        if (buffer.size() < 3)
        {
            return nullopt;
        }
        buffer.get()[2] = static_cast<char>(0b1000'0000 | (codepoint & 0b11'1111));
        codepoint >>= 6;
        buffer.get()[1] = static_cast<char>(0b1000'0000 | (codepoint & 0b11'1111));
        codepoint >>= 6;
        buffer.get()[0] = static_cast<char>(0b1110'0000 | codepoint);
        return buffer.subspan(0, 3);
    }
    else if (codepoint > 0x007F)
    {
        if (buffer.size() < 2)
        {
            return nullopt;
        }
        buffer.get()[1] = static_cast<char>(0b1000'0000 | (codepoint & 0b11'1111));
        codepoint >>= 6;
        buffer.get()[0] = static_cast<char>(0b1100'0000 | codepoint);
        return buffer.subspan(0, 2);
    }
    else
    {
        if (buffer.size() < 1)
        {
            return nullopt;
        }
        buffer.get()[0] = static_cast<char>(codepoint);
        return buffer.subspan(0, 1);
    }
}

} // namespace freelibcxx
