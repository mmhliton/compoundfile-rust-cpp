cmake_minimum_required(VERSION 3.10)
project(CompoundFile)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Try to find OpenSSL (optional). If not found we will build with a fallback hash implementation.
find_package(OpenSSL QUIET)

# Include directories
include_directories(../rust-cfb/src)
include_directories(.)

# Create a Linux-compatible Hash implementation
set(HASH_SOURCE Hash_linux.cpp)

# Create the executable
add_executable(CompoundFile 
    CompoundFile_linux.cpp
    ${HASH_SOURCE}
    io_linux.cpp
    # Note: MSCompoundFile.cpp is Windows-specific, excluding for Linux build
)

# Link OpenSSL if found
if(OpenSSL_FOUND AND EXISTS "${OPENSSL_CRYPTO_LIBRARY}" AND EXISTS "${OPENSSL_SSL_LIBRARY}")
    message(STATUS "Building with OpenSSL support (libraries found)")
    target_compile_definitions(CompoundFile PRIVATE HAS_OPENSSL_SHA=1)
    target_link_libraries(CompoundFile PRIVATE ${OPENSSL_CRYPTO_LIBRARY} ${OPENSSL_SSL_LIBRARY})
else()
    message(WARNING "OpenSSL dev libraries not fully available: building with insecure placeholder hash implementation")
endif()

# Test executable for write/reopen smoke test
add_executable(CompoundFileWriteTest 
    tests/write_reopen_test.cpp
    ${HASH_SOURCE}
    io_linux.cpp
)
if(OpenSSL_FOUND AND EXISTS "${OPENSSL_CRYPTO_LIBRARY}" AND EXISTS "${OPENSSL_SSL_LIBRARY}")
    target_compile_definitions(CompoundFileWriteTest PRIVATE HAS_OPENSSL_SHA=1)
    target_link_libraries(CompoundFileWriteTest PRIVATE ${OPENSSL_CRYPTO_LIBRARY} ${OPENSSL_SSL_LIBRARY})
endif()
if(UNIX AND NOT APPLE)
    target_link_libraries(CompoundFileWriteTest PRIVATE dl pthread)
endif()
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(CompoundFileWriteTest PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-unused-variable)
endif()

# Register the smoke test with CTest
enable_testing()
add_test(NAME write_reopen_test COMMAND CompoundFileWriteTest)

# DIFAT stress test
add_executable(CompoundFileDifatStressTest
    tests/difat_stress_test.cpp
    ${HASH_SOURCE}
    io_linux.cpp
)
add_test(NAME difat_stress_test COMMAND CompoundFileDifatStressTest)

# Additional utility programs
add_executable(create_1gb_cfb 
    src/create_1gb_cfb.cpp
    ${HASH_SOURCE}
    io_linux.cpp
)
if(OpenSSL_FOUND AND EXISTS "${OPENSSL_CRYPTO_LIBRARY}" AND EXISTS "${OPENSSL_SSL_LIBRARY}")
    target_compile_definitions(create_1gb_cfb PRIVATE HAS_OPENSSL_SHA=1)
    target_link_libraries(create_1gb_cfb PRIVATE ${OPENSSL_CRYPTO_LIBRARY} ${OPENSSL_SSL_LIBRARY})
endif()

add_executable(traverse_streams 
    src/traverse_streams.cpp
    ${HASH_SOURCE}
    io_linux.cpp
)
if(OpenSSL_FOUND AND EXISTS "${OPENSSL_CRYPTO_LIBRARY}" AND EXISTS "${OPENSSL_SSL_LIBRARY}")
    target_compile_definitions(traverse_streams PRIVATE HAS_OPENSSL_SHA=1)
    target_link_libraries(traverse_streams PRIVATE ${OPENSSL_CRYPTO_LIBRARY} ${OPENSSL_SSL_LIBRARY})
endif()

add_executable(modify_streams 
    src/modify_streams.cpp
    ${HASH_SOURCE}
    io_linux.cpp
)
if(OpenSSL_FOUND AND EXISTS "${OPENSSL_CRYPTO_LIBRARY}" AND EXISTS "${OPENSSL_SSL_LIBRARY}")
    target_compile_definitions(modify_streams PRIVATE HAS_OPENSSL_SHA=1)
    target_link_libraries(modify_streams PRIVATE ${OPENSSL_CRYPTO_LIBRARY} ${OPENSSL_SSL_LIBRARY})
endif()

# Add system libraries
if(UNIX AND NOT APPLE)
    target_link_libraries(CompoundFile PRIVATE dl pthread)
    target_link_libraries(create_1gb_cfb PRIVATE dl pthread)
    target_link_libraries(traverse_streams PRIVATE dl pthread)
    target_link_libraries(modify_streams PRIVATE dl pthread)
endif()

# Compiler-specific options
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(CompoundFile PRIVATE -Wall -Wextra)
    # Disable specific warnings that might come from the large header files
    target_compile_options(CompoundFile PRIVATE -Wno-unused-parameter -Wno-unused-variable)
    
    target_compile_options(create_1gb_cfb PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-unused-variable)
    target_compile_options(traverse_streams PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-unused-variable)
    target_compile_options(modify_streams PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-unused-variable)
endif()