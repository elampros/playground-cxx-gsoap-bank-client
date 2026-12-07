# Fails when code outside the SOAP layer mentions gSOAP.
#
# Adapted from mysql-cpp-wrapper's CheckHeaderIsolation.cmake. Services, the
# CLI, the app and every public header must know only bank::* types. Run with:
#   cmake -DBANK_SOURCE_DIR=<project root> -P CheckSoapIsolation.cmake
#
# A structural guarantee sits next to this one: those targets are never given
# gSOAP's include path or the generated directory, so an #include of soapH.h
# there would not compile.

if(NOT BANK_SOURCE_DIR)
    message(FATAL_ERROR "BANK_SOURCE_DIR must be set")
endif()

set(checked_dirs
    "${BANK_SOURCE_DIR}/include"
    "${BANK_SOURCE_DIR}/src"
    "${BANK_SOURCE_DIR}/services"
    "${BANK_SOURCE_DIR}/cli"
    "${BANK_SOURCE_DIR}/app"
    "${BANK_SOURCE_DIR}/soap/include")

set(files "")
foreach(dir IN LISTS checked_dirs)
    file(GLOB_RECURSE found "${dir}/*.hpp" "${dir}/*.h" "${dir}/*.cpp")
    list(APPEND files ${found})
endforeach()

if(NOT files)
    message(FATAL_ERROR "no sources found under ${BANK_SOURCE_DIR}")
endif()

set(offences "")
foreach(path IN LISTS files)
    file(STRINGS "${path}" lines)
    set(lineNumber 0)
    foreach(line IN LISTS lines)
        math(EXPR lineNumber "${lineNumber} + 1")
        if(line MATCHES "#[ \t]*include[ \t]*[<\"](stdsoap2|soapH|soapStub|soap[A-Za-z]*Proxy)[.]h" OR
           line MATCHES "[.]nsmap" OR
           line MATCHES "(^|[^A-Za-z0-9_])(struct soap|soap_[a-z0-9_]+|SOAP_[A-Z_]+|_?bank__[A-Za-z_]+|BankSoapProxy|LONG64|[A-Za-z]+_USCORE[A-Za-z_]*)([^A-Za-z0-9_]|$)")
            string(STRIP "${line}" stripped)
            if(NOT stripped MATCHES "^(//|\\*|/\\*|#[ \t]*[^i])")
                list(APPEND offences "${path}:${lineNumber}: ${stripped}")
            endif()
        endif()
    endforeach()
endforeach()

if(offences)
    message("gSOAP leaks out of the SOAP layer:")
    foreach(offence IN LISTS offences)
        message("  ${offence}")
    endforeach()
    message(FATAL_ERROR "SOAP isolation check failed")
endif()

list(LENGTH files fileCount)
message(STATUS "SOAP isolation: ${fileCount} files outside the SOAP layer, no gSOAP references")
