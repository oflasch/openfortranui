cmake_minimum_required(VERSION 3.24)

if(APPLE AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "26.0" CACHE STRING "macOS deployment target")
endif()

if(APPLE AND NOT DEFINED CMAKE_C_COMPILER)
    find_program(OFUI_GCC16 NAMES gcc-16 gcc-15 gcc-14)
    if(OFUI_GCC16)
        set(CMAKE_C_COMPILER "${OFUI_GCC16}" CACHE FILEPATH "C compiler")
    endif()
endif()

if(APPLE)
    project(OpenFortranUI VERSION 0.1.0 LANGUAGES C Fortran OBJC)
else()
    project(OpenFortranUI VERSION 0.1.0 LANGUAGES C Fortran)
endif()

option(OFUI_ENABLE_COVERAGE "Enable code coverage instrumentation" OFF)
option(OFUI_ENABLE_SANITIZERS "Enable ASan and UBSan" OFF)
option(OFUI_BUILD_TESTS "Build test suite" ON)
option(OFUI_BUILD_EXAMPLES "Build Fortran example programs" ON)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(MSVC)
    set(OFUI_C_WARNINGS /W4 /WX)
else()
    set(OFUI_C_WARNINGS -Wall -Wextra -Werror -Wpedantic -Wshadow -Wconversion)
endif()
set(OFUI_FORT_WARNINGS -Wall -Wextra -Werror)

if(CMAKE_Fortran_COMPILER_ID STREQUAL "GNU")
    list(APPEND OFUI_FORT_WARNINGS -fdollar-ok)
elseif(WIN32 AND (CMAKE_Fortran_COMPILER_ID STREQUAL "IntelLLVM" OR CMAKE_Fortran_COMPILER_ID STREQUAL "Intel"))
    set(OFUI_FORT_WARNINGS /warn:all /WX)
endif()

set(OFUI_COV_C_FLAGS "")
set(OFUI_COV_FORT_FLAGS "")
set(OFUI_COV_LINK_FLAGS "")
if(OFUI_ENABLE_COVERAGE AND NOT MSVC)
    set(OFUI_COV_C_FLAGS --coverage -O0 -g)
    set(OFUI_COV_FORT_FLAGS --coverage -O0 -g)
    set(OFUI_COV_LINK_FLAGS --coverage)
endif()

set(OFUI_SAN_FLAGS "")
if(OFUI_ENABLE_SANITIZERS AND NOT MSVC)
    set(OFUI_SAN_FLAGS -fsanitize=address,undefined -fno-omit-frame-pointer -O1 -g)
endif()

