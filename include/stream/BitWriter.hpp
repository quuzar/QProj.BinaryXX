#pragma once
#include <cstddef>
#include <cstdint>
#include "../bit/BitOperations.hpp"

namespace QProj::Binary {
    class BitWriter {
    private:
        uint8_t* memory{};
        size_t capacity{};
        size_t offset{};

    public:
        BitWriter(void* memory, size_t size) noexcept {
            if (memory == nullptr || size == 0)
                return;

            this->memory = static_cast<uint8_t*>(memory);
            capacity = size * 8;
        }

        void write_bit(bool value) noexcept {
            if (capacity == offset)
                return;

            auto& byte = memory[offset / 8];
            auto position = offset % 8;

            if (value)
                byte = Binary::set_bit(byte, position);
            else
                byte = Binary::reset_bit(byte, position);

            ++offset;
        }

        template<typename T>
        void write_bits(T value, size_t count) noexcept {
            if (count > sizeof(T) * 8 || capacity - offset < count)
                return;

            for (size_t i = 0; i < count; ++i)
                write_bit(Binary::test_bit(value, i));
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

        bool full() const noexcept {
            return capacity == offset;
        }
    };
}