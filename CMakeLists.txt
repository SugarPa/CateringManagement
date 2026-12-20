cmake_minimum_required(VERSION 3.16)
project(CateringManagement VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(CateringManagement
    src/main.cpp
    src/MainWindow.cpp
    src/Service.cpp
    src/Food.cpp
    src/Client.cpp
    src/Employee.cpp
    src/Order.cpp
    src/CateringManager.cpp
    src/OrderDialog.cpp

    headers/MainWindow.h
    headers/Service.h
    headers/Food.h
    headers/Appetizer.h
    headers/HotDish.h
    headers/Dessert.h
    headers/Drink.h
    headers/Salad.h
    headers/Bakery.h
    headers/SideDish.h
    headers/Client.h
    headers/Employee.h
    headers/Order.h
    headers/CateringManager.h
    headers/OrderDialog.h

    exceptions/CateringException.h
    exceptions/ValidationException.h
    exceptions/DataException.h
    exceptions/OrderException.h
    exceptions/ClientException.h
    exceptions/EmployeeException.h
    exceptions/ServiceException.h
    exceptions/DishException.h
    exceptions/FileException.h
    exceptions/NotFoundException.h
)

target_include_directories(CateringManagement PRIVATE headers exceptions)
target_link_libraries(CateringManagement PRIVATE Qt6::Widgets)

if(NOT EXISTS "${CMAKE_CURRENT_BINARY_DIR}/catering_data.json")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/catering_data.json" "${CMAKE_CURRENT_BINARY_DIR}/catering_data.json" COPYONLY)
endif()
