#include <catch2/catch_test_macros.hpp>
#include <stream/BitReader.hpp>
#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <random>
#include <vector>

using QProj::Binary::BitReader;

TEST_CASE("BitReader: empty buffers", "[BitReader]") {
    std::array<uint8_t, 4> buffer{1, 2, 3, 4};
    const auto original = buffer;
    BitReader null_stream(nullptr, buffer.size());
    BitReader zero_stream(buffer.data(), 0);

    for (auto* ptr : {&null_stream, &zero_stream}) {
        auto& stream = *ptr;
        REQUIRE(stream.size() == 0);
        REQUIRE(stream.position() == 0);
        REQUIRE(stream.remaining() == 0);
        REQUIRE(stream.empty());
        stream.seek(1);
        stream.skip(std::numeric_limits<size_t>::max());
        REQUIRE(stream.read_bit() == false);
        REQUIRE(stream.read_bits<uint32_t>(1) == 0);
        stream.reset();
        REQUIRE(stream.position() == 0);
        REQUIRE(stream.empty());
    }
    REQUIRE(buffer == original);
}

TEST_CASE("BitReader: absolute and relative positioning", "[BitReader]") {
    std::array<uint8_t, 4> buffer{0x12, 0x34, 0x56, 0x78};
    const auto original = buffer;
    BitReader stream(buffer.data(), buffer.size());
    REQUIRE(stream.size() == 32);
    REQUIRE(stream.remaining() == 32);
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
    stream.seek(32);
    REQUIRE(stream.empty());
    REQUIRE(stream.remaining() == 0);
    stream.reset();
    REQUIRE(stream.position() == 0);
    REQUIRE(stream.remaining() == 32);
    REQUIRE(buffer == original);
}

TEST_CASE("BitReader: out of range positioning", "[BitReader]") {
    std::array<uint8_t, 4> buffer{};
    BitReader stream(buffer.data(), buffer.size());
    stream.seek(1);
    stream.seek(33);
    REQUIRE(stream.position() == 1);
    stream.seek(std::numeric_limits<size_t>::max());
    REQUIRE(stream.position() == 1);
    stream.skip(32);
    REQUIRE(stream.position() == 1);
    stream.skip(std::numeric_limits<size_t>::max());
    REQUIRE(stream.position() == 1);
    REQUIRE(stream.remaining() == 31);
    stream.skip(31);
    REQUIRE(stream.empty());
    stream.skip(1);
    REQUIRE(stream.position() == 32);
}

TEST_CASE("BitReader: alignment preserves memory", "[BitReader]") {
    std::array<uint8_t, 4> buffer{0x12, 0x34, 0x56, 0x78};
    const auto original = buffer;
    BitReader stream(buffer.data(), buffer.size());
    for (size_t pos = 0; pos <= 32; ++pos) {
        stream.seek(pos);
        stream.align();
        REQUIRE(stream.position() == ((pos + 7) / 8) * 8);
        REQUIRE(stream.remaining() == 32 - stream.position());
        const auto aligned = stream.position();
        stream.align();
        REQUIRE(stream.position() == aligned);
    }
    REQUIRE(buffer == original);
}

TEST_CASE("BitReader: single bits in LSB first order", "[BitReader]") {
    std::array<uint8_t, 2> buffer{0xB2, 0x6C};
    BitReader stream(buffer.data(), buffer.size());
    const std::array<bool, 16> expected{false, true, false, false, true, true, false, true,
                                        false, false, true, true, false, true, true, false};
    for (bool bit : expected)
        REQUIRE(stream.read_bit() == bit);
    REQUIRE(stream.empty());
    REQUIRE_FALSE(stream.read_bit());
    REQUIRE(stream.position() == 16);
}

TEST_CASE("BitReader: cross byte fields", "[BitReader]") {
    std::array<uint8_t, 2> buffer{0xB2, 0x6C};
    BitReader stream(buffer.data(), buffer.size());
    stream.seek(6);
    REQUIRE(stream.read_bits<uint8_t>(6) == 0x32);
    REQUIRE(stream.position() == 12);
    REQUIRE(stream.remaining() == 4);
}

TEST_CASE("BitReader: invalid widths and incomplete operations", "[BitReader]") {
    std::array<uint8_t, 2> buffer{0xAA, 0x55};
    const auto original = buffer;
    BitReader stream(buffer.data(), buffer.size());
    stream.seek(1);
    REQUIRE(stream.read_bits<uint8_t>(9) == 0);
    REQUIRE(stream.read_bits<uint64_t>(0) == 0);
    REQUIRE(stream.read_bits<uint64_t>(std::numeric_limits<size_t>::max()) == 0);
    REQUIRE(stream.position() == 1);
    stream.seek(15);
    REQUIRE(stream.read_bits<uint16_t>(2) == 0);
    REQUIRE(stream.position() == 15);
    REQUIRE(buffer == original);
}

