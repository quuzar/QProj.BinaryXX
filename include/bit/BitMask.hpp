#pragma once
#include <cstddef>

namespace QProj::Binary {
    template<typename T>
    constexpr T low_mask(size_t count) noexcept {
        if (count == 0)
            return 0;
        if (count >= sizeof(T) * 8)
            return ~T{0};

        return (T{1} << count) - 1;
    }

    template<typename T>
    constexpr T high_mask(size_t count) noexcept {
        if (count == 0)
            return 0;
        if (count >= sizeof(T) * 8)
            return ~T{0};

        return ~((T{1} << (sizeof(T) * 8 - count)) - 1);
    }

    template<typename T>
    constexpr T range_mask(size_t position, size_t count) noexcept {
        if (count == 0)
            return 0;

        if (position >= sizeof(T) * 8)
            return 0;

        return low_mask<T>(count) << position;
    }
}