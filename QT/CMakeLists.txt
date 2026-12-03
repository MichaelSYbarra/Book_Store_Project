
cmake_minimum_required(VERSION 3.16)

project(BookStoreClient VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)



add_executable(BookStoreCustomer
    src/Customer/main.cpp
    src/Customer/MainWindow.cpp
    src/Customer/MainWindow.h
    src/Customer/CustomerHomePage.cpp
    src/Customer/CustomerHomePage.h

    src/shared/auth/AuthManager.cpp
    src/shared/auth/AuthManager.h

    src/shared/pages/LoginPage.cpp
    src/shared/pages/LoginPage.h
)

add_executable(BookStoreManager
    src/Manager/main.cpp
    src/Manager/MainWindow.cpp
    src/Manager/MainWindow.h
    src/Manager/ManagerHomePage.cpp
    src/Manager/ManagerHomePage.h

    src/shared/auth/AuthManager.cpp
    src/shared/auth/AuthManager.h

    src/shared/pages/LoginPage.cpp
    src/shared/pages/LoginPage.h
)

target_link_libraries(BookStoreCustomer PRIVATE
    Qt6::Widgets
    Qt6::Network
)

target_link_libraries(BookStoreManager PRIVATE
    Qt6::Widgets
    Qt6::Network
)

target_include_directories(BookStoreCustomer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/shared
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Customer
)

target_include_directories(BookStoreManager PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/shared
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Manager
)
