ADD_EXECUTABLE(SvdReflectionExample main.cpp)
TARGET_INCLUDE_DIRECTORIES(SvdReflectionExample PRIVATE ${CMAKE_SOURCE_DIR}/include)
TARGET_LINK_LIBRARIES(SvdReflectionExample PRIVATE project_warnings)
TARGET_COMPILE_OPTIONS(SvdReflectionExample PRIVATE -std=c++26 -freflection -Wno-error=shadow)