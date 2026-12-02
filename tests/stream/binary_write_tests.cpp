#include <catch2/catch_test_macros.hpp>
#include <stream/BinaryWriter.hpp>
#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <random>
#include <vector>

using QProj::Binary::BinaryWriter;

TEST_CASE("BinaryWriter: empty buffers", "[BinaryWriter]") {
    std::array<uint8_t, 4> buffer{1, 2, 3, 4};
    const auto original = buffer;
    BinaryWriter null_stream(nullptr, buffer.size());
    BinaryWriter zero_stream(buffer.data(), 0);

    for (auto* ptr : {&null_stream, &zero_stream}) {
        auto& stream = *ptr;
        REQUIRE(stream.size() == 0);
        REQUIRE(stream.position() == 0);
        REQUIRE(stream.remaining() == 0);
        REQUIRE(stream.full());
        stream.seek(1);
        stream.skip(std::numeric_limits<size_t>::max());
        stream.write(uint32_t{1});
        stream.write(buffer.data(), buffer.size());
        stream.reset();
        REQUIRE(stream.position() == 0);
        REQUIRE(stream.full());
    }
    REQUIRE(buffer == original);
}

TEST_CASE("BinaryWriter: absolute and relative positioning", "[BinaryWriter]") {
    std::array<uint8_t, 4> buffer{0x12, 0x34, 0x56, 0x78};
    const auto original = buffer;
    BinaryWriter stream(buffer.data(), buffer.size());
    REQUIRE(stream.size() == 4);
    REQUIRE(stream.remaining() == 4);
    REQUIRE(stream.position() == 0);
    REQUIRE_FALSE(stream.full());
    stream.seek(3);
    REQUIRE(stream.position() == 3);
    stream.seek(1);
    REQUIRE(stream.position() == 1);
    stream.skip(2);
    REQUIRE(stream.position() == 3);
    stream.skip(0);
    REQUIRE(stream.position() == 3);
    stream.seek(4);
    REQUIRE(stream.full());
    REQUIRE(stream.remaining() == 0);
    stream.reset();
    REQUIRE(stream.position() == 0);
    REQUIRE(stream.remaining() == 4);
    REQUIRE(buffer == original);
}

TEST_CASE("BinaryWriter: out of range positioning", "[BinaryWriter]") {
    std::array<uint8_t, 4> buffer{};
    BinaryWriter stream(buffer.data(), buffer.size());
    stream.seek(1);
    stream.seek(5);
    REQUIRE(stream.position() == 1);
    stream.seek(std::numeric_limits<size_t>::max());
    REQUIRE(stream.position() == 1);
    stream.skip(4);
    REQUIRE(stream.position() == 1);
    stream.skip(std::numeric_limits<size_t>::max());
    REQUIRE(stream.position() == 1);
    REQUIRE(stream.remaining() == 3);
    stream.skip(3);
    REQUIRE(stream.full());
    stream.skip(1);
    REQUIRE(stream.position() == 4);
}

TEST_CASE("BinaryWriter: native typed writes at unaligned positions", "[BinaryWriter]") {
    std::array<uint8_t, 16> buffer{};
    std::array<uint8_t, 16> expected{};
    buffer.fill(0xAA);
    expected.fill(0xAA);
    const uint8_t a = 0xA5;
    const uint16_t b = 0x1234;
    const uint32_t c = 0x89ABCDEF;
    const uint64_t d = 0xFEDCBA9876543210ULL;
    std::memcpy(expected.data(), &a, sizeof(a));
    std::memcpy(expected.data() + 1, &b, sizeof(b));
    std::memcpy(expected.data() + 3, &c, sizeof(c));
    std::memcpy(expected.data() + 7, &d, sizeof(d));
    BinaryWriter stream(buffer.data(), buffer.size());
    stream.write(a);
    stream.write(b);
    stream.write(c);
    stream.write(d);
    REQUIRE(buffer == expected);
    REQUIRE(stream.position() == 15);
    REQUIRE(stream.remaining() == 1);
}

TEST_CASE("BinaryWriter: incomplete typed write leaves memory unchanged", "[BinaryWriter]") {
    std::array<uint8_t, 3> buffer{0x11, 0x22, 0x33};
    const auto original = buffer;
    BinaryWriter stream(buffer.data(), buffer.size());
    stream.write(uint32_t{0xFFFFFFFF});
    REQUIRE(stream.position() == 0);
    REQUIRE(buffer == original);
    stream.seek(2);
    stream.write(uint16_t{0xFFFF});
    REQUIRE(stream.position() == 2);
    REQUIRE(buffer == original);
    stream.write(uint8_t{0xAA});
    REQUIRE(buffer[2] == 0xAA);
    REQUIRE(stream.full());
    stream.write(uint8_t{0});
    REQUIRE(buffer[2] == 0xAA);
}

TEST_CASE("BinaryWriter: block write truncation and buffer guards", "[BinaryWriter]") {
    const std::array<uint8_t, 5> src{1, 2, 3, 4, 5};
    std::array<uint8_t, 7> buffer{};
    buffer.fill(0xAA);
    BinaryWriter stream(buffer.data() + 1, 5);
    stream.seek(2);
    stream.write(src.data(), src.size());
    const std::array<uint8_t, 7> expected{0xAA, 0xAA, 0xAA, 1, 2, 3, 0xAA};
    REQUIRE(buffer == expected);
    REQUIRE(stream.full());
    stream.write(src.data(), 1);
    REQUIRE(buffer == expected);
}

TEST_CASE("BinaryWriter: zero length and null source writes", "[BinaryWriter]") {
    std::array<uint8_t, 2> buffer{1, 2};
    const auto original = buffer;
    const uint8_t src = 0xAA;
    BinaryWriter stream(buffer.data(), buffer.size());
    stream.write(nullptr, 2);
    stream.write(&src, 0);
    REQUIRE(stream.position() == 0);
    REQUIRE(buffer == original);
    stream.write(src);
    REQUIRE(buffer[0] == src);
    REQUIRE(stream.position() == 1);
}

TEST_CASE("BinaryWriter: randomized typed values", "[BinaryWriter]") {
    std::mt19937_64 rng(0xBE12);
    std::array<uint8_t, 17> buffer{};
    BinaryWriter stream(buffer.data() + 1, 16);

    for (size_t i = 0; i < 65536; ++i) {
        const uint64_t value = rng();
        const size_t pos = static_cast<size_t>(rng() % 9);
        stream.seek(pos);
        auto expected = buffer;
        std::memcpy(expected.data() + 1 + pos, &value, sizeof(value));
        stream.write(value);
        REQUIRE(buffer == expected);
        REQUIRE(stream.position() == pos + sizeof(value));
        REQUIRE(stream.remaining() == 16 - pos - sizeof(value));
    }
}

TEST_CASE("BinaryWriter: large block transfer", "[BinaryWriter]") {
    constexpr size_t count = 1u << 20;
    std::vector<uint8_t> src(count);
    std::vector<uint8_t> dest(count + 2, 0xAA);
    std::mt19937_64 rng(0x3124);
    for (auto& byte : src)
        byte = static_cast<uint8_t>(rng());
    BinaryWriter stream(dest.data() + 1, count);
    stream.write(src.data(), count);
    REQUIRE(stream.full());
    REQUIRE(dest.front() == 0xAA);
    REQUIRE(dest.back() == 0xAA);
    for (size_t i = 0; i < count; ++i)
        REQUIRE(dest[i + 1] == src[i]);
}
