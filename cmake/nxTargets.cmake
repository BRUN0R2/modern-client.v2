# SPDX-FileCopyrightText: 2026 Modern-Client.v2 contributors
# SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Rook-Plugin-Exception

# Helpers that give every project target the same structure and warning policy.

include_guard(GLOBAL)

include(nxLayers)

# Applies the project warning policy (docs/02, section 12) to a target we own, and MSVC's room for its
# objects' sections. Warnings are per-target so third-party code is never compiled with them.
function(nxTargetDefaults target)
    if(MSVC)
        target_compile_options(${target} PRIVATE
            /W4
            /w14242       # conversion with possible loss of data
            /w14254       # conversion between bit-fields of different widths
            /w14263       # member function hides a base class virtual function
            /w14265       # class with virtual functions has a non-virtual destructor
            /w14287       # unsigned/negative constant mismatch
            /we4289       # loop control variable used outside the loop
            /w14296       # expression is always true or always false
            /w14311       # pointer truncation
            /w14545 /w14546 /w14547 /w14549  # malformed or ineffective comma expressions
            /w14555       # expression has no effect
            /w14619       # unknown warning number in #pragma warning
            /w14640       # thread-unsafe construction of a local static
            /w14826       # sign-extending conversion
            /w14905 /w14906  # string literal cast to a different character type
            /w14928       # illegal copy-initialization
            /wd4324       # structure padded due to alignas: intentional (cache-line separation)
            # A COFF object holds at most 65,279 sections, one for each inline function and constant: a
            # unit of many passes it once AddressSanitizer and libFuzzer instrument it (cs.shared's
            # weapons.cpp in fuzz-windows-msvc, C1128). /bigobj lifts the limit and changes no code.
            /bigobj
            $<$<BOOL:${NX_WARNINGS_AS_ERRORS}>:/WX>)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic
            -Wconversion -Wsign-conversion -Wdouble-promotion
            -Wshadow -Wnon-virtual-dtor -Woverloaded-virtual
            -Wold-style-cast -Wcast-align -Wnull-dereference
            -Wformat=2 -Wimplicit-fallthrough
            # GCC's -Wshadow refuses a constructor parameter named like a member of its class, Clang's
            # only with this group: without it the Clang build passes what the GCC build refuses. The
            # other groups of -Wshadow-all stay off, as each also refuses what GCC accepts (docs/17, 2.2).
            $<$<CXX_COMPILER_ID:Clang>:-Wshadow-field-in-constructor>
            $<$<BOOL:${NX_WARNINGS_AS_ERRORS}>:-Werror>)
    endif()
endfunction()

# nxAddModuleLibrary(<target>
#     ALIAS   <namespace::name>
#     LAYER   <layer of docs/01-architecture.md, section 1.1>
#     MODULES <module interface units (.cppm), relative to src/>...
#     [SOURCES <implementation units (.cpp)>...]
#     [DEPENDS <targets>...]
#     [LATERAL <the DEPENDS of the same layer that docs/01 declares>...])
#
# Creates a static library whose public interface is a set of C++ named modules. Every
# project module may `import std;` (nx::std is linked publicly). The layer is checked against
# the layers of the project modules in DEPENDS, and DEPENDS against what MODULES and SOURCES
# import, once every module exists (cmake/nxLayers.cmake).
function(nxAddModuleLibrary target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "ALIAS;LAYER" "MODULES;SOURCES;DEPENDS;LATERAL")

    if(NOT arg_MODULES)
        message(FATAL_ERROR "nxAddModuleLibrary(${target}): MODULES is required")
    endif()
    if(NOT arg_ALIAS)
        message(FATAL_ERROR "nxAddModuleLibrary(${target}): ALIAS is required")
    endif()

    add_library(${target} STATIC)
    nxDeclareModuleLayer(${target} "${arg_LAYER}" DEPENDS ${arg_DEPENDS} LATERAL ${arg_LATERAL}
        SOURCES ${arg_MODULES} ${arg_SOURCES})
    target_sources(${target}
        PUBLIC
            FILE_SET CXX_MODULES
            BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/src"
            FILES ${arg_MODULES})

    if(arg_SOURCES)
        target_sources(${target} PRIVATE ${arg_SOURCES})
    endif()
    target_link_libraries(${target} PUBLIC nx::std ${arg_DEPENDS})

    target_compile_features(${target} PUBLIC cxx_std_${NX_CXX_STANDARD})
    nxTargetDefaults(${target})
    add_library(${arg_ALIAS} ALIAS ${target})
