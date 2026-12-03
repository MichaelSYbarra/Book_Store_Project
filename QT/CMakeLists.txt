
cmake_minimum_required(VERSION 3.16)

project(BookStoreClient VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

add_executable(BookStoreClient
    src/main.cpp

    src/MainWindow.h
    src/MainWindow.cpp

    src/auth/AuthManager.h
    src/auth/AuthManager.cpp

    src/pages/LoginPage.h
    src/pages/LoginPage.cpp

    src/pages/CustomerHomePage.h
    src/pages/CustomerHomePage.cpp
)

target_link_libraries(BookStoreClient
    PRIVATE
    Qt6::Widgets
    Qt6::Network
)
