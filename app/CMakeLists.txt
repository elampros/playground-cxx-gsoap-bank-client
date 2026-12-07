# bank-client - wiring only: settings (app-config-cxx), the SOAP gateway, the
# services and the menus.
add_executable(bank-client main.cpp Settings.hpp)
target_link_libraries(bank-client PRIVATE bank_cli bank_soap appconfig)
target_compile_options(bank-client PRIVATE ${BANK_WARNINGS})
