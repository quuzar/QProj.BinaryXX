#include <catch2/catch_test_macros.hpp>
#include <bit/BitMask.hpp>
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

    static_assert(Binary::low_mask<uint8_t>(3) == 0x07);
    static_assert(Binary::low_mask<uint64_t>(64) == UINT64_MAX);
    static_assert(Binary::high_mask<uint8_t>(3) == 0xE0);
    static_assert(Binary::high_mask<uint64_t>(0) == 0);
    static_assert(Binary::range_mask<uint8_t>(2, 3) == 0x1C);
    static_assert(Binary::range_mask<uint64_t>(64, 0) == 0);
    static_assert(Binary::range_mask<uint64_t>(63, max_size) == 0x8000000000000000ULL);
    static_assert(std::is_same_v<decltype(Binary::low_mask<uint8_t>(0)), uint8_t>);
    static_assert(std::is_same_v<decltype(Binary::high_mask<uint16_t>(0)), uint16_t>);
    static_assert(std::is_same_v<decltype(Binary::range_mask<uint32_t>(0, 0)), uint32_t>);
    static_assert(noexcept(Binary::low_mask<uint64_t>(0)));
    static_assert(noexcept(Binary::high_mask<uint64_t>(0)));
    static_assert(noexcept(Binary::range_mask<uint64_t>(0, 0)));

    template<typename T>
    void check_masks(size_t count) {
        constexpr size_t width = std::numeric_limits<T>::digits;
        std::bitset<width> low;
        std::bitset<width> high;
        for (size_t i = 0; i < width; ++i) {
            low.set(i, i < count);
            high.set(i, width - 1 - i < count);
        }
        REQUIRE(Binary::low_mask<T>(count) == static_cast<T>(low.to_ullong()));
        REQUIRE(Binary::high_mask<T>(count) == static_cast<T>(high.to_ullong()));
    }

    template<typename T>
    void check_range(size_t position, size_t count) {
        constexpr size_t width = std::numeric_limits<T>::digits;
        std::bitset<width> expected;
        for (size_t i = 0; i < width; ++i) {
            expected.set(i, i >= position && i - position < count);
        }
        REQUIRE(Binary::range_mask<T>(position, count) == static_cast<T>(expected.to_ullong()));
    }

    template<typename T>
    void check_all_counts() {
        constexpr size_t width = std::numeric_limits<T>::digits;
        for (size_t count = 0; count <= width + 2; ++count) {
            check_masks<T>(count);
        }
        check_masks<T>(max_size);
    }

    template<typename T>
    void check_all_ranges() {
        constexpr size_t width = std::numeric_limits<T>::digits;
        for (size_t position = 0; position <= width + 2; ++position) {
            for (size_t count = 0; count <= width + 2; ++count) {
                check_range<T>(position, count);
            }
        }
    }

    template<typename T>
    void check_extreme_ranges() {
        constexpr size_t width = std::numeric_limits<T>::digits;
        const std::array<size_t, 8> cases{0, 1, width - 1, width, width + 1, max_size / 2, max_size - 1, max_size};
        for (size_t position : cases) {
            for (size_t count : cases) {
                check_range<T>(position, count);
            }
        }
    }

    template<typename T>
    void check_random_ranges() {
        constexpr size_t width = std::numeric_limits<T>::digits;
        std::mt19937_64 random(0xB17A5);
        for (size_t i = 0; i < 4096; ++i) {
            const size_t position = static_cast<size_t>(random() % (width + 3));
            const size_t count = static_cast<size_t>(random() % (width + 3));
            check_range<T>(position, count);
            check_range<T>(position, static_cast<size_t>(random()));
            check_masks<T>(count);
        }
    }
}

TEST_CASE("BitMask low mask known patterns", "[bit][bit_mask]") {
    REQUIRE(Binary::low_mask<uint8_t>(0) == 0);
    REQUIRE(Binary::low_mask<uint8_t>(1) == 0x01);
    REQUIRE(Binary::low_mask<uint8_t>(5) == 0x1F);
    REQUIRE(Binary::low_mask<uint8_t>(8) == 0xFF);
    REQUIRE(Binary::low_mask<uint8_t>(9) == 0xFF);
}

TEST_CASE("BitMask high mask known patterns", "[bit][bit_mask]") {
    REQUIRE(Binary::high_mask<uint8_t>(0) == 0);
    REQUIRE(Binary::high_mask<uint8_t>(1) == 0x80);
    REQUIRE(Binary::high_mask<uint8_t>(5) == 0xF8);
    REQUIRE(Binary::high_mask<uint8_t>(8) == 0xFF);
    REQUIRE(Binary::high_mask<uint8_t>(9) == 0xFF);
}

TEST_CASE("BitMask range mask known patterns", "[bit][bit_mask]") {
    REQUIRE(Binary::range_mask<uint8_t>(2, 3) == 0x1C);
    REQUIRE(Binary::range_mask<uint8_t>(6, 4) == 0xC0);
    REQUIRE(Binary::range_mask<uint8_t>(0, 8) == 0xFF);
    REQUIRE(Binary::range_mask<uint8_t>(8, 4) == 0);
    REQUIRE(Binary::range_mask<uint8_t>(4, 0) == 0);
    REQUIRE(Binary::range_mask<uint64_t>(64, 1) == 0);
}

TEST_CASE("BitMask all low and high counts", "[bit][bit_mask]") {
    check_all_counts<uint8_t>();
    check_all_counts<uint16_t>();
    check_all_counts<uint32_t>();
    check_all_counts<uint64_t>();
}

TEST_CASE("BitMask exhaustive range parameters", "[bit][bit_mask][stress]") {
    check_all_ranges<uint8_t>();
    check_all_ranges<uint16_t>();
    check_all_ranges<uint32_t>();
    check_all_ranges<uint64_t>();
}

TEST_CASE("BitMask extreme size_t parameters", "[bit][bit_mask]") {
    check_extreme_ranges<uint8_t>();
    check_extreme_ranges<uint16_t>();
    check_extreme_ranges<uint32_t>();
    check_extreme_ranges<uint64_t>();
}

TEST_CASE("BitMask randomized parameters", "[bit][bit_mask][stress]") {
    check_random_ranges<uint8_t>();
    check_random_ranges<uint16_t>();
    check_random_ranges<uint32_t>();
    check_random_ranges<uint64_t>();
}
