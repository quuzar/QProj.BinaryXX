#pragma once
#include <cstddef>
#include "BitMask.hpp"

namespace QProj::Binary {
    template<typename T>
    constexpr T extract_field(T value, size_t position, size_t count) noexcept {
        T mask = Binary::range_mask<T>(position, count);
        mask &= value;

        if (mask == 0)
            return 0;

        return mask >> position;
    }

    template<typename T>
    constexpr T insert_field(T value, T field, size_t position, size_t count) noexcept {
        T mask = Binary::range_mask<T>(position, count);

        if (mask == 0)
            return value;

        return (value & ~mask) | ((field << position) & mask);
    }

    template<typename T>
    constexpr T clear_field(T value, size_t position, size_t count) noexcept {
        T mask = Binary::range_mask<T>(position, count);

        if (mask == 0)
            return value;

        return value & ~mask;
    }

    template<typename T>
    constexpr T toggle_field(T value, size_t position, size_t count) noexcept {
        T mask = Binary::range_mask<T>(position, count);

        if (mask == 0)
            return value;

        return value ^ mask;
    }
}