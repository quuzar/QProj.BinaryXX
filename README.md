# BinaryXX

BinaryXX is a lightweight, header-only C++23 library providing
fundamental components for binary data processing, bit manipulation,
byte-order conversion, binary streams, and serialization.

BinaryXX is part of the QProj library ecosystem.

## Version

`v0.1.0` — First stable release.

## Features

- C++23
- Header-only architecture
- Platform-independent implementations
- Compile-time bit manipulation and byte-order conversion
- Non-owning binary and bit streams
- Explicit memory and buffer management
- Endian-aware serialization and deserialization
- No internal dynamic memory allocation
- No mandatory external dependencies
- Comprehensive unit and stress tests

## Components

### Bit

| Component | Description |
|---|---|
| BitOperations | Individual bit manipulation |
| BitMask | Bit mask generation |
| BitField | Bit field extraction and modification |

Available operations:

- `set_bit`
- `reset_bit`
- `toggle_bit`
- `test_bit`
- `low_mask`
- `high_mask`
- `range_mask`
- `extract_field`
- `insert_field`
- `clear_field`
- `toggle_field`

All bit manipulation functions are constexpr, noexcept,
and have constant-time complexity.

### Endian

| Component | Description |
|---|---|
| ByteSwap | Byte-order reversal |
| Endian | Native, little-endian, and big-endian conversion |

Available operations:

- `byte_swap`
- `to_little_endian`
- `to_big_endian`
- `from_little_endian`
- `from_big_endian`

Byte-order conversion functions support compile-time evaluation.

### Stream

| Component | Description |
|---|---|
| BinaryReader | Sequential byte-level reading |
| BinaryWriter | Sequential byte-level writing |
| BitReader | Sequential bit-level reading |
| BitWriter | Sequential bit-level writing |

Stream capabilities:

- Typed and raw binary operations
- Absolute and relative positioning
- Position reset
- Remaining capacity tracking
- Buffer boundary handling
- Unaligned binary access
- LSB-first bit processing
- Byte alignment for bit streams

Streams operate on externally managed memory without
allocating or owning the underlying buffer.

### Serialization

| Component | Description |
|---|---|
| Serialize | Endian-aware serialization |
| Deserialize | Endian-aware deserialization |

Serialization capabilities:

- Unsigned integer serialization
- Sequential array serialization
- Native, little-endian, and big-endian representations
- Explicit operation success reporting
- Complete capacity validation before processing
- Preservation of stream state on insufficient capacity
- No automatic metadata or array length encoding

## Project Structure

```text
BinaryXX/
├── include/
│   ├── bit/
│   │   ├── BitOperations.hpp
│   │   ├── BitMask.hpp
│   │   └── BitField.hpp
│   ├── endian/
│   │   ├── ByteSwap.hpp
│   │   └── Endian.hpp
│   ├── stream/
│   │   ├── BinaryReader.hpp
│   │   ├── BinaryWriter.hpp
│   │   ├── BitReader.hpp
│   │   └── BitWriter.hpp
│   └── serialization/
│       ├── Serialize.hpp
│       └── Deserialize.hpp
├── tests/
│   ├── bit/
│   ├── endian/
│   ├── stream/
│   ├── serialization/
│   ├── initialization.cpp
│   └── CMakeLists.txt
├── CMakeLists.txt
├── .gitignore
├── .gitattributes
└── README.md
```

## Usage

All library components are available in the
`QProj::Binary` namespace.

### Bit Manipulation

```cpp
#include <bit/BitOperations.hpp>
#include <bit/BitMask.hpp>
#include <bit/BitField.hpp>
#include <cstdint>

using namespace QProj::Binary;

uint8_t value = 0b10110000;

value = set_bit(value, 2);
value = reset_bit(value, 7);
value = toggle_bit(value, 5);

bool bit = test_bit(value, 2);

auto mask = range_mask<uint8_t>(2, 3);
auto field = extract_field(value, 2, 3);

value = insert_field(value, uint8_t{0b101}, 2, 3);
```

### Byte-Order Conversion

```cpp
#include <endian/ByteSwap.hpp>
#include <endian/Endian.hpp>
#include <cstdint>

using namespace QProj::Binary;

uint32_t value = 0x12345678;

auto swapped = byte_swap(value);
auto little = to_little_endian(value);
auto big = to_big_endian(value);

auto native = from_big_endian(big);
```

### Binary Streams

```cpp
#include <stream/BinaryReader.hpp>
#include <stream/BinaryWriter.hpp>
#include <cstdint>

using namespace QProj::Binary;

uint8_t memory[16]{};

BinaryWriter writer(memory, sizeof(memory));

writer.write(uint32_t{123456});
writer.write(uint16_t{1234});
writer.write(uint8_t{42});

BinaryReader reader(memory, writer.position());

auto a = reader.read<uint32_t>();
auto b = reader.read<uint16_t>();
auto c = reader.read<uint8_t>();
```

### Bit Streams

```cpp
#include <stream/BitReader.hpp>
#include <stream/BitWriter.hpp>
#include <cstdint>

using namespace QProj::Binary;

uint8_t memory[4]{};

BitWriter writer(memory, sizeof(memory));

writer.write_bit(true);
writer.write_bits(uint8_t{0b101}, 3);
writer.write_bits(uint16_t{0x1234}, 16);

BitReader reader(memory, sizeof(memory));

auto a = reader.read_bit();
auto b = reader.read_bits<uint8_t>(3);
auto c = reader.read_bits<uint16_t>(16);
```

