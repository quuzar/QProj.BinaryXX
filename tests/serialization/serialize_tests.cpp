#include <catch2/catch_test_macros.hpp>
#include <serialization/Serialize.hpp>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <vector>

using QProj::Binary::BinaryWriter;
using QProj::Binary::serialize;

namespace {
    constexpr std::array orders{std::endian::native, std::endian::little, std::endian::big};

    template<typename T>
    std::array<uint8_t, sizeof(T)> expected_bytes(T value, std::endian order) {
        std::array<uint8_t, sizeof(T)> result{};
        for (size_t i = 0; i < result.size(); ++i) {
            auto index = order == std::endian::little ? i : result.size() - 1 - i;
            result[i] = static_cast<uint8_t>(static_cast<uint64_t>(value) >> (index * 8));
        }
        return result;
    }

    template<typename T>
    void check_value(T value, std::endian order) {
        std::array<uint8_t, sizeof(T) + 2> buffer{};
        buffer.fill(0xA5);
        BinaryWriter writer(buffer.data() + 1, sizeof(T));
        const auto expected = expected_bytes(value, order);
        REQUIRE(serialize(writer, value, order));
        REQUIRE(writer.position() == sizeof(T));
        REQUIRE(writer.remaining() == 0);
        REQUIRE(writer.full());
        REQUIRE(buffer.front() == 0xA5);
        REQUIRE(buffer.back() == 0xA5);
        for (size_t i = 0; i < expected.size(); ++i)
            REQUIRE(buffer[i + 1] == expected[i]);
    }

    template<typename T>
    void check_boundaries() {
        for (auto order : orders) {
            check_value(T{0}, order);
            check_value(T{1}, order);
            check_value(std::numeric_limits<T>::max(), order);
            for (size_t bit = 0; bit < sizeof(T) * 8; ++bit)
                check_value(static_cast<T>(uint64_t{1} << bit), order);
        }
    }

    template<typename T>
    void check_random(std::mt19937_64& random) {
        for (size_t i = 0; i < 8192; ++i) {
            auto value = static_cast<T>(random());
            for (auto order : orders)
                check_value(value, order);
        }
    }
}

TEST_CASE("Serialize: unsigned integer boundaries", "[Serialize]") {
    check_boundaries<uint8_t>();
    check_boundaries<uint16_t>();
    check_boundaries<uint32_t>();
    check_boundaries<uint64_t>();
}

TEST_CASE("Serialize: known byte representations", "[Serialize]") {
    for (auto order : orders) {
        check_value(uint8_t{0xAB}, order);
        check_value(uint16_t{0x1234}, order);
        check_value(uint32_t{0x12345678}, order);
        check_value(uint64_t{0x0123456789ABCDEF}, order);
    }
}

TEST_CASE("Serialize: default native order and sequential values", "[Serialize]") {
    std::array<uint8_t, 15> buffer{};
    BinaryWriter writer(buffer.data(), buffer.size());
    REQUIRE(serialize(writer, uint8_t{0xAB}));
    REQUIRE(serialize(writer, uint16_t{0x1234}));
    REQUIRE(serialize(writer, uint32_t{0x12345678}));
    REQUIRE(serialize(writer, uint64_t{0x0123456789ABCDEF}));
    REQUIRE(writer.full());
    REQUIRE(buffer[0] == 0xAB);
    const auto check = [&]<typename T>(T value, size_t offset) {
        const auto bytes = expected_bytes(value, std::endian::native);
        for (size_t i = 0; i < bytes.size(); ++i)
            REQUIRE(buffer[offset + i] == bytes[i]);
    };
    check(uint16_t{0x1234}, 1);
    check(uint32_t{0x12345678}, 3);
    check(uint64_t{0x0123456789ABCDEF}, 7);
}

TEST_CASE("Serialize: arrays preserve element order", "[Serialize]") {
    const std::array<uint32_t, 4> values{0x12345678, 0, 0xABCDEF01, 0xFFFFFFFF};
    for (auto order : orders) {
        std::array<uint8_t, 18> buffer{};
        buffer.fill(0xA5);
        BinaryWriter writer(buffer.data(), buffer.size());
        writer.seek(1);
        REQUIRE(serialize(writer, values.data(), values.size(), order));
        REQUIRE(writer.position() == 17);
        REQUIRE(writer.remaining() == 1);
        REQUIRE(buffer.front() == 0xA5);
        REQUIRE(buffer.back() == 0xA5);
        for (size_t i = 0; i < values.size(); ++i) {
            const auto bytes = expected_bytes(values[i], order);
            for (size_t j = 0; j < bytes.size(); ++j)
                REQUIRE(buffer[1 + i * sizeof(uint32_t) + j] == bytes[j]);
        }
    }
}

