# bank_soap - the only library that knows about gSOAP.
#
# The client code is generated at build time from the vendored WSDL:
#   wsdl2h   wsdl/bank.wsdl            -> bank.h          (typemap.dat: prefix "bank")
#   soapcpp2 bank_service.h (+ bank.h) -> soapC.cpp, soapBankSoapProxy.{h,cpp}, ...
# Nothing generated is committed. Everything gSOAP stays PRIVATE: consumers of
# bank_soap get the bank_core include path and nothing else.

find_program(WSDL2H_EXECUTABLE wsdl2h REQUIRED)
find_program(SOAPCPP2_EXECUTABLE soapcpp2 REQUIRED)
find_path(GSOAP_INCLUDE_DIR stdsoap2.h REQUIRED)
find_path(GSOAP_IMPORT_DIR stlvector.h
          HINTS /usr/share/gsoap/import /usr/local/share/gsoap/import
          REQUIRED)
find_library(GSOAP_SSL_LIBRARY gsoapssl++ REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(ZLIB REQUIRED)

set(BANK_SOAP_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${BANK_SOAP_GEN_DIR}")

set(BANK_WSDL     "${PROJECT_SOURCE_DIR}/wsdl/bank.wsdl")
set(BANK_TYPEMAP  "${CMAKE_CURRENT_SOURCE_DIR}/typemap.dat")
set(BANK_SERVICE  "${CMAKE_CURRENT_SOURCE_DIR}/bank_service.h")

add_custom_command(
    OUTPUT "${BANK_SOAP_GEN_DIR}/bank.h"
    COMMAND "${WSDL2H_EXECUTABLE}" -t "${BANK_TYPEMAP}" -o "${BANK_SOAP_GEN_DIR}/bank.h" "${BANK_WSDL}"
    DEPENDS "${BANK_WSDL}" "${BANK_TYPEMAP}"
    COMMENT "wsdl2h: bank.wsdl -> bank.h"
    VERBATIM)

set(BANK_SOAP_GENERATED
    "${BANK_SOAP_GEN_DIR}/soapC.cpp"
    "${BANK_SOAP_GEN_DIR}/soapBankSoapProxy.cpp"
    "${BANK_SOAP_GEN_DIR}/soapBankSoapProxy.h"
    "${BANK_SOAP_GEN_DIR}/soapH.h"
    "${BANK_SOAP_GEN_DIR}/soapStub.h"
    "${BANK_SOAP_GEN_DIR}/BankSoap.nsmap")

# -j proxy classes sharing one context, -C client side only, -x no sample XML,
# -w no WSDL/XSD copies, -L no soapClientLib.
add_custom_command(
    OUTPUT ${BANK_SOAP_GENERATED}
    COMMAND "${CMAKE_COMMAND}" -E copy "${BANK_SERVICE}" "${BANK_SOAP_GEN_DIR}/bank_service.h"
    COMMAND "${SOAPCPP2_EXECUTABLE}" -j -C -x -w -L -I "${GSOAP_IMPORT_DIR}" -d "${BANK_SOAP_GEN_DIR}" "${BANK_SOAP_GEN_DIR}/bank_service.h"
    DEPENDS "${BANK_SOAP_GEN_DIR}/bank.h" "${BANK_SERVICE}"
    WORKING_DIRECTORY "${BANK_SOAP_GEN_DIR}"
    COMMENT "soapcpp2: generating the bank client"
    VERBATIM)

add_library(bank_soap STATIC
    include/bank/soap/SoapGateway.hpp
    src/Mapping.hpp
    src/Mapping.cpp
    src/Namespaces.hpp
    src/Namespaces.cpp
    src/SoapClient.hpp
    src/SoapClient.cpp
    src/SoapGateway.cpp
    ${BANK_SOAP_GENERATED})

target_include_directories(bank_soap
    PUBLIC  "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src" "${BANK_SOAP_GEN_DIR}" "${GSOAP_INCLUDE_DIR}")

# Must match how libgsoapssl++ was built (pkg-config gsoapssl++).
target_compile_definitions(bank_soap PRIVATE WITH_OPENSSL WITH_GZIP WITH_IPV6 WITH_DOM)

target_link_libraries(bank_soap
    PUBLIC  bank_core
    PRIVATE "${GSOAP_SSL_LIBRARY}" OpenSSL::SSL OpenSSL::Crypto ZLIB::ZLIB)

# Our sources get our warnings; generated code is not ours to warn about.
target_compile_options(bank_soap PRIVATE ${BANK_WARNINGS})
set_source_files_properties(${BANK_SOAP_GENERATED} PROPERTIES COMPILE_OPTIONS "-w")

# For the soap layer's own tests only: the private view of bank_soap
# (generated headers, gSOAP, the mapping code). No other target may use it.
add_library(bank_soap_internal INTERFACE)
target_include_directories(bank_soap_internal INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/src" "${BANK_SOAP_GEN_DIR}" "${GSOAP_INCLUDE_DIR}")
target_compile_definitions(bank_soap_internal INTERFACE WITH_OPENSSL WITH_GZIP WITH_IPV6 WITH_DOM)
target_link_libraries(bank_soap_internal INTERFACE
    bank_soap "${GSOAP_SSL_LIBRARY}" OpenSSL::SSL OpenSSL::Crypto ZLIB::ZLIB)
