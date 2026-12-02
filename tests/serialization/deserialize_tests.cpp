#include <catch2/catch_test_macros.hpp>
#include <serialization/Deserialize.hpp>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <vector>

using QProj::Binary::BinaryReader;
using QProj::Binary::deserialize;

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
    void check_value(T expected, std::endian order) {
        std::array<uint8_t, sizeof(T) + 2> buffer{};
        buffer.fill(0xA5);
        const auto bytes = expected_bytes(expected, order);
        for (size_t i = 0; i < bytes.size(); ++i)
            buffer[i + 1] = bytes[i];
        const auto original = buffer;
        BinaryReader reader(buffer.data() + 1, sizeof(T));
        T value = static_cast<T>(~expected);
        REQUIRE(deserialize(reader, value, order));
        REQUIRE(value == expected);
        REQUIRE(reader.position() == sizeof(T));
        REQUIRE(reader.remaining() == 0);
        REQUIRE(reader.empty());
        REQUIRE(buffer == original);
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

TEST_CASE("Deserialize: unsigned integer boundaries", "[Deserialize]") {
    check_boundaries<uint8_t>();
    check_boundaries<uint16_t>();
    check_boundaries<uint32_t>();
    check_boundaries<uint64_t>();
}

TEST_CASE("Deserialize: known byte representations", "[Deserialize]") {
    for (auto order : orders) {
        check_value(uint8_t{0xAB}, order);
        check_value(uint16_t{0x1234}, order);
        check_value(uint32_t{0x12345678}, order);
        check_value(uint64_t{0x0123456789ABCDEF}, order);
    }
}

TEST_CASE("Deserialize: default native order and sequential values", "[Deserialize]") {
    std::array<uint8_t, 15> buffer{};
    const auto put = [&]<typename T>(T value, size_t offset) {
        const auto bytes = expected_bytes(value, std::endian::native);
        for (size_t i = 0; i < bytes.size(); ++i)
            buffer[offset + i] = bytes[i];
    };
    put(uint8_t{0xAB}, 0);
    put(uint16_t{0x1234}, 1);
    put(uint32_t{0x12345678}, 3);
    put(uint64_t{0x0123456789ABCDEF}, 7);
    const auto original = buffer;
    BinaryReader reader(buffer.data(), buffer.size());
    uint8_t a{};
    uint16_t b{};
    uint32_t c{};
    uint64_t d{};
    REQUIRE(deserialize(reader, a));
    REQUIRE(deserialize(reader, b));
    REQUIRE(deserialize(reader, c));
    REQUIRE(deserialize(reader, d));
    REQUIRE(a == 0xAB);
    REQUIRE(b == 0x1234);
    REQUIRE(c == 0x12345678);
    REQUIRE(d == 0x0123456789ABCDEF);
    REQUIRE(reader.empty());
    REQUIRE(buffer == original);
}

TEST_CASE("Deserialize: arrays preserve element order and destination guards", "[Deserialize]") {
    const std::array<uint32_t, 4> values{0x12345678, 0, 0xABCDEF01, 0xFFFFFFFF};
    for (auto order : orders) {
        std::array<uint8_t, 18> buffer{};
        for (size_t i = 0; i < values.size(); ++i) {
            const auto bytes = expected_bytes(values[i], order);
            for (size_t j = 0; j < bytes.size(); ++j)
                buffer[1 + i * sizeof(uint32_t) + j] = bytes[j];
        }
        const auto original = buffer;
        std::array<uint32_t, 6> output{};
        output.fill(0xA5A5A5A5);
        BinaryReader reader(buffer.data(), buffer.size());
        reader.seek(1);
        REQUIRE(deserialize(reader, output.data() + 1, values.size(), order));
        REQUIRE(reader.position() == 17);
        REQUIRE(reader.remaining() == 1);
        REQUIRE(output.front() == 0xA5A5A5A5);
        REQUIRE(output.back() == 0xA5A5A5A5);
        for (size_t i = 0; i < values.size(); ++i)
            REQUIRE(output[i + 1] == values[i]);
        REQUIRE(buffer == original);
    }
}

TEST_CASE("Deserialize: insufficient scalar data is transactional", "[Deserialize]") {
    for (size_t remaining = 0; remaining < sizeof(uint64_t); ++remaining) {
        std::array<uint8_t, 9> buffer{};
        buffer.fill(0xA5);
        BinaryReader reader(buffer.data(), remaining + 1);
        reader.seek(1);
        for (auto order : orders) {
            uint64_t value = 0x0123456789ABCDEF;
            REQUIRE_FALSE(deserialize(reader, value, order));
            REQUIRE(value == 0x0123456789ABCDEF);
            REQUIRE(reader.position() == 1);
            REQUIRE(reader.remaining() == remaining);
        }
    }
}

TEST_CASE("Deserialize: insufficient array data and overflow counts", "[Deserialize]") {
    const std::array<uint8_t, 12> buffer{};
    std::array<uint32_t, 3> values{1, 2, 3};
    const auto original = values;
    BinaryReader reader(buffer.data(), buffer.size());
    reader.seek(1);
    for (auto order : orders) {
        REQUIRE_FALSE(deserialize(reader, values.data(), values.size(), order));
        REQUIRE_FALSE(deserialize(reader, values.data(), std::numeric_limits<size_t>::max(), order));
        REQUIRE_FALSE(deserialize(reader, values.data(), std::numeric_limits<size_t>::max() / sizeof(uint32_t) + 1, order));
        REQUIRE(reader.position() == 1);
        REQUIRE(reader.remaining() == 11);
        REQUIRE(values == original);
    }
}

TEST_CASE("Deserialize: empty sequence and empty stream", "[Deserialize]") {
    BinaryReader reader(nullptr, 0);
    uint32_t value = 0x12345678;
    for (auto order : orders) {
        REQUIRE(deserialize(reader, static_cast<uint32_t*>(nullptr), 0, order));
        REQUIRE_FALSE(deserialize(reader, value, order));
        REQUIRE_FALSE(deserialize(reader, &value, 1, order));
        REQUIRE(value == 0x12345678);
        REQUIRE(reader.position() == 0);
        REQUIRE(reader.empty());
    }
    const std::array<uint8_t, 4> buffer{1, 2, 3, 4};
    BinaryReader nonempty(buffer.data(), buffer.size());
    nonempty.seek(2);
    REQUIRE(deserialize(nonempty, &value, 0));
    REQUIRE(nonempty.position() == 2);
    REQUIRE(value == 0x12345678);
}

TEST_CASE("Deserialize: large array with independent byte reference", "[Deserialize]") {
    std::mt19937_64 random(0xB17A1234);
    std::vector<uint64_t> values(65536);
    for (auto& value : values)
        value = random();
    std::vector<uint8_t> buffer(values.size() * sizeof(uint64_t));
    std::vector<uint64_t> output(values.size());
    for (auto order : orders) {
        for (size_t i = 0; i < values.size(); ++i) {
            const auto bytes = expected_bytes(values[i], order);
            for (size_t j = 0; j < bytes.size(); ++j)
                buffer[i * sizeof(uint64_t) + j] = bytes[j];
        }
        BinaryReader reader(buffer.data(), buffer.size());
        REQUIRE(deserialize(reader, output.data(), output.size(), order));
        REQUIRE(reader.empty());
        REQUIRE(output == values);
    }
}

TEST_CASE("Deserialize: exhaustive uint8 and uint16 values", "[Deserialize]") {
    for (uint32_t i = 0; i <= 0xFFFF; ++i) {
        for (auto order : orders) {
            check_value(static_cast<uint16_t>(i), order);
            if (i <= 0xFF)
                check_value(static_cast<uint8_t>(i), order);
        }
    }
}

TEST_CASE("Deserialize: random uint32 and uint64 values", "[Deserialize]") {
    std::mt19937_64 random(0x9234ABCD);
    check_random<uint32_t>(random);
    check_random<uint64_t>(random);
}
