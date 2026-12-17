# misc
OPTION(ENABLE_CACHE "Enable cache if available" ON)
OPTION(WARNINGS_AS_ERRORS "Treat compiler warnings as errors" TRUE)
OPTION(ENABLE_DOXYGEN "Enable doxygen doc builds of source" OFF)
OPTION(ENABLE_SPHINX "Enable Sphinx HTML documentation builds" OFF)
OPTION(ENABLE_COVERAGE "Enable coverage reporting for gcc/clang" FALSE)
OPTION(ENABLE_OUTPUT "Enable register dumps and example output" OFF)
OPTION(ENABLE_AMALGAMATION "Generate a single TypeSafeRegister header" OFF)
OPTION(BUILD_SHARED_LIBS "Enable compilation of shared libraries" OFF)
OPTION(ENABLE_TESTING "Enable Test Builds" ON)
OPTION(ENABLE_FUZZING "Enable Fuzzing Builds" OFF)
OPTION(ENABLE_PACKAGING "Enable CPack package generation" OFF)
OPTION(ENABLE_SBOM "Generate an SPDX SBOM during install/export" OFF)

# sanitizer options
OPTION(ENABLE_SANITIZER_ADDRESS "Enable address sanitizer" FALSE)
OPTION(ENABLE_SANITIZER_LEAK "Enable leak sanitizer" FALSE)
OPTION(ENABLE_SANITIZER_UNDEFINED_BEHAVIOR "Enable undefined behavior sanitizer" FALSE)
OPTION(ENABLE_SANITIZER_THREAD "Enable thread sanitizer" FALSE)
OPTION(ENABLE_SANITIZER_MEMORY "Enable memory sanitizer" FALSE)

# link time option
OPTION(ENABLE_IPO "Enable Interprocedural Optimization, aka Link Time Optimization (LTO)" OFF)

# static analyzers options
OPTION(ENABLE_CPPCHECK "Enable static analysis with cppcheck" OFF)
OPTION(ENABLE_CLANG_TIDY "Enable static analysis with clang-tidy" OFF)
OPTION(ENABLE_INCLUDE_WHAT_YOU_USE "Enable static analysis with include-what-you-use" OFF)

# Very basic PCH example
OPTION(ENABLE_PCH "Enable Precompiled Headers" OFF)

# define example project
OPTION(ENABLE_STMICRO_EXAMPLE "Enable example for STMicro" ON)
OPTION(ENABLE_NORDIC_EXAMPLE "Enable example for Nordic" ON)