TEST_CASE("Serialize: insufficient scalar capacity is transactional", "[Serialize]") {
    for (size_t remaining = 0; remaining < sizeof(uint64_t); ++remaining) {
        std::array<uint8_t, 9> buffer{};
        buffer.fill(0xA5);
        const auto original = buffer;
        BinaryWriter writer(buffer.data(), remaining + 1);
        writer.seek(1);
        for (auto order : orders) {
            REQUIRE_FALSE(serialize(writer, uint64_t{0x0123456789ABCDEF}, order));
            REQUIRE(writer.position() == 1);
            REQUIRE(writer.remaining() == remaining);
            REQUIRE(buffer == original);
        }
    }
}

TEST_CASE("Serialize: insufficient array capacity and overflow counts", "[Serialize]") {
    const std::array<uint32_t, 3> values{1, 2, 3};
    std::array<uint8_t, 12> buffer{};
    buffer.fill(0xA5);
    const auto original = buffer;
    BinaryWriter writer(buffer.data(), buffer.size());
    writer.seek(1);
    for (auto order : orders) {
        REQUIRE_FALSE(serialize(writer, values.data(), values.size(), order));
        REQUIRE_FALSE(serialize(writer, values.data(), std::numeric_limits<size_t>::max(), order));
        REQUIRE_FALSE(serialize(writer, values.data(), std::numeric_limits<size_t>::max() / sizeof(uint32_t) + 1, order));
        REQUIRE(writer.position() == 1);
        REQUIRE(writer.remaining() == 11);
        REQUIRE(buffer == original);
    }
}

TEST_CASE("Serialize: empty sequence and empty stream", "[Serialize]") {
    BinaryWriter writer(nullptr, 0);
    uint32_t value = 0x12345678;
    for (auto order : orders) {
        REQUIRE(serialize(writer, static_cast<const uint32_t*>(nullptr), 0, order));
        REQUIRE_FALSE(serialize(writer, value, order));
        REQUIRE_FALSE(serialize(writer, &value, 1, order));
        REQUIRE(writer.position() == 0);
        REQUIRE(writer.full());
    }
    std::array<uint8_t, 4> buffer{1, 2, 3, 4};
    const auto original = buffer;
    BinaryWriter nonempty(buffer.data(), buffer.size());
    nonempty.seek(2);
    REQUIRE(serialize(nonempty, &value, 0));
    REQUIRE(nonempty.position() == 2);
    REQUIRE(buffer == original);
}

TEST_CASE("Serialize: large array with independent byte reference", "[Serialize]") {
    std::mt19937_64 random(0xB17A1234);
    std::vector<uint64_t> values(65536);
    for (auto& value : values)
        value = random();
    std::vector<uint8_t> buffer(values.size() * sizeof(uint64_t));
    for (auto order : orders) {
        BinaryWriter writer(buffer.data(), buffer.size());
        REQUIRE(serialize(writer, values.data(), values.size(), order));
        REQUIRE(writer.full());
        for (size_t i = 0; i < values.size(); ++i) {
            const auto bytes = expected_bytes(values[i], order);
            for (size_t j = 0; j < bytes.size(); ++j)
                REQUIRE(buffer[i * sizeof(uint64_t) + j] == bytes[j]);
        }
    }
}

TEST_CASE("Serialize: exhaustive uint8 and uint16 values", "[Serialize]") {
    for (uint32_t i = 0; i <= 0xFFFF; ++i) {
        for (auto order : orders) {
            check_value(static_cast<uint16_t>(i), order);
            if (i <= 0xFF)
                check_value(static_cast<uint8_t>(i), order);
        }
    }
}

TEST_CASE("Serialize: random uint32 and uint64 values", "[Serialize]") {
    std::mt19937_64 random(0x9234ABCD);
    check_random<uint32_t>(random);
    check_random<uint64_t>(random);
}
