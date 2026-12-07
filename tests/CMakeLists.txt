# Tests, with the small harness taken from mysql-cpp-wrapper (Test.hpp).
#
#   bank_unit_tests   core, services and CLI over an in-memory gateway. These
#                     targets are not given gSOAP's include path: if anything
#                     they include needed it, they would not compile.
#   bank_soap_tests   the SOAP layer's mapping, against the generated types.
#   bank_live_tests   against the real service; skipped unless BANK_LIVE_TESTS=1.
#   soap_isolation    no gSOAP name outside the SOAP layer.

add_executable(bank_unit_tests
    TestMain.cpp
    unit/CoreTests.cpp
    unit/ServiceTests.cpp
    unit/CliTests.cpp
    unit/WriteTests.cpp)
target_include_directories(bank_unit_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(bank_unit_tests PRIVATE bank_cli)
target_compile_options(bank_unit_tests PRIVATE ${BANK_WARNINGS})
add_test(NAME unit COMMAND bank_unit_tests)

add_executable(bank_soap_tests TestMain.cpp soap/MappingTests.cpp)
target_include_directories(bank_soap_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(bank_soap_tests PRIVATE bank_soap_internal)
target_compile_options(bank_soap_tests PRIVATE ${BANK_WARNINGS})
add_test(NAME soap COMMAND bank_soap_tests)

add_executable(bank_live_tests TestMain.cpp live/LiveTests.cpp)
target_include_directories(bank_live_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(bank_live_tests PRIVATE bank_soap)
target_compile_options(bank_live_tests PRIVATE ${BANK_WARNINGS})
add_test(NAME live COMMAND bank_live_tests)

add_test(NAME soap_isolation
    COMMAND "${CMAKE_COMMAND}" "-DBANK_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
            -P "${PROJECT_SOURCE_DIR}/cmake/CheckSoapIsolation.cmake")
