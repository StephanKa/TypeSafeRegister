CMAKE_MINIMUM_REQUIRED(VERSION 3.23)
PROJECT(TypeSafeRegisterPackageConsumer LANGUAGES CXX)

FIND_PACKAGE(TypeSafeRegister 1.0 CONFIG REQUIRED)

ADD_EXECUTABLE(TypeSafeRegisterPackageConsumer main.cpp)
TARGET_LINK_LIBRARIES(TypeSafeRegisterPackageConsumer PRIVATE TypeSafeRegister::TypeSafeRegister)
