#include <catch2/catch_test_macros.hpp>
#include <bit/BitField.hpp>
#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <type_traits>

namespace {
    namespace Binary = QProj::Binary;
    constexpr size_t max_size = std::numeric_limits<size_t>::max();

    static_assert(Binary::extract_field(uint8_t{0xB6}, 2, 3) == 5);
    static_assert(Binary::insert_field(uint8_t{0xB6}, uint8_t{3}, 2, 3) == 0xAE);
    static_assert(Binary::clear_field(uint8_t{0xB6}, 2, 3) == 0xA2);
    static_assert(Binary::toggle_field(uint8_t{0xB6}, 2, 3) == 0xAA);
    static_assert(Binary::extract_field(uint64_t{UINT64_MAX}, max_size, 1) == 0);
    static_assert(Binary::insert_field(uint64_t{0}, uint64_t{UINT64_MAX}, 63, max_size) == 0x8000000000000000ULL);
    static_assert(std::is_same_v<decltype(Binary::extract_field(uint8_t{}, 0, 0)), uint8_t>);
    static_assert(std::is_same_v<decltype(Binary::insert_field(uint16_t{}, uint16_t{}, 0, 0)), uint16_t>);
    static_assert(std::is_same_v<decltype(Binary::clear_field(uint32_t{}, 0, 0)), uint32_t>);
    static_assert(std::is_same_v<decltype(Binary::toggle_field(uint64_t{}, 0, 0)), uint64_t>);
    static_assert(noexcept(Binary::extract_field(uint64_t{}, 0, 0)));
    static_assert(noexcept(Binary::insert_field(uint64_t{}, uint64_t{}, 0, 0)));
    static_assert(noexcept(Binary::clear_field(uint64_t{}, 0, 0)));
    static_assert(noexcept(Binary::toggle_field(uint64_t{}, 0, 0)));

    template<typename T>
    void check_field(T value, T field, size_t position, size_t count) {
        constexpr size_t width = std::numeric_limits<T>::digits;
        const std::bitset<width> original(value);
        const std::bitset<width> source(field);
        std::bitset<width> extracted;
        auto inserted = original;
        auto cleared = original;
        auto toggled = original;
        for (size_t i = 0; i < width; ++i) {
            if (i >= position && i - position < count) {
                extracted.set(i - position, original.test(i));
                inserted.set(i, source.test(i - position));
                cleared.reset(i);
                toggled.flip(i);
            }
        }
        REQUIRE(Binary::extract_field(value, position, count) == static_cast<T>(extracted.to_ullong()));
        REQUIRE(Binary::insert_field(value, field, position, count) == static_cast<T>(inserted.to_ullong()));
        REQUIRE(Binary::clear_field(value, position, count) == static_cast<T>(cleared.to_ullong()));
        REQUIRE(Binary::toggle_field(value, position, count) == static_cast<T>(toggled.to_ullong()));
    }

    template<typename T>
    void check_boundaries() {
        constexpr size_t width = std::numeric_limits<T>::digits;
        constexpr T full = std::numeric_limits<T>::max();
        const std::array<T, 5> values{T{0}, T{1}, full, static_cast<T>(0xAAAAAAAAAAAAAAAAULL), static_cast<T>(0x5555555555555555ULL)};
        const std::array<size_t, 7> sizes{0, 1, width - 1, width, width + 1, max_size - 1, max_size};
        for (T value : values) {
            for (T field : values) {
                for (size_t position : sizes) {
                    for (size_t count : sizes) {
                        check_field(value, field, position, count);
                    }
                }
            }
        }
    }

    template<typename T>
    void check_random() {
        constexpr size_t width = std::numeric_limits<T>::digits;
        std::mt19937_64 random(0xF1E1D);
        for (size_t i = 0; i < 4096; ++i) {
            const T value = static_cast<T>(random());
            const T field = static_cast<T>(random());
            const size_t position = static_cast<size_t>(random() % (width + 3));
            const size_t count = static_cast<size_t>(random() % (width + 3));
            check_field(value, field, position, count);
            check_field(value, field, position, static_cast<size_t>(random()));
            const T extracted = Binary::extract_field(value, position, count);
            REQUIRE(Binary::insert_field(value, extracted, position, count) == value);
            REQUIRE(Binary::toggle_field(Binary::toggle_field(value, position, count), position, count) == value);
            REQUIRE(Binary::clear_field(Binary::clear_field(value, position, count), position, count) == Binary::clear_field(value, position, count));
        }
    }
}

