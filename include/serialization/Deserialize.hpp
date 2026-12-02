#pragma once
#include <bit>
#include <cstddef>
#include "../stream/BinaryReader.hpp"
#include "../endian/Endian.hpp"

namespace QProj::Binary {
    template<typename T>
    bool deserialize(
        BinaryReader& reader,
        T& value,
        std::endian order = std::endian::native
    ) noexcept {
        if (reader.remaining() < sizeof(T))
            return false;

        value = reader.read<T>();

        if (order == std::endian::little)
            value = Binary::from_little_endian(value);
        else if (order == std::endian::big)
            value = Binary::from_big_endian(value);

        return true;
    }

    template<typename T>
    bool deserialize(
        BinaryReader& reader,
        T* values,
        size_t count,
        std::endian order = std::endian::native
    ) noexcept {
        if (reader.remaining() / sizeof(T) < count)
            return false;

        for (size_t i = 0; i < count; ++i)
            Binary::deserialize(reader, values[i], order);

        return true;
    }
}