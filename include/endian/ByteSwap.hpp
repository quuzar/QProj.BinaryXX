#pragma once

namespace QProj::Binary {
    template<typename T>
    constexpr T byte_swap(T value) noexcept {
        T value_new {};
        auto count = sizeof(T);

        while (count != 0) {
            value_new <<= 8;
            value_new |= (value & 0xFF);
            value >>= 8;
            --count;
        }

        return value_new;
    }
}