TEST_CASE("BitField extract known patterns", "[bit][bit_field]") {
    REQUIRE(Binary::extract_field(uint8_t{0xB6}, 2, 3) == 5);
    REQUIRE(Binary::extract_field(uint8_t{0xB6}, 6, 4) == 2);
    REQUIRE(Binary::extract_field(uint8_t{0xB6}, 0, 8) == 0xB6);
}

TEST_CASE("BitField insert known patterns", "[bit][bit_field]") {
    REQUIRE(Binary::insert_field(uint8_t{0xB6}, uint8_t{3}, 2, 3) == 0xAE);
    REQUIRE(Binary::insert_field(uint8_t{0xFF}, uint8_t{0xB2}, 3, 3) == 0xD7);
    REQUIRE(Binary::insert_field(uint8_t{0xFF}, uint8_t{0}, 2, 3) == 0xE3);
    REQUIRE(Binary::insert_field(uint8_t{0}, uint8_t{0xFF}, 6, 4) == 0xC0);
}

TEST_CASE("BitField clear known patterns", "[bit][bit_field]") {
    REQUIRE(Binary::clear_field(uint8_t{0xB6}, 2, 3) == 0xA2);
    REQUIRE(Binary::clear_field(uint8_t{0xFF}, 6, 4) == 0x3F);
    REQUIRE(Binary::clear_field(uint8_t{0xFF}, 0, 8) == 0);
}

TEST_CASE("BitField toggle known patterns", "[bit][bit_field]") {
    REQUIRE(Binary::toggle_field(uint8_t{0xB6}, 2, 3) == 0xAA);
    REQUIRE(Binary::toggle_field(uint8_t{0xFF}, 6, 4) == 0x3F);
    REQUIRE(Binary::toggle_field(uint8_t{0xB6}, 0, 8) == 0x49);
}

TEST_CASE("BitField empty and out of range fields", "[bit][bit_field]") {
    check_field<uint64_t>(UINT64_MAX, UINT64_MAX, 0, 0);
    check_field<uint64_t>(UINT64_MAX, UINT64_MAX, 64, 0);
    check_field<uint64_t>(UINT64_MAX, UINT64_MAX, 64, 1);
    check_field<uint64_t>(UINT64_MAX, UINT64_MAX, max_size, max_size);
}

TEST_CASE("BitField boundaries for all widths", "[bit][bit_field]") {
    check_boundaries<uint8_t>();
    check_boundaries<uint16_t>();
    check_boundaries<uint32_t>();
    check_boundaries<uint64_t>();
}

TEST_CASE("BitField exhaustive byte values and ranges", "[bit][bit_field][stress]") {
    for (unsigned value = 0; value < 256; ++value) {
        for (size_t position = 0; position <= 10; ++position) {
            for (size_t count = 0; count <= 10; ++count) {
                check_field(static_cast<uint8_t>(value), static_cast<uint8_t>(255 - value), position, count);
            }
        }
    }
}

TEST_CASE("BitField exhaustive byte insertion", "[bit][bit_field][stress]") {
    for (unsigned value = 0; value < 256; ++value) {
        const std::bitset<8> original(value);
        for (unsigned field = 0; field < 256; ++field) {
            const std::bitset<8> source(field);
            for (size_t position = 0; position < 8; ++position) {
                auto expected = original;
                for (size_t count = 1; count <= 8 - position; ++count) {
                    expected.set(position + count - 1, source.test(count - 1));
                    REQUIRE(Binary::insert_field(static_cast<uint8_t>(value), static_cast<uint8_t>(field), position, count) == static_cast<uint8_t>(expected.to_ulong()));
                }
            }
        }
    }
}

TEST_CASE("BitField randomized values and ranges", "[bit][bit_field][stress]") {
    check_random<uint8_t>();
    check_random<uint16_t>();
    check_random<uint32_t>();
    check_random<uint64_t>();
}
