# Large lookup tables (terrain, shading, movie decoding) are generated from the
# formulas in the source. With the original executable at hand, every value is
# also compared with it.
set(OPENSMACX_TABLES_DIR "${PROJECT_SOURCE_DIR}/build/recovery/preparation/terrain-data")
execute_process(
    COMMAND ${OPENSMACX_RUN_PYTHON} -c
        "import sys; from pathlib import Path; from runpy import run_path; run_path(sys.argv[1])['project_initializers'](Path(sys.argv[2]), Path(sys.argv[3]) if sys.argv[3] else None, Path(sys.argv[4]))"
        "${PROJECT_SOURCE_DIR}/recovery/terrain_data.py" "${PROJECT_SOURCE_DIR}"
        "${OPENSMACX_ORIGINAL_IMAGE}" "${OPENSMACX_TABLES_DIR}"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    RESULT_VARIABLE OPENSMACX_TABLES_RESULT ERROR_VARIABLE OPENSMACX_TABLES_ERROR)
if(NOT OPENSMACX_TABLES_RESULT EQUAL 0)
    message(FATAL_ERROR "Table generation failed: ${OPENSMACX_TABLES_ERROR}")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${OPENSMACX_ORIGINAL_IMAGE} "${PROJECT_SOURCE_DIR}/game/IMAGE_PIN"
    "${PROJECT_SOURCE_DIR}/game/game.cpp" "${PROJECT_SOURCE_DIR}/game/mapwin.cpp"
    "${PROJECT_SOURCE_DIR}/game/interface_assets.cpp"
    "${PROJECT_SOURCE_DIR}/game/mapwin_terrain.cpp"
    "${PROJECT_SOURCE_DIR}/game/map.cpp"
    "${PROJECT_SOURCE_DIR}/game/map_grid.cpp"
    "${PROJECT_SOURCE_DIR}/libs/uv/movie_media_decoder.cpp"
    "${PROJECT_SOURCE_DIR}/libs/caviar/caviar_angles.cpp"
    "${PROJECT_SOURCE_DIR}/libs/jackal/graphicwin.cpp"
    "${PROJECT_SOURCE_DIR}/recovery/terrain_data.py")