# Core pure C17 library
add_library(ofui_core STATIC
    src/core/ofui_status.c
    src/core/ofui_str.c
    src/core/ofui_alloc.c
    src/core/ofui_ctx.c
    src/core/ofui_lexer.c
    src/core/ofui_parser.c
    src/core/ofui_arg.c
    src/core/ofui_style.c
    src/core/ofui_layout.c
    src/core/ofui_runtime.c
    src/core/ofui_controls.c
    src/core/ofui_controls_ext.c
    src/core/ofui_chrome.c
    src/core/ofui_containers.c
    src/core/ofui_services.c
    src/core/ofui_graphics.c
    src/core/ofui_plot.c
    src/core/ofui_gl_print.c
    src/core/ofui_win32_stubs.c
    src/core/ofui_registry.c
    src/core/ofui_editor.c
    src/core/ofui_console.c
    src/core/ofui_tex.c
)
target_include_directories(ofui_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(ofui_core PRIVATE ${OFUI_C_WARNINGS} ${OFUI_COV_C_FLAGS} ${OFUI_SAN_FLAGS})

# macOS Cocoa backend (plain Objective-C, zero C++)
set(OFUI_OBJC_COV_LINK_LIBS "")
if(APPLE)
    add_library(ofui_backend_cocoa STATIC
        src/backends/cocoa/ofui_backend_cocoa.m
    )
    target_include_directories(ofui_backend_cocoa PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(ofui_backend_cocoa PUBLIC ofui_core "-framework Cocoa" "-framework OpenGL" "-framework ImageIO")
    target_compile_options(ofui_backend_cocoa PRIVATE -Wall -Wextra -Werror -Wno-deprecated-declarations -fobjc-arc)
    if(OFUI_ENABLE_COVERAGE)
        target_compile_options(ofui_backend_cocoa PRIVATE --coverage -O0 -g)
        execute_process(
            COMMAND ${CMAKE_OBJC_COMPILER} -print-resource-dir
            OUTPUT_VARIABLE OFUI_CLANG_RES_DIR
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        set(OFUI_OBJC_COV_LINK_LIBS "${OFUI_CLANG_RES_DIR}/lib/darwin/libclang_rt.profile_osx.a")
    endif()
endif()

# Headless PAL & default context bridge (defaults to Cocoa on macOS unless OFUI_BACKEND=headless)
add_library(ofui_pal STATIC
    src/pal/ofui_default_ctx.c
    src/backends/headless/ofui_backend_headless.c
)
target_include_directories(ofui_pal PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(APPLE)
    target_link_libraries(ofui_pal PUBLIC ofui_core ofui_backend_cocoa ${OFUI_OBJC_COV_LINK_LIBS})
else()
    target_link_libraries(ofui_pal PUBLIC ofui_core)
endif()
target_compile_options(ofui_pal PRIVATE ${OFUI_C_WARNINGS} ${OFUI_COV_C_FLAGS} ${OFUI_SAN_FLAGS})

# Preprocessor library & CLI tool
add_library(ofui_preproc_lib STATIC
    src/tools/preproc/ofui_preproc.c
)
target_include_directories(ofui_preproc_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ofui_preproc_lib PUBLIC ofui_core)
target_compile_options(ofui_preproc_lib PRIVATE ${OFUI_C_WARNINGS} ${OFUI_COV_C_FLAGS} ${OFUI_SAN_FLAGS})

add_executable(ofui-preproc src/tools/preproc/main.c)
target_link_libraries(ofui-preproc PRIVATE ofui_preproc_lib)
target_compile_options(ofui-preproc PRIVATE ${OFUI_C_WARNINGS} ${OFUI_COV_C_FLAGS} ${OFUI_SAN_FLAGS})
target_link_options(ofui-preproc PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})

# Fortran 2018 library
add_library(ofui_cfi_bridge STATIC
    src/fortran/ofui_cfi_bridge.c
    src/fortran/ofui_cw_api.c
)
target_include_directories(ofui_cfi_bridge PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ofui_cfi_bridge PUBLIC ofui_pal)
target_compile_options(ofui_cfi_bridge PRIVATE ${OFUI_C_WARNINGS} ${OFUI_COV_C_FLAGS} ${OFUI_SAN_FLAGS})

add_library(ofui_fortran STATIC
    src/fortran/ofui_version.f90
    src/fortran/clearwin.f90
)
target_link_libraries(ofui_fortran PUBLIC ofui_cfi_bridge)
target_compile_options(ofui_fortran PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_COV_FORT_FLAGS} ${OFUI_SAN_FLAGS})
set_target_properties(ofui_fortran PROPERTIES Fortran_MODULE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/mod)
target_include_directories(ofui_fortran PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/mod)

if(OFUI_BUILD_TESTS)
    enable_testing()

    add_library(ofui_ftn_test_harness STATIC tests/harness/ofui_ftn_test.f90)
    target_compile_options(ofui_ftn_test_harness PRIVATE ${OFUI_FORT_WARNINGS})
    set_target_properties(ofui_ftn_test_harness PROPERTIES Fortran_MODULE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/test_mod)
    target_include_directories(ofui_ftn_test_harness PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/test_mod)

    add_executable(test_phase00_core tests/unit/test_phase00_core.c)
    target_include_directories(test_phase00_core PRIVATE tests/harness)
    target_link_libraries(test_phase00_core PRIVATE ofui_pal m)
    target_compile_options(test_phase00_core PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase00_core PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase00_core COMMAND test_phase00_core)

    add_executable(test_phase01_parser tests/unit/test_phase01_parser.c)
    target_include_directories(test_phase01_parser PRIVATE tests/harness)
    target_link_libraries(test_phase01_parser PRIVATE ofui_core m)
    target_compile_options(test_phase01_parser PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase01_parser PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase01_parser COMMAND test_phase01_parser)

    add_executable(test_phase02_arg_preproc tests/unit/test_phase02_arg_preproc.c)
    target_include_directories(test_phase02_arg_preproc PRIVATE tests/harness)
    target_link_libraries(test_phase02_arg_preproc PRIVATE ofui_preproc_lib ofui_cfi_bridge m)
    target_compile_options(test_phase02_arg_preproc PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase02_arg_preproc PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase02_arg_preproc COMMAND test_phase02_arg_preproc)

    add_executable(test_phase03_layout tests/unit/test_phase03_layout.c)
    target_include_directories(test_phase03_layout PRIVATE tests/harness)
    target_link_libraries(test_phase03_layout PRIVATE ofui_pal m)
    target_compile_options(test_phase03_layout PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase03_layout PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase03_layout COMMAND test_phase03_layout)
    set_tests_properties(test_phase03_layout PROPERTIES ENVIRONMENT "OFUI_BACKEND=headless")

    add_executable(test_phase04_runtime tests/unit/test_phase04_runtime.c)
    target_include_directories(test_phase04_runtime PRIVATE tests/harness)
    target_link_libraries(test_phase04_runtime PRIVATE ofui_pal m)
    target_compile_options(test_phase04_runtime PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase04_runtime PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase04_runtime COMMAND test_phase04_runtime)

    add_executable(test_phase05_controls tests/unit/test_phase05_controls.c)
    target_include_directories(test_phase05_controls PRIVATE tests/harness)
    target_link_libraries(test_phase05_controls PRIVATE ofui_pal m)
    target_compile_options(test_phase05_controls PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase05_controls PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase05_controls COMMAND test_phase05_controls)

    add_executable(test_phase06_controls_ext tests/unit/test_phase06_controls_ext.c)
    target_include_directories(test_phase06_controls_ext PRIVATE tests/harness)
    target_link_libraries(test_phase06_controls_ext PRIVATE ofui_pal m)
    target_compile_options(test_phase06_controls_ext PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase06_controls_ext PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase06_controls_ext COMMAND test_phase06_controls_ext)

    add_executable(test_phase07_chrome tests/unit/test_phase07_chrome.c)
    target_include_directories(test_phase07_chrome PRIVATE tests/harness)
    target_link_libraries(test_phase07_chrome PRIVATE ofui_pal m)
    target_compile_options(test_phase07_chrome PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase07_chrome PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase07_chrome COMMAND test_phase07_chrome)

    add_executable(test_phase08_containers tests/unit/test_phase08_containers.c)
    target_include_directories(test_phase08_containers PRIVATE tests/harness)
    target_link_libraries(test_phase08_containers PRIVATE ofui_pal m)
    target_compile_options(test_phase08_containers PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase08_containers PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase08_containers COMMAND test_phase08_containers)

    add_executable(test_phase09_services tests/unit/test_phase09_services.c)
    target_include_directories(test_phase09_services PRIVATE tests/harness)
    target_link_libraries(test_phase09_services PRIVATE ofui_pal m)
    target_compile_options(test_phase09_services PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase09_services PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase09_services COMMAND test_phase09_services)

    add_executable(test_phase10_graphics tests/unit/test_phase10_graphics.c)
    target_include_directories(test_phase10_graphics PRIVATE tests/harness)
    target_link_libraries(test_phase10_graphics PRIVATE ofui_pal m)
    target_compile_options(test_phase10_graphics PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase10_graphics PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase10_graphics COMMAND test_phase10_graphics)

    add_executable(test_phase11_plot tests/unit/test_phase11_plot.c)
    target_include_directories(test_phase11_plot PRIVATE tests/harness)
    target_link_libraries(test_phase11_plot PRIVATE ofui_pal m)
    target_compile_options(test_phase11_plot PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase11_plot PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase11_plot COMMAND test_phase11_plot)

    add_executable(test_phase12_gl_print tests/unit/test_phase12_gl_print.c)
    target_include_directories(test_phase12_gl_print PRIVATE tests/harness)
    target_link_libraries(test_phase12_gl_print PRIVATE ofui_pal m)
    target_compile_options(test_phase12_gl_print PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase12_gl_print PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase12_gl_print COMMAND test_phase12_gl_print)

    add_executable(test_phase13_stubs tests/unit/test_phase13_stubs.c)
    target_include_directories(test_phase13_stubs PRIVATE tests/harness)
    target_link_libraries(test_phase13_stubs PRIVATE ofui_core m)
    target_compile_options(test_phase13_stubs PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase13_stubs PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase13_stubs COMMAND test_phase13_stubs)

    add_executable(test_parity_core tests/unit/test_parity_core.c)
    target_include_directories(test_parity_core PRIVATE tests/harness)
    target_link_libraries(test_parity_core PRIVATE ofui_pal m)
    target_compile_options(test_parity_core PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_parity_core PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_parity_core COMMAND test_parity_core)

    add_executable(test_phase_r3_editor tests/unit/test_phase_r3_editor.c)
    target_include_directories(test_phase_r3_editor PRIVATE tests/harness)
    target_link_libraries(test_phase_r3_editor PRIVATE ofui_pal m)
    target_compile_options(test_phase_r3_editor PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase_r3_editor PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase_r3_editor COMMAND test_phase_r3_editor)

    add_executable(test_phase_r4_graphics tests/unit/test_phase_r4_graphics.c)
    target_include_directories(test_phase_r4_graphics PRIVATE tests/harness)
    target_link_libraries(test_phase_r4_graphics PRIVATE ofui_pal m)
    target_compile_options(test_phase_r4_graphics PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase_r4_graphics PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase_r4_graphics COMMAND test_phase_r4_graphics)

    add_executable(test_phase_r5_services tests/unit/test_phase_r5_services.c)
    target_include_directories(test_phase_r5_services PRIVATE tests/harness)
    target_link_libraries(test_phase_r5_services PRIVATE ofui_pal m)
    target_compile_options(test_phase_r5_services PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase_r5_services PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase_r5_services COMMAND test_phase_r5_services)

    add_executable(test_phase_r6_parity tests/unit/test_phase_r6_parity.c)
    target_include_directories(test_phase_r6_parity PRIVATE tests/harness)
    target_link_libraries(test_phase_r6_parity PRIVATE ofui_pal m)
    target_compile_options(test_phase_r6_parity PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase_r6_parity PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase_r6_parity COMMAND test_phase_r6_parity)

    add_executable(test_phase_r8_cocoa_widgets tests/unit/test_phase_r8_cocoa_widgets.c)
    target_include_directories(test_phase_r8_cocoa_widgets PRIVATE tests/harness)
    target_link_libraries(test_phase_r8_cocoa_widgets PRIVATE ofui_pal m)
    target_compile_options(test_phase_r8_cocoa_widgets PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase_r8_cocoa_widgets PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase_r8_cocoa_widgets COMMAND test_phase_r8_cocoa_widgets)

    add_executable(test_phase_r9_tex_plot tests/unit/test_phase_r9_tex_plot.c)
    target_include_directories(test_phase_r9_tex_plot PRIVATE tests/harness)
    target_link_libraries(test_phase_r9_tex_plot PRIVATE ofui_cfi_bridge m)
    target_compile_options(test_phase_r9_tex_plot PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase_r9_tex_plot PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase_r9_tex_plot COMMAND test_phase_r9_tex_plot)

    add_executable(test_phase_r10_fidelity tests/unit/test_phase_r10_fidelity.c)
    target_include_directories(test_phase_r10_fidelity PRIVATE tests/harness)
    target_link_libraries(test_phase_r10_fidelity PRIVATE ofui_pal m)
    target_compile_options(test_phase_r10_fidelity PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase_r10_fidelity PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase_r10_fidelity COMMAND test_phase_r10_fidelity)

    if(APPLE)
        add_executable(test_phase04_cocoa tests/backend/test_phase04_cocoa.c)
        target_include_directories(test_phase04_cocoa PRIVATE tests/harness)
        target_link_libraries(test_phase04_cocoa PRIVATE ofui_pal m)
        target_compile_options(test_phase04_cocoa PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
        target_link_options(test_phase04_cocoa PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
        add_test(NAME test_phase04_cocoa COMMAND test_phase04_cocoa)
    endif()

    add_executable(test_phase00_fortran tests/fortran/test_phase00_fortran.f90)
    target_link_libraries(test_phase00_fortran PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase00_fortran PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase00_fortran PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase00_fortran COMMAND test_phase00_fortran)

    add_executable(test_phase02_clearwin tests/fortran/test_phase02_clearwin.f90)
    target_link_libraries(test_phase02_clearwin PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase02_clearwin PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase02_clearwin PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase02_clearwin COMMAND test_phase02_clearwin)

    add_executable(test_phase04_windows tests/fortran/test_phase04_windows.f90)
    target_link_libraries(test_phase04_windows PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase04_windows PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase04_windows PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase04_windows COMMAND test_phase04_windows)

    add_executable(test_phase05_controls_ftn tests/fortran/test_phase05_controls.f90)
    target_link_libraries(test_phase05_controls_ftn PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase05_controls_ftn PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase05_controls_ftn PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase05_controls_ftn COMMAND test_phase05_controls_ftn)

    add_executable(test_phase06_controls_ext_ftn tests/fortran/test_phase06_controls_ext.f90)
    target_link_libraries(test_phase06_controls_ext_ftn PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase06_controls_ext_ftn PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase06_controls_ext_ftn PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase06_controls_ext_ftn COMMAND test_phase06_controls_ext_ftn)

    add_executable(test_phase07_chrome_ftn tests/fortran/test_phase07_chrome.f90)
    target_link_libraries(test_phase07_chrome_ftn PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase07_chrome_ftn PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase07_chrome_ftn PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase07_chrome_ftn COMMAND test_phase07_chrome_ftn)

    add_executable(test_phase08_containers_ftn tests/fortran/test_phase08_containers.f90)
    target_link_libraries(test_phase08_containers_ftn PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase08_containers_ftn PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase08_containers_ftn PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase08_containers_ftn COMMAND test_phase08_containers_ftn)

    add_executable(test_phase09_services_ftn tests/fortran/test_phase09_services.f90)
    target_link_libraries(test_phase09_services_ftn PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase09_services_ftn PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase09_services_ftn PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase09_services_ftn COMMAND test_phase09_services_ftn)

    add_executable(test_phase10_graphics_ftn tests/fortran/test_phase10_graphics.f90)
    target_link_libraries(test_phase10_graphics_ftn PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase10_graphics_ftn PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase10_graphics_ftn PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase10_graphics_ftn COMMAND test_phase10_graphics_ftn)

    add_executable(test_phase11_plot_ftn tests/fortran/test_phase11_plot.f90)
    target_link_libraries(test_phase11_plot_ftn PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase11_plot_ftn PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase11_plot_ftn PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase11_plot_ftn COMMAND test_phase11_plot_ftn)

    add_executable(test_phase12_gl_print_ftn tests/fortran/test_phase12_gl_print.f90)
    target_link_libraries(test_phase12_gl_print_ftn PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase12_gl_print_ftn PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase12_gl_print_ftn PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase12_gl_print_ftn COMMAND test_phase12_gl_print_ftn)

    add_executable(test_parity_all_routines tests/fortran/test_parity_all_routines.f90)
    target_link_libraries(test_parity_all_routines PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_parity_all_routines PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_parity_all_routines PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_parity_all_routines COMMAND test_parity_all_routines)

    add_executable(test_phase13_compliance tests/compliance/test_phase13_compliance.f90)
    target_link_libraries(test_phase13_compliance PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase13_compliance PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase13_compliance PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase13_compliance COMMAND test_phase13_compliance)

    set(OFUI_LEGACY_AT_OUT ${CMAKE_CURRENT_BINARY_DIR}/test_phase13_legacy_at.f90)
    add_custom_command(
        OUTPUT ${OFUI_LEGACY_AT_OUT}
        COMMAND ofui-preproc -o ${OFUI_LEGACY_AT_OUT} ${CMAKE_CURRENT_SOURCE_DIR}/tests/compliance/legacy_at_sample.f90.in
        DEPENDS ofui-preproc ${CMAKE_CURRENT_SOURCE_DIR}/tests/compliance/legacy_at_sample.f90.in
        COMMENT "Preprocessing legacy FTN95 @-suffixed ClearWin+ sample with ofui-preproc"
    )
    add_executable(test_phase13_legacy_at ${OFUI_LEGACY_AT_OUT})
    target_link_libraries(test_phase13_legacy_at PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase13_legacy_at PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase13_legacy_at PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase13_legacy_at COMMAND test_phase13_legacy_at)

    add_test(NAME test_phase02_preproc_cli
        COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tests/unit/test_preproc_cli.py $<TARGET_FILE:ofui-preproc>
    )

    add_executable(test_phase_r1_cocoa_f95 tests/fortran/test_phase_r1_cocoa_f95.f90)
    target_link_libraries(test_phase_r1_cocoa_f95 PRIVATE ofui_fortran ofui_ftn_test_harness)
    target_compile_options(test_phase_r1_cocoa_f95 PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase_r1_cocoa_f95 PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase_r1_cocoa_f95 COMMAND test_phase_r1_cocoa_f95)
    set_tests_properties(test_phase_r1_cocoa_f95 PROPERTIES ENVIRONMENT "OFUI_BACKEND=cocoa_offscreen")

    # Phase R11: Published-idiom legacy FTN95 @-suffixed corpus suite (headless + cocoa_offscreen)
    set(OFUI_CORPUS_CASES
        corpus_01_fermat_spiral
        corpus_02_modal_calculator
        corpus_03_tex_graphics
        corpus_04_notepad_editor
        corpus_05_grid_data
        corpus_06_timers_audio_files
    )
    foreach(corpus_name ${OFUI_CORPUS_CASES})
        set(corpus_src ${CMAKE_CURRENT_SOURCE_DIR}/tests/corpus/${corpus_name}.f90.in)
        set(corpus_out ${CMAKE_CURRENT_BINARY_DIR}/${corpus_name}.f90)
        add_custom_command(
            OUTPUT ${corpus_out}
            COMMAND ofui-preproc -o ${corpus_out} ${corpus_src}
            DEPENDS ofui-preproc ${corpus_src}
            COMMENT "Preprocessing legacy ClearWin+ corpus ${corpus_name}"
        )
        add_executable(${corpus_name} ${corpus_out})
        target_link_libraries(${corpus_name} PRIVATE ofui_fortran ofui_ftn_test_harness)
        target_compile_options(${corpus_name} PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
        target_link_options(${corpus_name} PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
        add_test(NAME ${corpus_name}_headless COMMAND ${corpus_name})
        set_tests_properties(${corpus_name}_headless PROPERTIES ENVIRONMENT "OFUI_BACKEND=headless")
        if(APPLE)
            add_test(NAME ${corpus_name}_cocoa COMMAND ${corpus_name})
            set_tests_properties(${corpus_name}_cocoa PROPERTIES ENVIRONMENT "OFUI_BACKEND=cocoa_offscreen")
        endif()
    endforeach()

    # Phase 14: Test-only Visual Faithfulness QA Scaffolding (zero production library footprint)
    set(OFUI_VISUAL_QA_SOURCES
        tests/visual/ofui_visual_qa.c
        tests/visual/ofui_qa_headless.c
    )
    if(APPLE)
        list(APPEND OFUI_VISUAL_QA_SOURCES tests/visual/ofui_qa_cocoa.m)
    endif()
    add_library(ofui_visual_qa STATIC ${OFUI_VISUAL_QA_SOURCES})
    target_include_directories(ofui_visual_qa PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/visual
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
    target_link_libraries(ofui_visual_qa PUBLIC ofui_pal ofui_core)
    set_source_files_properties(
        tests/visual/ofui_visual_qa.c tests/visual/ofui_qa_headless.c
        PROPERTIES COMPILE_OPTIONS "${OFUI_C_WARNINGS};${OFUI_SAN_FLAGS}"
    )
    if(APPLE)
        set_source_files_properties(
            tests/visual/ofui_qa_cocoa.m
            PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Werror;-Wno-deprecated-declarations;-fobjc-arc"
        )
    endif()

    add_executable(test_phase14_visual_qa tests/visual/test_phase14_visual_qa.c)
    target_link_libraries(test_phase14_visual_qa PRIVATE ofui_visual_qa)
    target_include_directories(test_phase14_visual_qa PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests/harness)
    target_compile_options(test_phase14_visual_qa PRIVATE ${OFUI_C_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(test_phase14_visual_qa PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(NAME test_phase14_visual_qa COMMAND test_phase14_visual_qa)

    add_executable(ofui_visual_capture tests/visual/ofui_visual_capture.c)
    target_link_libraries(ofui_visual_capture PRIVATE ofui_visual_qa)
    target_compile_options(ofui_visual_capture PRIVATE ${OFUI_C_WARNINGS} -Wno-deprecated-declarations ${OFUI_SAN_FLAGS})
    target_link_options(ofui_visual_capture PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})
    add_test(
        NAME test_phase14_visual_regression
        COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_visual.py
            --capture-bin $<TARGET_FILE:ofui_visual_capture>
            --gallery ${CMAKE_CURRENT_BINARY_DIR}/visual_gallery
            --golden ${CMAKE_CURRENT_SOURCE_DIR}/tests/visual/golden
            --diff-dir ${CMAKE_CURRENT_BINARY_DIR}/visual_diffs
            --verify-diff
    )

    # Run deterministic headless unit/Fortran tests with OFUI_BACKEND=headless
    set_tests_properties(
        test_phase00_core test_phase02_arg_preproc test_phase04_runtime test_parity_core
        test_phase_r3_editor test_phase_r4_graphics test_phase_r5_services test_phase_r6_parity
        test_phase_r8_cocoa_widgets
        test_phase00_fortran test_phase02_clearwin test_phase04_windows
        test_phase05_controls_ftn test_phase06_controls_ext_ftn test_phase07_chrome_ftn
        test_phase08_containers_ftn test_phase09_services_ftn test_phase10_graphics_ftn
        test_phase11_plot_ftn test_phase12_gl_print_ftn test_parity_all_routines
        test_phase13_compliance test_phase13_legacy_at
        PROPERTIES ENVIRONMENT "OFUI_BACKEND=headless"
    )
endif()

if(OFUI_BUILD_EXAMPLES)
    add_executable(hello_clearwin examples/hello_clearwin.f90)
    target_link_libraries(hello_clearwin PRIVATE ofui_fortran)
    target_compile_options(hello_clearwin PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(hello_clearwin PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})

    add_executable(clearwin_tour examples/clearwin_tour.f90)
    target_link_libraries(clearwin_tour PRIVATE ofui_fortran)
    target_compile_options(clearwin_tour PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(clearwin_tour PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})

    set(OFUI_TOUR_LEGACY_OUT ${CMAKE_CURRENT_BINARY_DIR}/clearwin_tour_legacy.f90)
    add_custom_command(
        OUTPUT ${OFUI_TOUR_LEGACY_OUT}
        COMMAND ofui-preproc -o ${OFUI_TOUR_LEGACY_OUT} ${CMAKE_CURRENT_SOURCE_DIR}/examples/clearwin_tour_legacy.f90.in
        DEPENDS ofui-preproc ${CMAKE_CURRENT_SOURCE_DIR}/examples/clearwin_tour_legacy.f90.in
        COMMENT "Preprocessing legacy FTN95 @-suffixed tour demo with ofui-preproc"
    )
    add_executable(clearwin_tour_legacy ${OFUI_TOUR_LEGACY_OUT})
    target_link_libraries(clearwin_tour_legacy PRIVATE ofui_fortran)
    target_compile_options(clearwin_tour_legacy PRIVATE ${OFUI_FORT_WARNINGS} ${OFUI_SAN_FLAGS})
    target_link_options(clearwin_tour_legacy PRIVATE ${OFUI_COV_LINK_FLAGS} ${OFUI_SAN_FLAGS})

    if(OFUI_BUILD_TESTS)
        add_test(NAME example_hello_clearwin_headless COMMAND hello_clearwin)
        set_tests_properties(example_hello_clearwin_headless PROPERTIES ENVIRONMENT "OFUI_BACKEND=headless")
        if(APPLE)
            add_test(NAME example_hello_clearwin_cocoa COMMAND hello_clearwin)
            set_tests_properties(example_hello_clearwin_cocoa PROPERTIES ENVIRONMENT "OFUI_BACKEND=cocoa_offscreen")
        endif()
        add_test(NAME example_clearwin_tour_headless COMMAND clearwin_tour --headless)
        set_tests_properties(example_clearwin_tour_headless PROPERTIES ENVIRONMENT "OFUI_BACKEND=headless")
        add_test(NAME example_clearwin_tour_legacy COMMAND clearwin_tour_legacy)
        set_tests_properties(example_clearwin_tour_legacy PROPERTIES ENVIRONMENT "OFUI_BACKEND=headless")
    endif()
endif()
