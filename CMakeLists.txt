# gsoap-bank-play1 - a command line client for the bank SOAP service.
#
#   bank_core      domain types: DTOs, Nullable, errors, the BankGateway interface
#   bank_soap      BankGateway over gSOAP - the only place gSOAP is visible
#   bank_services  use cases, written against BankGateway only
#   bank_cli       menus and screens, written against the services only
#   bank-client    the executable: configuration and wiring
cmake_minimum_required(VERSION 3.16)  # GIT_SUBMODULES "" means none from 3.16
project(gsoap_bank_play1 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BANK_BUILD_TESTS "Build the test suite" ON)
option(BANK_WERROR "Turn warnings in our own code into errors" OFF)
option(BANK_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set(BANK_WARNINGS -Wall -Wextra)
    if(BANK_WERROR)
        list(APPEND BANK_WARNINGS -Werror)
    endif()
    if(BANK_SANITIZE)
        # Everything, ours and generated, so a bad access is caught wherever it is.
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

# ---------------------------------------------------------------------------
#  dependencies: our own jsonw and app-config-cxx, pinned
#  (point FETCHCONTENT_SOURCE_DIR_JSONW / _APPCONFIG at a local checkout to
#   work on them side by side)
# ---------------------------------------------------------------------------
include(FetchContent)

set(JSONW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(JSONW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(APPCONFIG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(APPCONFIG_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(jsonw
    GIT_REPOSITORY https://github.com/elampros/jsonw.git
    GIT_TAG        bc493cfbd4207a4ddb224d01c4a5b78774f63d11)
FetchContent_Declare(appconfig
    GIT_REPOSITORY https://github.com/elampros/app-config-cxx.git
    GIT_TAG        v0.2.0
    # Its submodule is jsonw again, by an SSH URL that a machine without a
    # GitHub key (CI) cannot clone. We bring jsonw ourselves, above.
    GIT_SUBMODULES "")
# jsonw first: appconfig uses the jsonw target when one already exists.
FetchContent_MakeAvailable(jsonw)
FetchContent_MakeAvailable(appconfig)

# ---------------------------------------------------------------------------
#  our libraries
# ---------------------------------------------------------------------------
add_library(bank_core STATIC
    include/bank/BankGateway.hpp
    include/bank/Clock.hpp
    include/bank/Dto.hpp
    include/bank/Enums.hpp
    include/bank/Error.hpp
    include/bank/Nullable.hpp
    src/Clock.cpp
    src/Enums.cpp
    src/Error.cpp)
target_include_directories(bank_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_options(bank_core PRIVATE ${BANK_WARNINGS})

add_subdirectory(soap)
add_subdirectory(services)
add_subdirectory(cli)
add_subdirectory(app)

if(BANK_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
