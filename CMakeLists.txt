cmake_minimum_required(VERSION 3.16)
project(ALE_PROFILING LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(ALE_PROFILING_DIR ${CMAKE_CURRENT_SOURCE_DIR})

if (NOT DEFINED ALE_DIR OR ALE_DIR STREQUAL "")
	message(STATUS "ALE's development root directory was not given.")
	message(STATUS "    Please, rerun 'cmake' with the location of ALE:")
	message(STATUS "        -DALE_DIR=/absolute/path/to/ale")
	message(FATAL_ERROR "ALE_DIR must be set to the absolute path of the ALE project.")
endif()

if (NOT IS_ABSOLUTE "${ALE_DIR}")
	message(FATAL_ERROR "ALE_DIR must be an absolute path: ${ALE_DIR}")
endif()

if (NOT IS_DIRECTORY "${ALE_DIR}" OR
	NOT EXISTS "${ALE_DIR}/CMakeLists.txt" OR
	NOT EXISTS "${ALE_DIR}/ale/lexer/lexer.hpp")
	message(FATAL_ERROR "ALE_DIR must point to the ALE project root: ${ALE_DIR}")
endif()

set(default_build_type "Release")
if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	message(STATUS "Setting build type to '${default_build_type}' as none was specified.")
	set(CMAKE_BUILD_TYPE "${default_build_type}" CACHE STRING "Choose the type of build." FORCE)
	set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
		"Debug" "DebugWithLogs" "Profiling" "Instrumentation" "Release")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CheckCXXCompilerFlag)

function(add_compile_flag thing flag)
	check_cxx_compiler_flag(${flag} CXX_HAS_FLAG_${flag})
	if (CXX_HAS_FLAG_${flag})
		target_compile_options(${thing} PRIVATE ${flag})
	endif()
endfunction(add_compile_flag)

function(define_symbol thing symbol)
	target_compile_options(${thing} PRIVATE ${symbol})
endfunction(define_symbol)

function(configure_object thing)
	set_target_properties(${thing} PROPERTIES LINKER_LANGUAGE CXX)

	define_symbol(${thing} -DALE_PROFILING_DATA_DIR="${ALE_PROFILING_DIR}/lexer/data")

	add_compile_flag(${thing} -Wall)
	add_compile_flag(${thing} -Wextra)
	add_compile_flag(${thing} -Wpedantic)
	add_compile_flag(${thing} -Wconversion)
	add_compile_flag(${thing} -Wsign-conversion)

	if ("${CMAKE_BUILD_TYPE}" STREQUAL "Debug")
		add_compile_flag(${thing} -g)
		add_compile_flag(${thing} -Og)
		define_symbol(${thing} -DDEBUG)
		define_symbol(${thing} -D_GLIBCXX_DEBUG)
	elseif ("${CMAKE_BUILD_TYPE}" STREQUAL "DebugWithLogs")
		add_compile_flag(${thing} -g)
		add_compile_flag(${thing} -Og)
		define_symbol(${thing} -DDEBUG)
		define_symbol(${thing} -D_GLIBCXX_DEBUG)
		define_symbol(${thing} -DALE_LOGGING_MESSAGES)
	elseif ("${CMAKE_BUILD_TYPE}" STREQUAL "Profiling")
		add_compile_flag(${thing} -g)
		add_compile_flag(${thing} -pg)
		add_compile_flag(${thing} -fno-omit-frame-pointer)
	else()
		define_symbol(${thing} -UDEBUG)
	endif()

	target_include_directories(${thing} PRIVATE "${ALE_DIR}")
endfunction(configure_object)

get_filename_component(BUILD_TYPE_DIR "${CMAKE_BINARY_DIR}" NAME)
if (CMAKE_BUILD_TYPE STREQUAL "Debug")
	set(ALE_LIB_NAME ale)
elseif (CMAKE_BUILD_TYPE STREQUAL "DebugWithLogs")
	set(ALE_LIB_NAME alelog)
elseif (CMAKE_BUILD_TYPE STREQUAL "Profiling")
	set(ALE_LIB_NAME aleprofiling)
elseif (CMAKE_BUILD_TYPE STREQUAL "Instrumentation")
	set(ALE_LIB_NAME aleinstrumentation)
else()
	set(ALE_LIB_NAME aleoptimized)
endif()

set(ALE_LIB_DIR "${ALE_DIR}/${BUILD_TYPE_DIR}/ale")
message(STATUS "Compile against ALE library: ${ALE_LIB_DIR}/lib${ALE_LIB_NAME}.so")

add_subdirectory(lexer)
