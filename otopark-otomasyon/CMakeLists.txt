cmake_minimum_required(VERSION 3.14)
project(otopark_otomasyon LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Header-only HTTP server kütüphanesi
FetchContent_Declare(
  httplib
  GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
  GIT_TAG v0.15.3
)

# Header-only JSON kütüphanesi
FetchContent_Declare(
  json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3
)

FetchContent_MakeAvailable(httplib json)

find_package(Threads REQUIRED)

add_executable(otopark_api src/main.cpp)

target_link_libraries(otopark_api
  PRIVATE
    httplib::httplib
    nlohmann_json::nlohmann_json
    Threads::Threads
)
