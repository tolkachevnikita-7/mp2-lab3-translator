cmake_minimum_required(VERSION 3.14)
project(mp2_translator)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GTEST_URL "https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip")
include(FetchContent)
FetchContent_Declare(
  googletest
  URL ${GTEST_URL}
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include_directories(include)

set(HEADERS
    include/tmatrix.h
    include/Stack.h
    include/Queue.h
    include/Token.h
    include/Translator.h
)

add_executable(translator
    main_test/main.cpp
    ${HEADERS}
)

# 4. Исполняемый файл с тестами
add_executable(translator_tests
    main_test/test_translator.cpp
    ${HEADERS}
)

# 5. Линкуем тесты с Google Test
target_link_libraries(translator_tests PRIVATE gtest gtest_main)

# 6. Включаем CTest для запуска тестов
enable_testing()
add_test(NAME AllTranslatorTests COMMAND translator_tests)
