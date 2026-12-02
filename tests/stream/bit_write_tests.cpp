#include <catch2/catch_test_macros.hpp>
#include <stream/BitWriter.hpp>
#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <random>
#include <vector>

using QProj::Binary::BitWriter;

TEST_CASE("BitWriter: empty buffers", "[BitWriter]") {
    std::array<uint8_t, 4> buffer{1, 2, 3, 4};
    const auto original = buffer;
    BitWriter null_stream(nullptr, buffer.size());
    BitWriter zero_stream(buffer.data(), 0);

    for (auto* ptr : {&null_stream, &zero_stream}) {
        auto& stream = *ptr;
        REQUIRE(stream.size() == 0);
        REQUIRE(stream.position() == 0);
        REQUIRE(stream.remaining() == 0);
        REQUIRE(stream.full());
        stream.seek(1);
        stream.skip(std::numeric_limits<size_t>::max());
        stream.write_bit(true);
        stream.write_bits(uint32_t{1}, 1);
        stream.reset();
        REQUIRE(stream.position() == 0);
        REQUIRE(stream.full());
    }
    REQUIRE(buffer == original);
}

TEST_CASE("BitWriter: absolute and relative positioning", "[BitWriter]") {
    std::array<uint8_t, 4> buffer{0x12, 0x34, 0x56, 0x78};
    const auto original = buffer;
    BitWriter stream(buffer.data(), buffer.size());
    REQUIRE(stream.size() == 32);
    REQUIRE(stream.remaining() == 32);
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
    stream.seek(32);
    REQUIRE(stream.full());
    REQUIRE(stream.remaining() == 0);
    stream.reset();
    REQUIRE(stream.position() == 0);
    REQUIRE(stream.remaining() == 32);
    REQUIRE(buffer == original);
}

TEST_CASE("BitWriter: out of range positioning", "[BitWriter]") {
    std::array<uint8_t, 4> buffer{};
    BitWriter stream(buffer.data(), buffer.size());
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
    REQUIRE(stream.full());
    stream.skip(1);
    REQUIRE(stream.position() == 32);
}

