# BinaryXX

BinaryXX is a lightweight, header-only C++23 library providing
fundamental components for binary data processing, bit manipulation,
byte-order conversion, binary streams, and serialization.

BinaryXX is part of the QProj library ecosystem.

## Version

`v0.1.0` — In development.

## Design

- C++23
- Header-only architecture
- Platform-independent implementations
- Explicit memory and buffer management
- Contract-based interfaces
- No mandatory external dependencies
- Independent library components
- Automated unit and stress testing

## Components

### Bit

| Component | Description | Status |
|---|---|---|
| BitOperations | Individual bit manipulation | Planned |
| BitMask | Bit mask generation | Planned |
| BitField | Bit field extraction and modification | Planned |

### Endian

| Component | Description | Status |
|---|---|---|
| ByteSwap | Byte-order reversal | Planned |
| Endian | Native, little-endian, and big-endian conversion | Planned |

### Stream

| Component | Description | Status |
|---|---|---|
| BinaryReader | Sequential binary data reading | Planned |
| BinaryWriter | Sequential binary data writing | Planned |
| BitReader | Sequential bit-level reading | Planned |
| BitWriter | Sequential bit-level writing | Planned |

### Serialization

| Component | Description | Status |
|---|---|---|
| Serialize | Binary serialization of supported types | Planned |
| Deserialize | Binary deserialization of supported types | Planned |

## Project Structure

```text
BinaryXX/
├── include/
│   ├── bit/
│   ├── endian/
│   ├── stream/
│   └── serialization/
├── tests/
│   ├── bit/
│   ├── endian/
│   ├── stream/
│   └── serialization/
├── CMakeLists.txt
├── .gitignore
├── .gitattributes
└── README.md
```

## Namespace

All library components are provided within the following namespace:

```cpp
namespace QProj::Binary
```

## Requirements

- C++23 compatible compiler
- CMake 3.25 or newer
- Git for automatic test dependency retrieval

Target development toolchains:

- MSVC
- Clang / clang-cl
- GCC

Catch2 is required only for testing and is automatically retrieved
through CMake FetchContent.

## Build

Configure and build the project:

```sh
cmake -S . -B _build -DCMAKE_BUILD_TYPE=Release
cmake --build _build --config Release
```

To disable tests:

```sh
cmake -S . -B _build -DBINARYXX_BUILD_TESTS=OFF
```

## Testing

Run the test suite:

```sh
ctest --test-dir _build -C Release --output-on-failure
```

The planned test suite includes:

- Basic functionality tests
- Boundary condition tests
- Bit position and mask validation
- Byte-order conversion tests
- Binary stream position tests
- Cross-byte bit operations
- Serialization round-trip tests
- Known binary representation tests
- Randomized stress testing
- Large-scale buffer testing

## Integration

BinaryXX can be integrated into an existing CMake project:

```cmake
add_subdirectory(BinaryXX)

target_link_libraries(Application PRIVATE
    BinaryXX::BinaryXX
)
```

Tests are disabled by default when BinaryXX is included as
a subproject.

The library can also be used directly by adding its `include/`
directory to the compiler's include paths.

## Initial Release Scope

Version 0.1.0 focuses on fundamental binary data processing
components and straightforward implementations.

The following features are outside the scope of the initial release:

- File streams
- Network streams
- Compression algorithms
- Encryption algorithms
- Hardware-specific optimizations
- SIMD implementations
- Automatic object serialization
- Reflection-based serialization
- Dynamic schema systems
- Versioned serialization formats

## Development

Future versions will focus on expanding binary data processing
capabilities, improving performance, and integration with other
QProj libraries.
