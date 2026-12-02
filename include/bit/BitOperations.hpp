#pragma once
#include <cstddef>

namespace QProj::Binary {
    template<typename T>
    constexpr T set_bit(T value, size_t position) noexcept {
        return value | T{1} << position;
    }

    template<typename T>
    constexpr T reset_bit(T value, size_t position) noexcept {
        return value & ~(T{1} << position);
    }

    template<typename T>
    constexpr T toggle_bit(T value, size_t position) noexcept {
        return value ^ T{1} << position;
    }

    template<typename T>
    constexpr bool test_bit(T value, size_t position) noexcept {
        return value & T{1} << position;
    }
}