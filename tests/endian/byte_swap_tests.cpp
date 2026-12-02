#include <catch2/catch_test_macros.hpp>
#include <endian/ByteSwap.hpp>
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <type_traits>

namespace {
    namespace Binary = QProj::Binary;

    template<typename T>
    constexpr bool check_compile_time() {
        constexpr T value = static_cast<T>(0x123456789ABCDEF0ULL);
        return Binary::byte_swap(value) == std::byteswap(value) &&
               Binary::byte_swap(Binary::byte_swap(value)) == value &&
               Binary::byte_swap(T{0}) == T{0} &&
               Binary::byte_swap(std::numeric_limits<T>::max()) == std::numeric_limits<T>::max() &&
               noexcept(Binary::byte_swap(value)) &&
               std::is_same_v<decltype(Binary::byte_swap(value)), T>;
    }

    static_assert(check_compile_time<uint8_t>());
    static_assert(check_compile_time<uint16_t>());
    static_assert(check_compile_time<uint32_t>());
    static_assert(check_compile_time<uint64_t>());
    static_assert(Binary::byte_swap(uint16_t{0x1234}) == 0x3412);
    static_assert(Binary::byte_swap(uint32_t{0x12345678}) == 0x78563412);
    static_assert(Binary::byte_swap(uint64_t{0x0123456789ABCDEFULL}) == 0xEFCDAB8967452301ULL);

    template<typename T>
    void check_swap(T value) {
        auto expected = std::bit_cast<std::array<uint8_t, sizeof(T)>>(value);
        std::reverse(expected.begin(), expected.end());
        const T result = Binary::byte_swap(value);
        REQUIRE(result == std::byteswap(value));
        REQUIRE((std::bit_cast<std::array<uint8_t, sizeof(T)>>(result) == expected));
        REQUIRE(Binary::byte_swap(result) == value);
    }

    template<typename T>
    void check_boundaries() {
        check_swap(T{0});
        check_swap(std::numeric_limits<T>::max());
        check_swap(static_cast<T>(0xAAAAAAAAAAAAAAAAULL));
        check_swap(static_cast<T>(0x5555555555555555ULL));
        check_swap(static_cast<T>(0xFF00FF00FF00FF00ULL));
        check_swap(static_cast<T>(0x00FF00FF00FF00FFULL));
        for (size_t bit = 0; bit < std::numeric_limits<T>::digits; ++bit) {
            const T value = static_cast<T>(uint64_t{1} << bit);
            check_swap(value);
            check_swap(static_cast<T>(~value));
        }
    }

    template<typename T>
    void check_random_swap() {
        std::mt19937_64 random(0xB17E5A9ULL);
        for (size_t i = 0; i < 65536; ++i)
            check_swap(static_cast<T>(random()));
    }
}

TEST_CASE("ByteSwap known representations", "[endian][byte_swap]") {
    REQUIRE(Binary::byte_swap(uint8_t{0xAB}) == 0xAB);
    REQUIRE(Binary::byte_swap(uint16_t{0x1234}) == 0x3412);
    REQUIRE(Binary::byte_swap(uint32_t{0x12345678}) == 0x78563412);
    REQUIRE(Binary::byte_swap(uint64_t{0x0123456789ABCDEFULL}) == 0xEFCDAB8967452301ULL);
    REQUIRE(Binary::byte_swap(uint64_t{0x00000000000000FFULL}) == 0xFF00000000000000ULL);
    REQUIRE(Binary::byte_swap(uint64_t{0xFF00000000000000ULL}) == 0x00000000000000FFULL);
}

TEST_CASE("ByteSwap boundary and alternating patterns", "[endian][byte_swap]") {
    check_boundaries<uint8_t>();
    check_boundaries<uint16_t>();
    check_boundaries<uint32_t>();
    check_boundaries<uint64_t>();
}

TEST_CASE("ByteSwap exhaustive uint8_t", "[endian][byte_swap][exhaustive]") {
    for (uint32_t value = 0; value <= std::numeric_limits<uint8_t>::max(); ++value) {
        const auto input = static_cast<uint8_t>(value);
        REQUIRE(Binary::byte_swap(input) == input);
        check_swap(input);
    }
}

TEST_CASE("ByteSwap exhaustive uint16_t", "[endian][byte_swap][exhaustive]") {
    for (uint32_t value = 0; value <= std::numeric_limits<uint16_t>::max(); ++value)
        check_swap(static_cast<uint16_t>(value));
}

TEST_CASE("ByteSwap every byte value at every position", "[endian][byte_swap][exhaustive]") {
    for (size_t position = 0; position < sizeof(uint64_t); ++position) {
        for (uint64_t byte = 0; byte <= 0xFF; ++byte) {
            const uint64_t value = byte << (position * 8);
            const uint64_t expected = byte << ((sizeof(uint64_t) - 1 - position) * 8);
            REQUIRE(Binary::byte_swap(value) == expected);
        }
    }
}

TEST_CASE("ByteSwap randomized uint32_t", "[endian][byte_swap][stress]") {
    check_random_swap<uint32_t>();
}

TEST_CASE("ByteSwap randomized uint64_t", "[endian][byte_swap][stress]") {
    check_random_swap<uint64_t>();
}
