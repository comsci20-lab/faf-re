# Mbed TLS 3.6 (dependencies/mbedtls, cmake/ScfaDependencies.cmake) as scfa_mbedtls: libdatachannel's DTLS
# (cmake/deps/libdatachannel) and scfa_online's HTTPS and WebSocket on Linux and macOS (src/platform/posix/HttpPosix.cpp)
# use it. Built only for what links it.

include("${CMAKE_CURRENT_LIST_DIR}/../../ScfaGlob.cmake")
set(_mbed "${SCFA_DEPENDENCIES_DIR}/mbedtls")
if(NOT EXISTS "${_mbed}/library/ssl_tls.c")
  message(FATAL_ERROR "${_mbed}/library/ssl_tls.c not found (cmake -P cmake/ScfaDependencies.cmake)")
endif()
scfa_glob_pattern(_scfa_pattern "${_mbed}")
file(GLOB _mbed_sources CONFIGURE_DEPENDS "${_scfa_pattern}/library/*.c")
add_library(scfa_mbedtls STATIC ${_mbed_sources})
target_include_directories(scfa_mbedtls PUBLIC "${_mbed}/include" "${CMAKE_CURRENT_SOURCE_DIR}")
target_include_directories(scfa_mbedtls PRIVATE "${_mbed}/library")
# scfa_mbedtls_config.h: DTLS-SRTP on, which libdatachannel's DTLS code uses.
target_compile_definitions(scfa_mbedtls PUBLIC "MBEDTLS_USER_CONFIG_FILE=\"scfa_mbedtls_config.h\"")
target_link_libraries(scfa_mbedtls PRIVATE scfa_codegen)
set_target_properties(scfa_mbedtls PROPERTIES C_STANDARD 99 FOLDER "dependencies")
if(SCFA_PLATFORM_POSIX)
  target_compile_options(scfa_mbedtls PRIVATE -w)
  # HttpPosix.cpp runs TLS handshakes on several threads at once, and TLS 1.3 keeps each handshake's keys in the PSA
  # key store, which Mbed TLS guards only with MBEDTLS_THREADING_C (its docs/architecture/psa-thread-safety). Public:
  # the option changes Mbed TLS's structures, so every user compiles with it. Windows would need MBEDTLS_THREADING_ALT.
  target_compile_definitions(scfa_mbedtls PUBLIC MBEDTLS_THREADING_C MBEDTLS_THREADING_PTHREAD)
  find_package(Threads REQUIRED)
  target_link_libraries(scfa_mbedtls PUBLIC Threads::Threads)
else()
  target_compile_definitions(scfa_mbedtls PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
  target_compile_options(scfa_mbedtls PRIVATE /W0)
  target_link_libraries(scfa_mbedtls PUBLIC bcrypt)
endif()
