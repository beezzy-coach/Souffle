# Le cœur portable du firmware (firmware/src) est compilé comme partie du composant main.
set(CORE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../..")
idf_component_register(
    SRCS "main.c"
         "${CORE_DIR}/src/atmo.c"
         "${CORE_DIR}/src/correction.c"
         "${CORE_DIR}/src/measurement.c"
         "${CORE_DIR}/src/payload.c"
         "${CORE_DIR}/src/pms5003.c"
         "${CORE_DIR}/src/ringbuf.c"
         "${CORE_DIR}/src/sht31.c"
    INCLUDE_DIRS "${CORE_DIR}/include"
)
