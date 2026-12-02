#pragma once
#include <cstddef>
#include <cstdint>
#include "../bit/BitOperations.hpp"

namespace QProj::Binary {
    class BitReader {
    private:
        const uint8_t* memory{};
        size_t capacity{};
        size_t offset{};

    public:
        BitReader(const void* memory, size_t size) noexcept {
            if (memory == nullptr || size == 0)
                return;

            this->memory = static_cast<const uint8_t*>(memory);
            capacity = size * 8;
        }

        bool read_bit() noexcept {
            if (capacity == offset)
                return false;

            bool value = Binary::test_bit(memory[offset / 8], offset % 8);
            ++offset;

            return value;
        }

        template<typename T>
        T read_bits(size_t count) noexcept {
            if (count > sizeof(T) * 8 || capacity - offset < count)
                return {};

            T value{};

            for (size_t i = 0; i < count; ++i) {
                if (read_bit())
                    value = Binary::set_bit(value, i);
            }

            return value;
        }

        void seek(size_t position) noexcept {
            if (position > capacity)
                return;

            offset = position;
        }

        void skip(size_t count) noexcept {
            if (capacity - offset < count)
                return;

            offset += count;
        }

        void reset() noexcept {
            offset = 0;
        }

        void align() noexcept {
            auto remainder = offset % 8;

            if (remainder != 0)
                offset += 8 - remainder;
        }

        size_t position() const noexcept {
            return offset;
        }

        size_t size() const noexcept {
            return capacity;
        }

        size_t remaining() const noexcept {
            return capacity - offset;
        }

        bool empty() const noexcept {
            return capacity == offset;
        }
    };
}