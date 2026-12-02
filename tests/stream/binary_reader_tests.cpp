#include <catch2/catch_test_macros.hpp>
#include <stream/BinaryReader.hpp>
#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <random>
#include <vector>

using QProj::Binary::BinaryReader;

TEST_CASE("BinaryReader: empty buffers", "[BinaryReader]") {
    std::array<uint8_t, 4> buffer{1, 2, 3, 4};
    const auto original = buffer;
    BinaryReader null_stream(nullptr, buffer.size());
    BinaryReader zero_stream(buffer.data(), 0);

    for (auto* ptr : {&null_stream, &zero_stream}) {
        auto& stream = *ptr;
        REQUIRE(stream.size() == 0);
        REQUIRE(stream.position() == 0);
        REQUIRE(stream.remaining() == 0);
        REQUIRE(stream.empty());
        stream.seek(1);
        stream.skip(std::numeric_limits<size_t>::max());
        REQUIRE(stream.read<uint32_t>() == 0);
        stream.read(buffer.data(), buffer.size());
        stream.reset();
        REQUIRE(stream.position() == 0);
        REQUIRE(stream.empty());
    }
    REQUIRE(buffer == original);
}

TEST_CASE("BinaryReader: absolute and relative positioning", "[BinaryReader]") {
    std::array<uint8_t, 4> buffer{0x12, 0x34, 0x56, 0x78};
    const auto original = buffer;
    BinaryReader stream(buffer.data(), buffer.size());
    REQUIRE(stream.size() == 4);
    REQUIRE(stream.remaining() == 4);
    REQUIRE(stream.position() == 0);
    REQUIRE_FALSE(stream.empty());
    stream.seek(3);
    REQUIRE(stream.position() == 3);
    stream.seek(1);
    REQUIRE(stream.position() == 1);
    stream.skip(2);
    REQUIRE(stream.position() == 3);
    stream.skip(0);
    REQUIRE(stream.position() == 3);
    stream.seek(4);
    REQUIRE(stream.empty());
    REQUIRE(stream.remaining() == 0);
    stream.reset();
    REQUIRE(stream.position() == 0);
    REQUIRE(stream.remaining() == 4);
    REQUIRE(buffer == original);
}

TEST_CASE("BinaryReader: out of range positioning", "[BinaryReader]") {
    std::array<uint8_t, 4> buffer{};
    BinaryReader stream(buffer.data(), buffer.size());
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
    REQUIRE(stream.empty());
    stream.skip(1);
    REQUIRE(stream.position() == 4);
}

TEST_CASE("BinaryReader: native typed reads at unaligned positions", "[BinaryReader]") {
    std::array<uint8_t, 16> buffer{};
    const uint8_t a = 0xA5;
    const uint16_t b = 0x1234;
    const uint32_t c = 0x89ABCDEF;
    const uint64_t d = 0xFEDCBA9876543210ULL;
    std::memcpy(buffer.data(), &a, sizeof(a));
    std::memcpy(buffer.data() + 1, &b, sizeof(b));
    std::memcpy(buffer.data() + 3, &c, sizeof(c));
    std::memcpy(buffer.data() + 7, &d, sizeof(d));
    BinaryReader stream(buffer.data(), buffer.size());
    REQUIRE(stream.read<uint8_t>() == a);
    REQUIRE(stream.read<uint16_t>() == b);
    REQUIRE(stream.read<uint32_t>() == c);
    REQUIRE(stream.read<uint64_t>() == d);
    REQUIRE(stream.position() == 15);
    REQUIRE(stream.remaining() == 1);
}

TEST_CASE("BinaryReader: incomplete typed read leaves cursor unchanged", "[BinaryReader]") {
    const std::array<uint8_t, 3> buffer{0x11, 0x22, 0x33};
    BinaryReader stream(buffer.data(), buffer.size());
    REQUIRE(stream.read<uint32_t>() == 0);
    REQUIRE(stream.position() == 0);
    stream.seek(2);
    REQUIRE(stream.read<uint16_t>() == 0);
    REQUIRE(stream.position() == 2);
    REQUIRE(stream.read<uint8_t>() == 0x33);
    REQUIRE(stream.empty());
    REQUIRE(stream.read<uint8_t>() == 0);
    REQUIRE(stream.position() == 3);
}

TEST_CASE("BinaryReader: block read truncation and destination guards", "[BinaryReader]") {
    const std::array<uint8_t, 5> buffer{1, 2, 3, 4, 5};
    std::array<uint8_t, 7> dest{};
    dest.fill(0xAA);
    BinaryReader stream(buffer.data(), buffer.size());
    stream.seek(2);
    stream.read(dest.data() + 1, 5);
    const std::array<uint8_t, 7> expected{0xAA, 3, 4, 5, 0xAA, 0xAA, 0xAA};
    REQUIRE(dest == expected);
    REQUIRE(stream.empty());
    stream.read(dest.data(), 1);
    REQUIRE(dest == expected);
}

TEST_CASE("BinaryReader: null and zero length reads", "[BinaryReader]") {
    const std::array<uint8_t, 2> buffer{1, 2};
    uint8_t dest = 0xAA;
    BinaryReader stream(buffer.data(), buffer.size());
    stream.read(nullptr, 2);
    stream.read(&dest, 0);
    REQUIRE(stream.position() == 0);
    REQUIRE(dest == 0xAA);
    stream.read(&dest, 1);
    REQUIRE(dest == 1);
    REQUIRE(stream.position() == 1);
}

TEST_CASE("BinaryReader: randomized typed values", "[BinaryReader]") {
    std::mt19937_64 rng(0xBE12);
    std::array<uint8_t, 17> buffer{};
    BinaryReader stream(buffer.data() + 1, 16);

    for (size_t i = 0; i < 65536; ++i) {
        const uint64_t value = rng();
        const size_t pos = static_cast<size_t>(rng() % 9);
        stream.seek(pos);
        std::memcpy(buffer.data() + 1 + pos, &value, sizeof(value));
        REQUIRE(stream.read<uint64_t>() == value);
        REQUIRE(stream.position() == pos + sizeof(value));
        REQUIRE(stream.remaining() == 16 - pos - sizeof(value));
    }
}

TEST_CASE("BinaryReader: large block transfer", "[BinaryReader]") {
    constexpr size_t count = 1u << 20;
    std::vector<uint8_t> src(count);
    std::vector<uint8_t> dest(count + 2, 0xAA);
    std::mt19937_64 rng(0x3124);
    for (auto& byte : src)
        byte = static_cast<uint8_t>(rng());
    BinaryReader stream(src.data(), count);
    stream.read(dest.data() + 1, count);
    REQUIRE(stream.empty());
    REQUIRE(dest.front() == 0xAA);
    REQUIRE(dest.back() == 0xAA);
    for (size_t i = 0; i < count; ++i)
        REQUIRE(dest[i + 1] == src[i]);
}
