#pragma once
#include "ByteSwap.hpp"
#include <bit>

namespace QProj::Binary {
    template<typename T>
    constexpr T to_little_endian(T value) noexcept {
        if constexpr (std::endian::native == std::endian::little)
            return value;
        else
            return Binary::byte_swap(value);
    }
    template<typename T>
    constexpr T to_big_endian(T value) noexcept {
        if constexpr (std::endian::native == std::endian::big)
            return value;
        else
            return Binary::byte_swap(value);
    }

    template<typename T>
    constexpr T from_little_endian(T value) noexcept {
        return Binary::to_little_endian(value);
    }

    template<typename T>
    constexpr T from_big_endian(T value) noexcept {
        return Binary::to_big_endian(value);
    }
}