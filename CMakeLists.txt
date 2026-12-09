cmake_minimum_required(VERSION 4.3)
project(CFLAP__)

add_library(cflap_core STATIC
    src/core/simulator.cpp
    src/core/state_names.cpp
    src/core/storage.cpp
    src/core/validation.cpp
)
target_include_directories(cflap_core PUBLIC include)
target_compile_features(cflap_core PUBLIC cxx_std_20)

if(WIN32)
    set(CFLAP_APP_ICON_PATH "${CMAKE_CURRENT_SOURCE_DIR}/assets/cflap_logo.ico")
    configure_file(
        src/ui/app_icon.rc.in
        "${CMAKE_CURRENT_BINARY_DIR}/cflap_app_icon.rc"
        @ONLY
    )
    set_source_files_properties(
        "${CMAKE_CURRENT_BINARY_DIR}/cflap_app_icon.rc"
        PROPERTIES OBJECT_DEPENDS "${CFLAP_APP_ICON_PATH}"
    )
    add_executable(CFLAP__ WIN32
        "${CMAKE_CURRENT_BINARY_DIR}/cflap_app_icon.rc"
        src/main.cpp
        src/ui/canvas_renderer.cpp
        src/ui/dark_theme.cpp
        src/ui/file_dialogs.cpp
        src/ui/gui.cpp
        src/ui/sidebar.cpp
        src/ui/toolbar.cpp
    )
    target_link_libraries(CFLAP__ PRIVATE
        cflap_core comdlg32 dwmapi gdi32 user32 uxtheme
    )
else()
    message(FATAL_ERROR "CFLAP++ currently uses the native Windows GUI API.")
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(CFLAPTests
        tests/simulator_tests.cpp
        tests/state_names_tests.cpp
        tests/storage_tests.cpp
        tests/test_main.cpp
        tests/validation_tests.cpp
    )
    target_include_directories(CFLAPTests PRIVATE tests)
    target_link_libraries(CFLAPTests PRIVATE cflap_core)
    add_test(NAME LbaSimulatorTests COMMAND CFLAPTests)
endif()
