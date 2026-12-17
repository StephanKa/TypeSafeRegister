ADD_EXECUTABLE(TypeSafeRegisterFuzzer fuzz_tester.cpp)

TARGET_INCLUDE_DIRECTORIES(TypeSafeRegisterFuzzer PRIVATE ${PROJECT_SOURCE_DIR}/include)
TARGET_LINK_LIBRARIES(TypeSafeRegisterFuzzer PRIVATE project_warnings project_options)

TARGET_COMPILE_OPTIONS(TypeSafeRegisterFuzzer PRIVATE
    -fsanitize=fuzzer,undefined,address
    -fno-omit-frame-pointer)
TARGET_LINK_OPTIONS(TypeSafeRegisterFuzzer PRIVATE
    -fsanitize=fuzzer,undefined,address)

SET(FUZZ_RUNTIME 10 CACHE STRING "Seconds to run the libFuzzer target during CTest")
ADD_TEST(NAME TypeSafeRegisterFuzzerRun
    COMMAND TypeSafeRegisterFuzzer -max_total_time=${FUZZ_RUNTIME})
