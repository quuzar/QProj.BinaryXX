#include <catch2/catch_test_macros.hpp>
#include <endian/Endian.hpp>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <type_traits>

namespace {
    namespace Binary = QProj::Binary;

    static_assert(std::endian::native == std::endian::little || std::endian::native == std::endian::big);

    template<typename T>
    constexpr std::array<uint8_t, sizeof(T)> little_bytes(T value) {
        std::array<uint8_t, sizeof(T)> bytes{};
        for (size_t i = 0; i < bytes.size(); ++i)
            bytes[i] = static_cast<uint8_t>(static_cast<uint64_t>(value) >> (i * 8));
        return bytes;
    }

    template<typename T>
    constexpr std::array<uint8_t, sizeof(T)> big_bytes(T value) {
        std::array<uint8_t, sizeof(T)> bytes{};
        for (size_t i = 0; i < bytes.size(); ++i)
            bytes[i] = static_cast<uint8_t>(static_cast<uint64_t>(value) >> ((bytes.size() - 1 - i) * 8));
        return bytes;
    }

    template<typename T>
    constexpr bool check_compile_time() {
        constexpr T value = static_cast<T>(0x0123456789ABCDEFULL);
        constexpr T little = std::bit_cast<T>(little_bytes(value));
        constexpr T big = std::bit_cast<T>(big_bytes(value));
        return Binary::to_little_endian(value) == little &&
               Binary::to_big_endian(value) == big &&
               Binary::from_little_endian(little) == value &&
               Binary::from_big_endian(big) == value &&
               noexcept(Binary::to_little_endian(value)) &&
               noexcept(Binary::to_big_endian(value)) &&
               noexcept(Binary::from_little_endian(value)) &&
               noexcept(Binary::from_big_endian(value)) &&
               std::is_same_v<decltype(Binary::to_little_endian(value)), T> &&
               std::is_same_v<decltype(Binary::to_big_endian(value)), T> &&
               std::is_same_v<decltype(Binary::from_little_endian(value)), T> &&
               std::is_same_v<decltype(Binary::from_big_endian(value)), T>;
    }

    static_assert(check_compile_time<uint8_t>());
    static_assert(check_compile_time<uint16_t>());
    static_assert(check_compile_time<uint32_t>());
    static_assert(check_compile_time<uint64_t>());

    template<typename T>
    void check_endian(T value) {
        const auto little = little_bytes(value);
        const auto big = big_bytes(value);
        const T encoded_little = Binary::to_little_endian(value);
        const T encoded_big = Binary::to_big_endian(value);
        REQUIRE((std::bit_cast<std::array<uint8_t, sizeof(T)>>(encoded_little) == little));
        REQUIRE((std::bit_cast<std::array<uint8_t, sizeof(T)>>(encoded_big) == big));
        REQUIRE(Binary::from_little_endian(std::bit_cast<T>(little)) == value);
        REQUIRE(Binary::from_big_endian(std::bit_cast<T>(big)) == value);
        REQUIRE(Binary::from_little_endian(encoded_little) == value);
        REQUIRE(Binary::from_big_endian(encoded_big) == value);
        REQUIRE(Binary::to_little_endian(Binary::from_little_endian(value)) == value);
        REQUIRE(Binary::to_big_endian(Binary::from_big_endian(value)) == value);
    }

    template<typename T>
    void check_boundaries() {
        check_endian(T{0});
        check_endian(std::numeric_limits<T>::max());
        check_endian(static_cast<T>(0xAAAAAAAAAAAAAAAAULL));
        check_endian(static_cast<T>(0x5555555555555555ULL));
        check_endian(static_cast<T>(0xFF00FF00FF00FF00ULL));
        check_endian(static_cast<T>(0x00FF00FF00FF00FFULL));
        for (size_t bit = 0; bit < std::numeric_limits<T>::digits; ++bit) {
            const T value = static_cast<T>(uint64_t{1} << bit);
            check_endian(value);
            check_endian(static_cast<T>(~value));
        }
    }

    template<typename T>
    void check_random_endian() {
        std::mt19937_64 random(0xE0D1A123ULL);
        for (size_t i = 0; i < 65536; ++i)
            check_endian(static_cast<T>(random()));
    }
}

TEST_CASE("Endian known memory representations", "[endian]") {
    constexpr uint64_t value = 0x0123456789ABCDEFULL;
    constexpr std::array<uint8_t, 8> little{0xEF, 0xCD, 0xAB, 0x89, 0x67, 0x45, 0x23, 0x01};
    constexpr std::array<uint8_t, 8> big{0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF};
    REQUIRE((std::bit_cast<std::array<uint8_t, 8>>(Binary::to_little_endian(value)) == little));
    REQUIRE((std::bit_cast<std::array<uint8_t, 8>>(Binary::to_big_endian(value)) == big));
    REQUIRE(Binary::from_little_endian(std::bit_cast<uint64_t>(little)) == value);
    REQUIRE(Binary::from_big_endian(std::bit_cast<uint64_t>(big)) == value);
}

TEST_CASE("Endian native order and opposite order", "[endian]") {
    constexpr uint32_t value = 0x12345678u;
    if constexpr (std::endian::native == std::endian::little) {
        REQUIRE(Binary::to_little_endian(value) == value);
        REQUIRE(Binary::from_little_endian(value) == value);
        REQUIRE(Binary::to_big_endian(value) == 0x78563412u);
        REQUIRE(Binary::from_big_endian(value) == 0x78563412u);
    } else {
        REQUIRE(Binary::to_big_endian(value) == value);
        REQUIRE(Binary::from_big_endian(value) == value);
        REQUIRE(Binary::to_little_endian(value) == 0x78563412u);
        REQUIRE(Binary::from_little_endian(value) == 0x78563412u);
    }
}

TEST_CASE("Endian boundary and alternating patterns", "[endian]") {
    check_boundaries<uint8_t>();
    check_boundaries<uint16_t>();
    check_boundaries<uint32_t>();
    check_boundaries<uint64_t>();
}

TEST_CASE("Endian exhaustive uint8_t", "[endian][exhaustive]") {
    for (uint32_t value = 0; value <= std::numeric_limits<uint8_t>::max(); ++value)
        check_endian(static_cast<uint8_t>(value));
}

TEST_CASE("Endian exhaustive uint16_t", "[endian][exhaustive]") {
    for (uint32_t value = 0; value <= std::numeric_limits<uint16_t>::max(); ++value)
        check_endian(static_cast<uint16_t>(value));
}

TEST_CASE("Endian randomized uint32_t", "[endian][stress]") {
    check_random_endian<uint32_t>();
}

TEST_CASE("Endian randomized uint64_t", "[endian][stress]") {
    check_random_endian<uint64_t>();
}

TEST_CASE("Endian conversion between little and big representations", "[endian][stress]") {
    std::mt19937_64 random(0xB16E0DULL);
    for (size_t i = 0; i < 65536; ++i) {
        const uint64_t value = random();
        const auto little = std::bit_cast<uint64_t>(little_bytes(value));
        const auto big = std::bit_cast<uint64_t>(big_bytes(value));
        REQUIRE(Binary::to_big_endian(Binary::from_little_endian(little)) == big);
        REQUIRE(Binary::to_little_endian(Binary::from_big_endian(big)) == little);
    }
}
