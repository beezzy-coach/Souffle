# Cœur portable du firmware : compilé pour l'ordinateur (simulateur + tests).
# Le build ESP32 est séparé : voir platform/esp32.

add_library(souffle_core STATIC
    src/atmo.c
    src/correction.c
    src/measurement.c
    src/payload.c
    src/pms5003.c
    src/ringbuf.c
    src/sht31.c
)
target_include_directories(souffle_core PUBLIC include)
target_compile_options(souffle_core PRIVATE ${SOUFFLE_WARNINGS})

add_library(souffle_sim_sensors STATIC platform/host/sim_sensors.c)
target_link_libraries(souffle_sim_sensors PUBLIC souffle_core m)
target_compile_options(souffle_sim_sensors PRIVATE ${SOUFFLE_WARNINGS})

add_executable(souffle-sim platform/host/main.c)
target_link_libraries(souffle-sim PRIVATE souffle_sim_sensors)
target_compile_options(souffle-sim PRIVATE ${SOUFFLE_WARNINGS})

if(BUILD_TESTING)
    add_executable(test_firmware tests/test_firmware.c)
    target_link_libraries(test_firmware PRIVATE souffle_sim_sensors)
    add_test(NAME firmware COMMAND test_firmware)
endif()
