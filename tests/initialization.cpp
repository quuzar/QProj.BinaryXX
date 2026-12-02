#include <catch2/catch_test_macros.hpp>

#include <bit/BitOperations.hpp>
#include <bit/BitMask.hpp>
#include <bit/BitField.hpp>

#include <endian/ByteSwap.hpp>
#include <endian/Endian.hpp>

#include <stream/BinaryReader.hpp>
#include <stream/BinaryWriter.hpp>
#include <stream/BitReader.hpp>
#include <stream/BitWriter.hpp>

#include <serialization/Serialize.hpp>
#include <serialization/Deserialize.hpp>

TEST_CASE("BinaryXX initialization", "[initialization]") {
    REQUIRE(true);
}