# bank_cli - menus and screens, written against bank_services only.
add_library(bank_cli STATIC
    include/bank/cli/BankApp.hpp
    include/bank/cli/Console.hpp
    include/bank/cli/Editing.hpp
    include/bank/cli/Format.hpp
    include/bank/cli/ListBrowser.hpp
    include/bank/cli/Menu.hpp
    include/bank/cli/Table.hpp
    include/bank/cli/Views.hpp
    src/Screens.hpp
    src/BankApp.cpp
    src/CustomerScreens.cpp
    src/AccountScreens.cpp
    src/CardScreens.cpp
    src/TransactionScreens.cpp
    src/TransferScreens.cpp
    src/FxScreens.cpp
    src/Console.cpp
    src/Editing.cpp
    src/Format.cpp
    src/Menu.cpp
    src/Views.cpp)
target_include_directories(bank_cli PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(bank_cli PUBLIC bank_services)
target_compile_options(bank_cli PRIVATE ${BANK_WARNINGS})
