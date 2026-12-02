#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace QProj::Binary {
    class BinaryWriter {
    private:
        uint8_t* memory{};
        size_t capacity{};
        size_t offset{};

    public:
        BinaryWriter(void* memory, size_t capacity) noexcept {
            if (memory == nullptr || capacity == 0)
                return;

            this->memory = static_cast<uint8_t*>(memory);
            this->capacity = capacity;
            offset = 0;
        }

        template<typename T>
        void write(const T& value) noexcept {
            if (capacity - offset < sizeof(T))
                return;

            std::memcpy(memory + offset, &value, sizeof(T));
            offset += sizeof(T);
        }

        void write(const void* src, size_t count) noexcept {
            if (src == nullptr || count == 0 || capacity == offset)
                return;

            if (capacity - offset < count)
                count = capacity - offset;

            std::memcpy(memory + offset, src, count);
            offset += count;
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