TEST_CASE("BitWriter: alignment preserves memory", "[BitWriter]") {
    std::array<uint8_t, 4> buffer{0x12, 0x34, 0x56, 0x78};
    const auto original = buffer;
    BitWriter stream(buffer.data(), buffer.size());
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

TEST_CASE("BitWriter: single bits in LSB first order", "[BitWriter]") {
    std::array<uint8_t, 2> buffer{0xB2, 0x6C};
    BitWriter stream(buffer.data(), buffer.size());
    const std::array<bool, 16> expected{false, true, false, false, true, true, false, true,
                                        false, false, true, true, false, true, true, false};
    buffer.fill(0xFF);
    for (bool bit : expected)
        stream.write_bit(bit);
    REQUIRE(buffer[0] == 0xB2);
    REQUIRE(buffer[1] == 0x6C);
    REQUIRE(stream.full());
    stream.write_bit(true);
    REQUIRE(buffer[1] == 0x6C);
    REQUIRE(stream.position() == 16);
}

TEST_CASE("BitWriter: cross byte fields", "[BitWriter]") {
    std::array<uint8_t, 2> buffer{0xB2, 0x6C};
    BitWriter stream(buffer.data(), buffer.size());
    stream.seek(6);
    stream.write_bits(uint8_t{0x0D}, 6);
    REQUIRE(buffer[0] == 0x72);
    REQUIRE(buffer[1] == 0x63);
    REQUIRE(stream.position() == 12);
    REQUIRE(stream.remaining() == 4);
}

TEST_CASE("BitWriter: invalid widths and incomplete operations", "[BitWriter]") {
    std::array<uint8_t, 2> buffer{0xAA, 0x55};
    const auto original = buffer;
    BitWriter stream(buffer.data(), buffer.size());
    stream.seek(1);
    stream.write_bits(uint8_t{0xFF}, 9);
    stream.write_bits(uint64_t{0}, 0);
    stream.write_bits(uint64_t{0}, std::numeric_limits<size_t>::max());
    REQUIRE(stream.position() == 1);
    stream.seek(15);
    stream.write_bits(uint16_t{0xFFFF}, 2);
    REQUIRE(stream.position() == 15);
    REQUIRE(buffer == original);
}

TEST_CASE("BitWriter: exhaustive byte values and subranges", "[BitWriter]") {
    for (unsigned raw = 0; raw < 256; ++raw) {
        for (size_t pos = 0; pos <= 8; ++pos) {
            for (size_t count = 0; count <= 8 - pos; ++count) {
                uint8_t byte = 0xA5;
                BitWriter stream(&byte, 1);
                stream.seek(pos);
                std::bitset<8> expected(byte);
                const std::bitset<8> source(raw);
                for (size_t i = 0; i < count; ++i)
                    expected[pos + i] = source[i];
                stream.write_bits(static_cast<uint8_t>(raw), count);
                REQUIRE(byte == expected.to_ulong());
                REQUIRE(stream.position() == pos + count);
            }
        }
    }
}

TEST_CASE("BitWriter: randomized uint16_t fields", "[BitWriter]") {
    std::mt19937_64 rng(0xA871 + 16);
    for (size_t iteration = 0; iteration < 8192; ++iteration) {
        std::array<uint8_t, 10> buffer{};
        for (auto& byte : buffer)
            byte = static_cast<uint8_t>(rng());
        const size_t pos = static_cast<size_t>(rng() % 17);
        const size_t count = iteration == 0 ? 16 : static_cast<size_t>(rng() % (16 + 1));
        BitWriter stream(buffer.data(), buffer.size());
        stream.seek(pos);
        auto expected = buffer;
        const auto value = static_cast<uint16_t>(rng());
        const std::bitset<16> source(value);
        for (size_t i = 0; i < count; ++i) {
            const size_t absolute = pos + i;
            std::bitset<8> byte(expected[absolute / 8]);
            byte[absolute % 8] = source[i];
            expected[absolute / 8] = static_cast<uint8_t>(byte.to_ulong());
        }
        stream.write_bits(value, count);
        REQUIRE(buffer == expected);
        REQUIRE(stream.position() == pos + count);
        REQUIRE(stream.remaining() == 80 - pos - count);
    }
}

TEST_CASE("BitWriter: randomized uint32_t fields", "[BitWriter]") {
    std::mt19937_64 rng(0xA871 + 32);
    for (size_t iteration = 0; iteration < 8192; ++iteration) {
        std::array<uint8_t, 10> buffer{};
        for (auto& byte : buffer)
            byte = static_cast<uint8_t>(rng());
        const size_t pos = static_cast<size_t>(rng() % 17);
        const size_t count = iteration == 0 ? 32 : static_cast<size_t>(rng() % (32 + 1));
        BitWriter stream(buffer.data(), buffer.size());
        stream.seek(pos);
        auto expected = buffer;
        const auto value = static_cast<uint32_t>(rng());
        const std::bitset<32> source(value);
        for (size_t i = 0; i < count; ++i) {
            const size_t absolute = pos + i;
            std::bitset<8> byte(expected[absolute / 8]);
            byte[absolute % 8] = source[i];
            expected[absolute / 8] = static_cast<uint8_t>(byte.to_ulong());
        }
        stream.write_bits(value, count);
        REQUIRE(buffer == expected);
        REQUIRE(stream.position() == pos + count);
        REQUIRE(stream.remaining() == 80 - pos - count);
    }
}

TEST_CASE("BitWriter: randomized uint64_t fields", "[BitWriter]") {
    std::mt19937_64 rng(0xA871 + 64);
    for (size_t iteration = 0; iteration < 8192; ++iteration) {
        std::array<uint8_t, 10> buffer{};
        for (auto& byte : buffer)
            byte = static_cast<uint8_t>(rng());
        const size_t pos = static_cast<size_t>(rng() % 17);
        const size_t count = iteration == 0 ? 64 : static_cast<size_t>(rng() % (64 + 1));
        BitWriter stream(buffer.data(), buffer.size());
        stream.seek(pos);
        auto expected = buffer;
        const auto value = static_cast<uint64_t>(rng());
        const std::bitset<64> source(value);
        for (size_t i = 0; i < count; ++i) {
            const size_t absolute = pos + i;
            std::bitset<8> byte(expected[absolute / 8]);
            byte[absolute % 8] = source[i];
            expected[absolute / 8] = static_cast<uint8_t>(byte.to_ulong());
        }
        stream.write_bits(value, count);
        REQUIRE(buffer == expected);
        REQUIRE(stream.position() == pos + count);
        REQUIRE(stream.remaining() == 80 - pos - count);
    }
}

TEST_CASE("BitWriter: large sequential stream", "[BitWriter]") {
    constexpr size_t count = 1u << 16;
    std::vector<uint8_t> buffer(count, 0xAA);
    std::mt19937_64 rng(0x3141);

    BitWriter stream(buffer.data(), buffer.size());
    for (size_t i = 0; i < count; ++i) {
        const auto value = static_cast<uint8_t>(rng());
        stream.write_bits(value, 8);
        REQUIRE(buffer[i] == value);
    }
    REQUIRE(stream.full());
    REQUIRE(stream.position() == count * 8);
}
