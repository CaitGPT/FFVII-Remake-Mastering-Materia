cmake_minimum_required(VERSION 3.22)
# Mastering Materia for Remake, built against UE4SS 4.0.0. Use Build.ps1.
set(TARGET MasteringMateria)
project(${TARGET} LANGUAGES CXX)

# The import library for the UE4SS.dll the mod runs with, from its export list.
get_filename_component(MSVC_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
set(UE4SS_IMPORT_LIB "${CMAKE_BINARY_DIR}/UE4SS.lib")
execute_process(COMMAND "${MSVC_BIN}/lib.exe" /nologo /machine:x64 "/def:${UE4SS_DEF}" "/out:${UE4SS_IMPORT_LIB}" RESULT_VARIABLE LIB_RESULT)
if(NOT LIB_RESULT EQUAL 0)
    message(FATAL_ERROR "lib.exe could not make UE4SS.lib")
endif()

add_library(${TARGET} SHARED "src/dllmain.cpp")
target_compile_features(${TARGET} PRIVATE cxx_std_23)
set_property(TARGET ${TARGET} PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
# The definitions of UE4SS's own Game__Shipping__Win64 build.
target_compile_definitions(${TARGET} PRIVATE
    UE_GAME UE_BUILD_SHIPPING PLATFORM_WINDOWS PLATFORM_MICROSOFT
    OVERRIDE_PLATFORM_HEADER_NAME=Windows UBT_COMPILED_PLATFORM=Win64
    UNICODE _UNICODE NOMINMAX _DISABLE_CONSTEXPR_MUTEX_CONSTRUCTOR)
target_compile_options(${TARGET} PRIVATE /utf-8 /bigobj /wd4005 /wd4251 /wd4068 /Zc:preprocessor)
set(FIRST "${UE4SS_SOURCE}/deps/first")
target_include_directories(${TARGET} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/shim"
    "${UE4SS_SOURCE}/UE4SS/include"
    "${FIRST}/String/include" "${FIRST}/LuaMadeSimple/include" "${FIRST}/LuaRaw/include" "${FIRST}/File/include"
    "${FIRST}/DynamicOutput/include" "${FIRST}/Input/include" "${FIRST}/Helpers/include" "${FIRST}/Function/include"
    "${FIRST}/Constructs/include" "${FIRST}/ASMHelper/include" "${FIRST}/Profiler/include"
    "${FIRST}/Unreal/include" "${FIRST}/Unreal/generated_include" "${FIRST}/Unreal/include/Unreal" "${FIRST}/Unreal/include/Unreal/Core"
    "${HEADER_DEPS}/zydis-v4.1.0/include" "${HEADER_DEPS}/zydis-v4.1.0/dependencies/zycore/include"
    "${HEADER_DEPS}/imgui" "${HEADER_DEPS}/ImGuiColorTextEdit")
target_link_libraries(${TARGET} PRIVATE "${UE4SS_IMPORT_LIB}")
set_target_properties(${TARGET} PROPERTIES OUTPUT_NAME "main")

# Offline check of the mastery detector on real save files (native/test); not shipped.
add_executable(detector_test "test/detector_test.cpp")
target_compile_features(detector_test PRIVATE cxx_std_20)
target_compile_definitions(detector_test PRIVATE NOMINMAX)
