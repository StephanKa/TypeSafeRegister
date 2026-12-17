FIND_PACKAGE(Catch2 REQUIRED)

INCLUDE(CTest)
INCLUDE(Catch)

SET(PROJECT_NAME Tests)
SET(TEMPLATE_FOLDER_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../templates)

CONFIGURE_FILE(../templates/generator/generateDefinition.py.in generateDefinition.py @ONLY)

SET(GENERATED_CONFORMANCE_SOURCE ${CMAKE_CURRENT_BINARY_DIR}/generated/TypeSafeRegisterConformance.cpp)
SET_SOURCE_FILES_PROPERTIES(${GENERATED_CONFORMANCE_SOURCE} PROPERTIES GENERATED TRUE)
ADD_EXECUTABLE(${PROJECT_NAME} tests.cpp simulation_backend_tests.cpp ${GENERATED_CONFORMANCE_SOURCE})
TARGET_INCLUDE_DIRECTORIES(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated ../include)

TARGET_LINK_LIBRARIES(${PROJECT_NAME} PRIVATE project_warnings project_options Catch2::Catch2WithMain)

IF (CMAKE_CXX_COMPILER_ID MATCHES ".*Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 22)
    TARGET_COMPILE_OPTIONS(${PROJECT_NAME} PRIVATE -Wno-error=c2y-extensions)
ENDIF ()

IF (ENABLE_AMALGAMATION)
    ADD_EXECUTABLE(AmalgamationHeaderCheck amalgamation.cpp)
    ADD_DEPENDENCIES(AmalgamationHeaderCheck TypeSafeRegisterAmalgamation)
    TARGET_INCLUDE_DIRECTORIES(AmalgamationHeaderCheck PRIVATE ${CMAKE_BINARY_DIR}/generated/include)
    TARGET_LINK_LIBRARIES(AmalgamationHeaderCheck PRIVATE project_warnings project_options)
ENDIF ()

IF (TYPESAFE_REGISTER_USE_FMT)
    TARGET_LINK_LIBRARIES(${PROJECT_NAME} PRIVATE fmt::fmt-header-only)
ENDIF ()

ADD_CUSTOM_TARGET(${PROJECT_NAME}_Generation
        COMMAND ${Python_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/generateDefinition.py)
ADD_DEPENDENCIES(${PROJECT_NAME} ${PROJECT_NAME}_Generation)

# automatically discover tests that are defined in catch based test files you can modify the unittests. Set TEST_PREFIX
# to whatever you want, or use different for different binaries
CATCH_DISCOVER_TESTS(
        ${PROJECT_NAME}
        TEST_PREFIX
        unittests.
        REPORTER
        JUnit
        OUTPUT_DIR
        .
        OUTPUT_PREFIX
        unittests.
        OUTPUT_SUFFIX
        .xml)

    ADD_TEST(NAME generator.fixture
        COMMAND ${Python_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/generator_tests.py
            ${CMAKE_CURRENT_BINARY_DIR}/generateDefinition.py
            ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/generator.svd)

    FOREACH (NEGATIVE_CASE IN ITEMS readonly_write writeonly_read wrong_enum out_of_range mixed_register_fields)
        ADD_TEST(NAME negative_compile.${NEGATIVE_CASE}
            COMMAND ${CMAKE_COMMAND}
                -DCXX=${CMAKE_CXX_COMPILER}
                -DCXX_ID=${CMAKE_CXX_COMPILER_ID}
                -DCXX_STANDARD=${CMAKE_CXX_STANDARD}
                -DINCLUDE_DIR=${PROJECT_SOURCE_DIR}/include
                -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/negative/${NEGATIVE_CASE}.cpp
                -DOUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/negative/${NEGATIVE_CASE}
                -P ${CMAKE_CURRENT_SOURCE_DIR}/negative_compile_test.cmake)
    ENDFOREACH ()

ADD_TEST(NAME external_package_consumer
    COMMAND ${CMAKE_COMMAND}
        "-DCMAKE_COMMAND=${CMAKE_COMMAND}"
        "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
        "-DBUILD_DIR=${PROJECT_BINARY_DIR}"
        "-DPREFIX=${PROJECT_BINARY_DIR}/package-consumer"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/external_package_consumer.cmake)
