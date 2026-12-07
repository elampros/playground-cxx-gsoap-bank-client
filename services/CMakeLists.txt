# bank_services - the use cases. Written against bank::BankGateway only: this
# target is never given gSOAP's include path, and does not link bank_soap.
add_library(bank_services STATIC
    include/bank/services/AccountService.hpp
    include/bank/services/BankServices.hpp
    include/bank/services/CardService.hpp
    include/bank/services/Catalog.hpp
    include/bank/services/CustomerService.hpp
    include/bank/services/FxRateService.hpp
    include/bank/services/TransactionService.hpp
    include/bank/services/TransferService.hpp
    include/bank/services/Validation.hpp
    src/AccountService.cpp
    src/CardService.cpp
    src/CustomerService.cpp
    src/FxRateService.cpp
    src/TransactionService.cpp
    src/TransferService.cpp
    src/Validation.cpp)
target_include_directories(bank_services PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(bank_services PUBLIC bank_core)
target_compile_options(bank_services PRIVATE ${BANK_WARNINGS})
