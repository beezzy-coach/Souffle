# Passerelle C++17 : réception UDP, validation, stockage, API HTTP + carte.

find_package(Threads REQUIRED)

add_library(souffle_gateway STATIC
    src/api.cpp
    src/http.cpp
    src/json.cpp
    src/measurement.cpp
    src/server.cpp
    src/store.cpp
    src/validation.cpp
)
target_include_directories(souffle_gateway PUBLIC src)
# La passerelle réutilise le calcul de l'indice ATMO du firmware (atmo.c).
target_link_libraries(souffle_gateway PUBLIC souffle_core Threads::Threads)
target_compile_options(souffle_gateway PRIVATE ${SOUFFLE_WARNINGS})

add_executable(souffle-gateway src/main.cpp)
target_link_libraries(souffle-gateway PRIVATE souffle_gateway)
target_compile_options(souffle-gateway PRIVATE ${SOUFFLE_WARNINGS})

if(BUILD_TESTING)
    add_executable(test_gateway tests/test_gateway.cpp)
    target_link_libraries(test_gateway PRIVATE souffle_gateway)
    add_test(NAME gateway COMMAND test_gateway)
endif()
