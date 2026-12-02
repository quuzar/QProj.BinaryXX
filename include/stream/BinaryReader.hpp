#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace QProj::Binary {
    class BinaryReader {
    private:
        const uint8_t* memory{};
        size_t capacity{};
        size_t offset{};

    public:
        BinaryReader(const void* memory, size_t capacity) noexcept {
            if (memory == nullptr || capacity == 0)
                return;

            this->memory = static_cast<const uint8_t*>(memory);
            this->capacity = capacity;
        }

        template<typename T>
        T read() noexcept {
            if (sizeof(T) > capacity - offset)
                return {};

            T value{};
            std::memcpy(&value, memory + offset, sizeof(T));
            offset += sizeof(T);

            return value;
        }

        void read(void* dest, size_t count) noexcept {
            if (dest == nullptr)
                return;

            if (count > capacity || offset > capacity - count) {
                count = capacity - offset;
            }

            auto dest_memory = static_cast<uint8_t*>(dest);

            while (count != 0) {
                *dest_memory = *(memory + offset++);
                ++dest_memory;
                --count;
            }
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

        bool empty() const noexcept {
            return capacity == offset;
        }
    };
}