### Serialization

```cpp
#include <serialization/Serialize.hpp>
#include <serialization/Deserialize.hpp>
#include <cstdint>

using namespace QProj::Binary;

uint8_t memory[8]{};

BinaryWriter writer(memory, sizeof(memory));

bool written = serialize(
    writer,
    uint32_t{0x12345678},
    std::endian::big
);

BinaryReader reader(memory, writer.position());

uint32_t value{};

bool restored = deserialize(
    reader,
    value,
    std::endian::big
);
```

### Array Serialization

```cpp
#include <serialization/Serialize.hpp>
#include <serialization/Deserialize.hpp>
#include <cstdint>

using namespace QProj::Binary;

uint32_t source[]{10, 20, 30, 40};
uint32_t destination[4]{};

uint8_t memory[sizeof(source)]{};

BinaryWriter writer(memory, sizeof(memory));

bool written = serialize(
    writer, source, 4, std::endian::little
);

BinaryReader reader(memory, writer.position());

bool restored = deserialize(
    reader, destination, 4, std::endian::little
);
```

## Contracts

### Bit and Endian Operations

- Supported types are unsigned integers, excluding bool.
- Individual bit positions must be within the type width.
- Bit positions are indexed from the least significant bit.
- Empty masks and fields are supported.
- Masks and fields are truncated to the available type width.
- Eight-bit bytes are required.
- Mixed-endian architectures are not supported.

### Streams

- Streams do not own the underlying memory.
- Buffer lifetime is managed by the caller.
- Typed binary operations require compatible trivially
  copyable types with valid object representations.
- Typed binary operations use native byte order.
- Incomplete typed operations do not advance the stream.
- Raw byte operations are limited to remaining capacity.
- Invalid positioning operations leave the position unchanged.
- Bit stream positions and capacities are measured in bits.
- Bit stream constructors receive buffer sizes in bytes.
- Bit stream capacities must be representable in size_t.
- BitWriter requires initialized buffer contents.
- Resetting or repositioning a stream does not clear memory.
- Overlapping source and destination ranges are not supported.

### Serialization

- Supported types are unsigned integers, excluding bool.
- Array element order is preserved.
- Byte-order conversion is applied independently to each element.
- Insufficient capacity causes the entire operation to fail.
- Failed capacity checks do not modify stream position or output.
- Valid array pointers and non-overlapping memory ranges
  are required for non-empty operations.
- No type information, array length, or metadata is encoded.

## Complexity

| Operation | Time | Auxiliary space |
|---|---|---|
| Bit operations | O(1) | O(1) |
| Bit masks | O(1) | O(1) |
| Bit fields | O(1) | O(1) |
| Byte swapping | O(sizeof(T)) | O(1) |
| Endian conversion | O(sizeof(T)) | O(1) |
| Typed binary operations | O(sizeof(T)) | O(1) |
| Raw binary operations | O(n) | O(1) |
| Individual bit operations | O(1) | O(1) |
| Multiple bit operations | O(n) | O(1) |
| Stream positioning | O(1) | O(1) |
| Value serialization | O(sizeof(T)) | O(1) |
| Array serialization | O(n * sizeof(T)) | O(1) |

For fixed-width integer types, sizeof(T) is constant.

## Requirements

- C++23 compatible compiler
- CMake 3.25 or newer
- Git for automatic test dependency retrieval

Development toolchains:

- MSVC
- Clang / clang-cl
- GCC

Catch2 is required only for testing and is automatically
retrieved through CMake FetchContent.

## Build

```sh
cmake -S . -B _build -DCMAKE_BUILD_TYPE=Release
cmake --build _build --config Release
```

To disable tests:

```sh
cmake -S . -B _build -DBINARYXX_BUILD_TESTS=OFF
```

## Testing

```sh
ctest --test-dir _build -C Release --output-on-failure
```

The test suite includes:

- Basic functionality tests
- Boundary condition tests
- Compile-time validation
- Exhaustive integer value testing
- Bit mask and field validation
- Byte-order representation tests
- Stream positioning tests
- Buffer boundary tests
- Unaligned memory access tests
- Cross-byte bit operations
- Serialization round-trip tests
- Independent binary representation validation
- Randomized stress testing
- Large-scale buffer testing

### Test Coverage

| Category | Components | Test cases |
|---|---:|---:|
| Bit | 3 | 23 |
| Endian | 2 | 15 |
| Stream | 4 | 42 |
| Serialization | 2 | 20 |
| Initialization | — | 1 |
| Total | 11 | 101 |

All 101 test cases passed.

## Integration

BinaryXX can be integrated into an existing CMake project:

```cmake
add_subdirectory(BinaryXX)

target_link_libraries(Application PRIVATE
    BinaryXX::BinaryXX
)
```

Tests are disabled by default when BinaryXX is included
as a subproject.

The library can also be used directly by adding its
`include/` directory to the compiler's include paths.

## Current Limitations

Version 0.1.0 focuses on fundamental binary processing
components and straightforward implementations.

The following features are outside the scope of this release:

- File streams
- Network streams
- Owning and dynamically growing streams
- Compression algorithms
- Encryption algorithms
- Hardware-specific optimizations
- SIMD implementations
- Configurable bit ordering
- Automatic object serialization
- Reflection-based serialization
- Dynamic serialization schemas
- Versioned serialization formats

## Development

Future versions will focus on expanding binary processing
capabilities, improving performance, extending serialization
support, and integration with other QProj libraries.