TEST_CASE("BitReader: exhaustive byte values and subranges", "[BitReader]") {
    for (unsigned raw = 0; raw < 256; ++raw) {
        for (size_t pos = 0; pos <= 8; ++pos) {
            for (size_t count = 0; count <= 8 - pos; ++count) {
                uint8_t byte = static_cast<uint8_t>(raw);
                BitReader stream(&byte, 1);
                stream.seek(pos);
                std::bitset<8> expected(0);
                const std::bitset<8> source(raw);
                for (size_t i = 0; i < count; ++i)
                    expected[i] = source[pos + i];
                REQUIRE(stream.read_bits<uint8_t>(count) == expected.to_ulong());
                REQUIRE(stream.position() == pos + count);
            }
        }
    }
}

TEST_CASE("BitReader: randomized uint16_t fields", "[BitReader]") {
    std::mt19937_64 rng(0xA871 + 16);
    for (size_t iteration = 0; iteration < 8192; ++iteration) {
        std::array<uint8_t, 10> buffer{};
        for (auto& byte : buffer)
            byte = static_cast<uint8_t>(rng());
        const size_t pos = static_cast<size_t>(rng() % 17);
        const size_t count = iteration == 0 ? 16 : static_cast<size_t>(rng() % (16 + 1));
        BitReader stream(buffer.data(), buffer.size());
        stream.seek(pos);
        std::bitset<16> expected;
        for (size_t i = 0; i < count; ++i) {
            const size_t absolute = pos + i;
            expected[i] = std::bitset<8>(buffer[absolute / 8])[absolute % 8];
        }
        REQUIRE(stream.read_bits<uint16_t>(count) == expected.to_ullong());
        REQUIRE(stream.position() == pos + count);
        REQUIRE(stream.remaining() == 80 - pos - count);
    }
}

TEST_CASE("BitReader: randomized uint32_t fields", "[BitReader]") {
    std::mt19937_64 rng(0xA871 + 32);
    for (size_t iteration = 0; iteration < 8192; ++iteration) {
        std::array<uint8_t, 10> buffer{};
        for (auto& byte : buffer)
            byte = static_cast<uint8_t>(rng());
        const size_t pos = static_cast<size_t>(rng() % 17);
        const size_t count = iteration == 0 ? 32 : static_cast<size_t>(rng() % (32 + 1));
        BitReader stream(buffer.data(), buffer.size());
        stream.seek(pos);
        std::bitset<32> expected;
        for (size_t i = 0; i < count; ++i) {
            const size_t absolute = pos + i;
            expected[i] = std::bitset<8>(buffer[absolute / 8])[absolute % 8];
        }
        REQUIRE(stream.read_bits<uint32_t>(count) == expected.to_ullong());
        REQUIRE(stream.position() == pos + count);
        REQUIRE(stream.remaining() == 80 - pos - count);
    }
}

TEST_CASE("BitReader: randomized uint64_t fields", "[BitReader]") {
    std::mt19937_64 rng(0xA871 + 64);
    for (size_t iteration = 0; iteration < 8192; ++iteration) {
        std::array<uint8_t, 10> buffer{};
        for (auto& byte : buffer)
            byte = static_cast<uint8_t>(rng());
        const size_t pos = static_cast<size_t>(rng() % 17);
        const size_t count = iteration == 0 ? 64 : static_cast<size_t>(rng() % (64 + 1));
        BitReader stream(buffer.data(), buffer.size());
        stream.seek(pos);
        std::bitset<64> expected;
        for (size_t i = 0; i < count; ++i) {
            const size_t absolute = pos + i;
            expected[i] = std::bitset<8>(buffer[absolute / 8])[absolute % 8];
        }
        REQUIRE(stream.read_bits<uint64_t>(count) == expected.to_ullong());
        REQUIRE(stream.position() == pos + count);
        REQUIRE(stream.remaining() == 80 - pos - count);
    }
}

TEST_CASE("BitReader: large sequential stream", "[BitReader]") {
    constexpr size_t count = 1u << 16;
    std::vector<uint8_t> buffer(count, 0xAA);
    std::mt19937_64 rng(0x3141);
    for (auto& byte : buffer)
        byte = static_cast<uint8_t>(rng());
    BitReader stream(buffer.data(), buffer.size());
    for (size_t i = 0; i < count; ++i) {
        REQUIRE(stream.read_bits<uint8_t>(8) == buffer[i]);
    }
    REQUIRE(stream.empty());
    REQUIRE(stream.position() == count * 8);
}
