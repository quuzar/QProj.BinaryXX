#include <catch2/catch_test_macros.hpp>
#include <bit/BitOperations.hpp>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <type_traits>

namespace {
    namespace Binary = QProj::Binary;

    static_assert(Binary::set_bit(uint8_t{0}, 7) == 0x80);
    static_assert(Binary::reset_bit(uint16_t{0xFFFF}, 15) == 0x7FFF);
    static_assert(Binary::toggle_bit(uint32_t{0}, 31) == 0x80000000u);
    static_assert(Binary::test_bit(uint64_t{0x8000000000000000ULL}, 63));
    static_assert(!Binary::test_bit(uint64_t{0}, 63));
    static_assert(std::is_same_v<decltype(Binary::set_bit(uint8_t{}, 0)), uint8_t>);
    static_assert(std::is_same_v<decltype(Binary::reset_bit(uint16_t{}, 0)), uint16_t>);
    static_assert(std::is_same_v<decltype(Binary::toggle_bit(uint32_t{}, 0)), uint32_t>);
    static_assert(std::is_same_v<decltype(Binary::test_bit(uint64_t{}, 0)), bool>);
    static_assert(noexcept(Binary::set_bit(uint64_t{}, 0)));
    static_assert(noexcept(Binary::reset_bit(uint64_t{}, 0)));
    static_assert(noexcept(Binary::toggle_bit(uint64_t{}, 0)));
    static_assert(noexcept(Binary::test_bit(uint64_t{}, 0)));

    template<typename T>
    void check_bit(T value, size_t position) {
        const std::bitset<std::numeric_limits<T>::digits> original(value);
        auto expected = original;
        expected.set(position);
        REQUIRE(Binary::set_bit(value, position) == static_cast<T>(expected.to_ullong()));
        expected = original;
        expected.reset(position);
        REQUIRE(Binary::reset_bit(value, position) == static_cast<T>(expected.to_ullong()));
        expected = original;
        expected.flip(position);
        REQUIRE(Binary::toggle_bit(value, position) == static_cast<T>(expected.to_ullong()));
        REQUIRE(Binary::test_bit(value, position) == original.test(position));
    }

    template<typename T>
    void check_boundaries() {
        constexpr size_t width = std::numeric_limits<T>::digits;
        constexpr T full = std::numeric_limits<T>::max();
        for (size_t position = 0; position < width; ++position) {
            check_bit(T{0}, position);
            check_bit(full, position);
            check_bit(static_cast<T>(0xAAAAAAAAAAAAAAAAULL), position);
            check_bit(static_cast<T>(0x5555555555555555ULL), position);
        }
    }

    template<typename T>
    void check_random() {
        std::mt19937_64 random(0xB170);
        constexpr size_t width = std::numeric_limits<T>::digits;
        for (size_t i = 0; i < 4096; ++i) {
            const T value = static_cast<T>(random());
            const size_t position = static_cast<size_t>(random() % width);
            check_bit(value, position);
            REQUIRE(Binary::set_bit(Binary::set_bit(value, position), position) == Binary::set_bit(value, position));
            REQUIRE(Binary::reset_bit(Binary::reset_bit(value, position), position) == Binary::reset_bit(value, position));
            REQUIRE(Binary::toggle_bit(Binary::toggle_bit(value, position), position) == value);
        }
    }
}

TEST_CASE("BitOperations set bit", "[bit][bit_operations]") {
    REQUIRE(Binary::set_bit(uint8_t{0xA0}, 2) == 0xA4);
    REQUIRE(Binary::set_bit(uint8_t{0xA0}, 7) == 0xA0);
}

TEST_CASE("BitOperations reset bit", "[bit][bit_operations]") {
    REQUIRE(Binary::reset_bit(uint8_t{0xA0}, 5) == 0x80);
    REQUIRE(Binary::reset_bit(uint8_t{0xA0}, 0) == 0xA0);
}

TEST_CASE("BitOperations toggle bit", "[bit][bit_operations]") {
    REQUIRE(Binary::toggle_bit(uint8_t{0xA0}, 7) == 0x20);
    REQUIRE(Binary::toggle_bit(uint8_t{0xA0}, 0) == 0xA1);
}

TEST_CASE("BitOperations test bit", "[bit][bit_operations]") {
    REQUIRE(Binary::test_bit(uint8_t{0xA0}, 5));
    REQUIRE(!Binary::test_bit(uint8_t{0xA0}, 6));
}

TEST_CASE("BitOperations boundaries for all widths", "[bit][bit_operations]") {
    check_boundaries<uint8_t>();
    check_boundaries<uint16_t>();
    check_boundaries<uint32_t>();
    check_boundaries<uint64_t>();
}

TEST_CASE("BitOperations exhaustive byte values", "[bit][bit_operations][stress]") {
    for (unsigned value = 0; value < 256; ++value) {
        for (size_t position = 0; position < 8; ++position) {
            check_bit(static_cast<uint8_t>(value), position);
        }
    }
}

TEST_CASE("BitOperations randomized values", "[bit][bit_operations][stress]") {
    check_random<uint8_t>();
    check_random<uint16_t>();
    check_random<uint32_t>();
    check_random<uint64_t>();
}
