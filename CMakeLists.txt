cmake_minimum_required(VERSION 3.16)
project(inventory_api CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Optional Postgres persistence via libpq. Default OFF: the app then uses
# the in-memory store and needs no Postgres/libpq at build or run time.
# Turning it ON only compiles the persistence layer in; it is still used
# at runtime only when DATABASE_URL or PG* env vars are set (src/DbConfig.h).
option(WITH_POSTGRES "Build optional Postgres persistence (requires libpq)" OFF)

find_package(Drogon 1.9 QUIET)
if(Drogon_FOUND)
  add_executable(inventory_api src/main.cc)
  target_compile_options(inventory_api PRIVATE -Wall -Wextra)
  target_link_libraries(inventory_api PRIVATE Drogon::Drogon)
  if(WITH_POSTGRES)
    find_package(PostgreSQL REQUIRED)
    target_compile_definitions(inventory_api PRIVATE WITH_POSTGRES)
    if(TARGET PostgreSQL::PostgreSQL)
      target_link_libraries(inventory_api PRIVATE PostgreSQL::PostgreSQL)
    else()  # older CMake FindPostgreSQL without the imported target
      target_include_directories(inventory_api PRIVATE ${PostgreSQL_INCLUDE_DIRS})
      target_link_libraries(inventory_api PRIVATE ${PostgreSQL_LIBRARIES})
    endif()
  endif()
else()
  # Tests are pure headers and must build without Drogon/Postgres installed.
  message(WARNING "Drogon 1.9 not found: skipping inventory_api executable, "
                  "building tests only. Pass -DCMAKE_PREFIX_PATH=/path/to/drogon-install "
                  "to build the app.")
  if(WITH_POSTGRES)
    message(WARNING "WITH_POSTGRES=ON but the app target is skipped (no Drogon); "
                    "Postgres code will not be compiled.")
  endif()
endif()

enable_testing()
foreach(test_name store_test web_ui_test db_config_test auth_config_test)
  add_executable(${test_name} tests/${test_name}.cc)
  target_compile_options(${test_name} PRIVATE -Wall -Wextra)
  add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
