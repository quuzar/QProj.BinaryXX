include(FetchContent)

FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.16.1
        GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(Catch2)

file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

add_executable(BinaryXXTests ${TEST_SOURCES})

target_link_libraries(BinaryXXTests PRIVATE
        BinaryXX::BinaryXX
        Catch2::Catch2WithMain
)

list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")

include(Catch)

catch_discover_tests(BinaryXXTests
        DISCOVERY_TIMEOUT 30
        PROPERTIES TIMEOUT 60
)