endfunction()

# nxAddProgram(<target> SOURCES <files>... [DEPENDS <targets>...])
#
# Creates a program of the project (an application or a tool) in bin/, next to the data/ it reads:
# a copy of the repository's data/ that every build synchronizes. With MSVC its manifest
# (cmake/nxProgram.manifest) makes UTF-8 the code page of its command line and of the Windows
# narrow-character functions, and lets it use paths longer than MAX_PATH where Windows allows them.
function(nxAddProgram target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;DEPENDS")

    if(NOT arg_SOURCES)
        message(FATAL_ERROR "nxAddProgram(${target}): SOURCES is required")
    endif()

    add_executable(${target} ${arg_SOURCES})
    if(MSVC)
        target_sources(${target} PRIVATE "${PROJECT_SOURCE_DIR}/cmake/nxProgram.manifest")
    endif()
    target_link_libraries(${target} PRIVATE nx::std ${arg_DEPENDS})
    nxTargetDefaults(${target})

    if(NOT TARGET nxProgramData)
        add_custom_target(nxProgramData
            COMMAND "${CMAKE_COMMAND}" -E copy_directory_if_different
                "${PROJECT_SOURCE_DIR}/data" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/data"
            COMMAND "${CMAKE_COMMAND}"
                "-DsourceData=${PROJECT_SOURCE_DIR}/data"
                "-DprogramData=${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/data"
                -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/nxPruneProgramData.cmake"
            COMMENT "Synchronizing data/ next to the programs"
            VERBATIM)
    endif()
    add_dependencies(${target} nxProgramData)
endfunction()

# nxAddShaders(<target> SOURCES <Slang sources>...)
#
# Compiles each Slang source to one SPIR-V module with every entry point of the file, under its own
# name, into bin/shaders/<path of the source under shaders/>.spv, next to the programs that load
# them (docs/05-rendering.md, section 6). slangc is the host tool of the vcpkg shader-slang port,
# which the toolchain finds among the host triplet's tools (VCPKG_HOST_TRIPLET, set by the presets);
# its dependency file makes a change to an imported module recompile the sources that import it.
function(nxAddShaders target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES")

    if(NOT arg_SOURCES)
        message(FATAL_ERROR "nxAddShaders(${target}): SOURCES is required")
    endif()

    find_program(NX_SLANGC slangc REQUIRED)
    set(outputs "")
    foreach(source IN LISTS arg_SOURCES)
        cmake_path(ABSOLUTE_PATH source NORMALIZE OUTPUT_VARIABLE sourcePath)
        cmake_path(RELATIVE_PATH sourcePath BASE_DIRECTORY "${PROJECT_SOURCE_DIR}/shaders" OUTPUT_VARIABLE relative)
        cmake_path(REPLACE_EXTENSION relative ".spv" OUTPUT_VARIABLE relative)
        set(output "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/shaders/${relative}")
        add_custom_command(
            OUTPUT "${output}"
            COMMAND "${NX_SLANGC}" "${sourcePath}" -target spirv -fvk-use-entrypoint-name
                -o "${output}" -depfile "${output}.d"
            DEPENDS "${sourcePath}"
            DEPFILE "${output}.d"
            JOB_POOL "${CMAKE_JOB_POOL_COMPILE}"
            COMMENT "Compiling the shader ${relative}"
            VERBATIM)
        list(APPEND outputs "${output}")
    endforeach()
    add_custom_target(${target} ALL DEPENDS ${outputs})
endfunction()

# nxAddBenchmark(<target> SOURCES <files>... DEPENDS <targets>...)
#
# Creates a Google Benchmark executable. Benchmarks are not CTest tests: they are run by hand, on
# release builds (the nightly bench job is planned, docs/17-build-and-tools.md, section 7).
function(nxAddBenchmark target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;DEPENDS")

    if(NOT arg_SOURCES)
        message(FATAL_ERROR "nxAddBenchmark(${target}): SOURCES is required")
    endif()

    add_executable(${target} ${arg_SOURCES})
    target_link_libraries(${target} PRIVATE nx::std ${arg_DEPENDS} benchmark::benchmark benchmark::benchmark_main)
    nxTargetDefaults(${target})
endfunction()

# nxAddFuzzer(<target> SOURCES <files>... DEPENDS <targets>... CORPUS <directory>)
#
# Creates a fuzz target (tests/fuzz): SOURCES define nx::test::fuzz (tests/fuzz/fuzzTarget.hpp).
# Its CTest test depends on the build:
#   * with NX_FUZZ (the fuzz presets), libFuzzer fuzzes it for NX_FUZZ_SECONDS from CORPUS; new
#     inputs go to the build tree and the input of a crash to fuzzArtifacts/;
#   * otherwise it runs once on every file of CORPUS, so the seeds and every crash ever found stay
#     tests of every build.
function(nxAddFuzzer target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "CORPUS" "SOURCES;DEPENDS")

    if(NOT arg_SOURCES OR NOT arg_CORPUS)
        message(FATAL_ERROR "nxAddFuzzer(${target}): SOURCES and CORPUS are required")
    endif()

    set(fuzzDirectory "${PROJECT_SOURCE_DIR}/tests/fuzz")
    set(corpus "${CMAKE_CURRENT_SOURCE_DIR}/${arg_CORPUS}")
    add_executable(${target} ${arg_SOURCES})
    target_include_directories(${target} PRIVATE "${fuzzDirectory}")
    target_link_libraries(${target} PRIVATE nx::std ${arg_DEPENDS})
    nxTargetDefaults(${target})

    if(NX_FUZZ)
        # The preset instruments every unit; libFuzzer supplies main and calls the entry point.
        target_sources(${target} PRIVATE "${fuzzDirectory}/libFuzzerEntry.cpp")
        if(NOT MSVC)
            target_link_options(${target} PRIVATE -fsanitize=fuzzer)
        endif()
        set(workCorpus "${CMAKE_CURRENT_BINARY_DIR}/${target}Corpus")
        set(artifacts "${CMAKE_BINARY_DIR}/fuzzArtifacts")
        file(MAKE_DIRECTORY "${workCorpus}" "${artifacts}")
        # An input that runs past NX_FUZZ_INPUT_SECONDS is a hang libFuzzer reports and keeps among
        # the artifacts, rather than one the test's timeout kills without a trace.
        add_test(NAME ${target}
            COMMAND ${target} "${workCorpus}" "${corpus}"
                -max_total_time=${NX_FUZZ_SECONDS} -timeout=${NX_FUZZ_INPUT_SECONDS}
                "-artifact_prefix=${artifacts}/")
        math(EXPR timeout "${NX_FUZZ_SECONDS} * 2 + 60") # libFuzzer stops itself; this is a backstop
        set_tests_properties(${target} PROPERTIES TIMEOUT ${timeout})
    else()
        target_sources(${target} PRIVATE "${fuzzDirectory}/corpusDriver.cpp")
        target_link_libraries(${target} PRIVATE nx::core nx::platform)
        add_test(NAME ${target}.corpus COMMAND ${target} "${corpus}")
    endif()
endfunction()

# nxAddTest(<target> SOURCES <files>... DEPENDS <targets>... [ENVIRONMENT <NAME=value>...])
#
# Creates a GoogleTest executable and registers each test case with CTest, run with ENVIRONMENT.
# The helpers shared by all tests (engine/testSupport, nx::testSupport) are always linked. A developer's
# own probes, which are never committed, go in a `local` folder beside the CMakeLists.txt that calls it,
# which git ignores: their sources are built into the same executable when they are there, so that
# using one edits no tracked file (docs/18-testing-and-quality.md).
function(nxAddTest target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;DEPENDS;ENVIRONMENT")

    if(NOT arg_SOURCES)
        message(FATAL_ERROR "nxAddTest(${target}): SOURCES is required")
    endif()

    # Looked for again at each build, so that a probe added or removed needs no configure by hand.
    file(GLOB localSources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/local/*.cpp")
    add_executable(${target} ${arg_SOURCES} ${localSources})
    if(localSources)
        # A probe reaches the helpers of its test's folder as the test's own sources do.
        target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()
    target_link_libraries(${target} PRIVATE nx::std ${arg_DEPENDS} nx::testSupport GTest::gtest GTest::gtest_main)
    nxTargetDefaults(${target})
    # Listing the tests runs the executable before the first test: a CI runner scanning a freshly
    # linked file can take longer than GoogleTest's 5 seconds to start it.
    gtest_discover_tests(${target} DISCOVERY_MODE PRE_TEST DISCOVERY_TIMEOUT 60
                         PROPERTIES ENVIRONMENT "${arg_ENVIRONMENT}")
endfunction()
