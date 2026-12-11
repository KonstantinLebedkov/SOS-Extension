cmake_minimum_required(VERSION 3.26)
project(SOSExtension VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
find_package(directxtk CONFIG REQUIRED)
find_package(CommonLibSSE CONFIG REQUIRED)
set(SOS_HEADER_DEPS "" CACHE PATH "Directory containing simpleini and json")
file(GLOB SOS_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_commonlibsse_plugin(SchlongsOfSkyrim SOURCES ${SOS_SOURCES}
  AUTHOR "SpongeBobHentaiSimulator" VERSION 4.1.0)
target_precompile_headers(SchlongsOfSkyrim PRIVATE src/PCH.h)
target_include_directories(SchlongsOfSkyrim PRIVATE
  "${SOS_HEADER_DEPS}/simpleini" "${SOS_HEADER_DEPS}/json/include")
target_compile_definitions(SchlongsOfSkyrim PRIVATE
  NOMINMAX _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
target_compile_options(SchlongsOfSkyrim PRIVATE /EHsc /utf-8 /permissive- /Zc:preprocessor)
