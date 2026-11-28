#pragma once

#include <cstdint>

#ifdef _WIN32
#include <Windows.h>
#endif

#if defined(__MINGW32__) && !defined(_MSC_VER) && !defined(CROSS_PLATFORM_UUIDOF)
namespace xenos_mingw_uuid {
constexpr uint8_t nybble_from_hex(char c) {
    return (c >= '0' && c <= '9') ? (c - '0')
         : (c >= 'a' && c <= 'f') ? (c - 'a' + 10)
         : (c >= 'A' && c <= 'F') ? (c - 'A' + 10) : 0;
}
constexpr uint8_t byte_from_hexstr(const char str[2]) {
    return static_cast<uint8_t>((nybble_from_hex(str[0]) << 4) | nybble_from_hex(str[1]));
}
constexpr unsigned short short_from_hexstr(const char str[2], unsigned shift) {
    return static_cast<unsigned short>(((nybble_from_hex(str[0]) << 4) | nybble_from_hex(str[1])) << shift);
}
constexpr unsigned __LONG32 word_from_hexstr(const char str[2], unsigned shift) {
    return static_cast<unsigned __LONG32>((nybble_from_hex(str[0]) << 4) | nybble_from_hex(str[1])) << shift;
}
}
#define CROSS_PLATFORM_UUIDOF(iface, spec) \
    struct iface; \
    __CRT_UUID_DECL(iface, \
        ::xenos_mingw_uuid::word_from_hexstr(spec, 24) | ::xenos_mingw_uuid::word_from_hexstr(spec + 2, 16) | \
        ::xenos_mingw_uuid::word_from_hexstr(spec + 4, 8) | ::xenos_mingw_uuid::word_from_hexstr(spec + 6, 0), \
        ::xenos_mingw_uuid::short_from_hexstr(spec + 9, 8) | ::xenos_mingw_uuid::short_from_hexstr(spec + 11, 0), \
        ::xenos_mingw_uuid::short_from_hexstr(spec + 14, 8) | ::xenos_mingw_uuid::short_from_hexstr(spec + 16, 0), \
        ::xenos_mingw_uuid::byte_from_hexstr(spec + 19), ::xenos_mingw_uuid::byte_from_hexstr(spec + 21), \
        ::xenos_mingw_uuid::byte_from_hexstr(spec + 24), ::xenos_mingw_uuid::byte_from_hexstr(spec + 26), \
        ::xenos_mingw_uuid::byte_from_hexstr(spec + 28), ::xenos_mingw_uuid::byte_from_hexstr(spec + 30), \
        ::xenos_mingw_uuid::byte_from_hexstr(spec + 32), ::xenos_mingw_uuid::byte_from_hexstr(spec + 34))
#endif

#include <dxcapi.h>

#ifdef RENUT_RECOMP
#include <algorithm>
#include <array>
#include <functional>
#include <unordered_set>
#include <vector>
#endif
#include <bit>
#include <cassert>
#include <cstdint>
#include <execution>
#include <filesystem>
#include <map>
#include <smolv.h>
#include <fmt/core.h>
#include <string>
#include <unordered_map>
#include <xxhash.h>
#include <zstd.h>

template<typename T>
static T byteSwap(T value)
{
    if constexpr (sizeof(T) == 1)
        return value;
    else if constexpr (sizeof(T) == 2)
        return static_cast<T>(__builtin_bswap16(static_cast<uint16_t>(value)));
    else if constexpr (sizeof(T) == 4)
        return static_cast<T>(__builtin_bswap32(static_cast<uint32_t>(value)));
    else if constexpr (sizeof(T) == 8) 
        return static_cast<T>(__builtin_bswap64(static_cast<uint64_t>(value)));

    assert(false && "Unexpected byte size.");
    return value;
}

template<typename T>
struct be
{
    T value;

    T get() const
    {
        if constexpr (std::is_enum_v<T>)
            return T(byteSwap(std::underlying_type_t<T>(value)));
        else
            return byteSwap(value);
    }

    operator T() const
    {
        return get();
    }
};  
