#pragma once
#include <bit>
#include <cstddef>
#include "../stream/BinaryWriter.hpp"
#include "../endian/Endian.hpp"

namespace QProj::Binary {
    template<typename T>
    bool serialize(
        BinaryWriter& writer,
        T value,
        std::endian order = std::endian::native
    ) noexcept {
        if (writer.remaining() < sizeof(T))
            return false;

        if (order == std::endian::little)
            value = Binary::to_little_endian(value);
        else if (order == std::endian::big)
            value = Binary::to_big_endian(value);

        writer.write(value);

        return true;
    }

    template<typename T>
    bool serialize(
        BinaryWriter& writer,
        const T* values,
        size_t count,
        std::endian order = std::endian::native
    ) noexcept {
        if (writer.remaining() / sizeof(T) < count)
            return false;

        for (size_t i = 0; i < count; ++i)
            Binary::serialize(writer, values[i], order);

        return true;
    }
}