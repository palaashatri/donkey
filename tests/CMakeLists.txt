include(GoogleTest)

# The package presets link the shipped executables with a static libstdc++ (DONKEY_STATIC_RUNTIME,
# set in the top-level CMakeLists). The test targets here link it dynamically. A static libstdc++
# adds its own typeinfo objects, and its __cxa_pure_virtual is not in the dynamic symbols, so the
# RTTI reader names the pure-virtual slots differently and reports classes the fixture does not
# define. donkey-cli, which the tests run, keeps the static runtime.
if(DONKEY_STATIC_RUNTIME AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set_property(DIRECTORY PROPERTY LINK_OPTIONS)
endif()

add_library(test_plugin_valid MODULE fixtures/plugins/valid_plugin.c)
target_include_directories(test_plugin_valid PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)

add_library(test_plugin_bad_abi MODULE fixtures/plugins/bad_abi_plugin.c)
target_include_directories(test_plugin_bad_abi PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)

add_library(test_plugin_crash MODULE fixtures/plugins/crash_plugin.c)
target_include_directories(test_plugin_crash PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)

add_library(test_plugin_hang MODULE fixtures/plugins/hang_plugin.c)
target_include_directories(test_plugin_hang PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)

add_library(test_plugin_ctor_crash MODULE fixtures/plugins/ctor_crash_plugin.c)
target_include_directories(test_plugin_ctor_crash PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)

add_library(test_plugin_non_terminated MODULE fixtures/plugins/non_terminated_plugin.c)
target_include_directories(test_plugin_non_terminated PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)

set_target_properties(
  test_plugin_valid
  test_plugin_bad_abi
  test_plugin_crash
  test_plugin_hang
  test_plugin_ctor_crash
  test_plugin_non_terminated
  PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON
)

# Native debugger target. Built unoptimised with frame pointers so the call
# stack and step-out tests have a frame chain to follow.
# It is compiled with -g: its DWARF is the debug-info fixture (ELF, and PE
# with MinGW; Apple keeps DWARF out of the executable).
add_executable(donkey_test_debuggee fixtures/debuggee/debuggee.c)
# Demo program for the documentation screenshots.
add_executable(donkey_demo fixtures/demo/demo.c)
if(NOT MSVC)
  target_compile_options(donkey_demo PRIVATE -O1 -g -fno-inline-functions)
endif()
# The dynamic-module fixture `debuggee load` opens at run time.
add_library(donkey_test_module SHARED fixtures/debuggee/module.c)
# Itanium RTTI fixtures (G10-T3): the same source as a PIE and as a non-PIE executable, so
# the reader is checked on both relocation models. The symbols are kept (no stripping).
if(NOT MSVC)
  add_executable(donkey_test_hierarchy fixtures/rtti/hierarchy.cpp)
  target_compile_options(donkey_test_hierarchy PRIVATE -O0 -g0 -fPIE)
  target_link_options(donkey_test_hierarchy PRIVATE -pie)
  add_executable(donkey_test_hierarchy_nopie fixtures/rtti/hierarchy.cpp)
  target_compile_options(donkey_test_hierarchy_nopie PRIVATE -O0 -g0 -fno-pie)
  target_link_options(donkey_test_hierarchy_nopie PRIVATE -no-pie)
endif()
if(NOT MSVC)
  # Stack parameters and locals for the frame-slot debug names (G04-T4). The attributes are GCC/Clang.
  add_library(donkey_test_locals SHARED fixtures/debuggee/locals.c)
  target_compile_options(donkey_test_locals PRIVATE -O0 -g -fno-omit-frame-pointer -fcf-protection=none)
endif()
if(MSVC)
  target_compile_options(donkey_test_debuggee PRIVATE /Od /Oy-)
  target_compile_options(donkey_test_module PRIVATE /Od /Oy-)
else()
  target_compile_options(donkey_test_debuggee PRIVATE -O0 -g -fno-omit-frame-pointer)
  target_compile_options(donkey_test_module PRIVATE -O0 -g -fno-omit-frame-pointer)
endif()
# On macOS the linker leaves the DWARF of an image in its object files. dsymutil gathers it into a
# .dSYM bundle, which the debug-name tests read; the image itself has no .debug_info section.
if(APPLE)
  add_custom_command(TARGET donkey_test_module POST_BUILD
                     COMMAND dsymutil $<TARGET_FILE:donkey_test_module>
                     VERBATIM)
endif()
target_link_libraries(donkey_test_debuggee PRIVATE ${CMAKE_DL_LIBS} Threads::Threads)
# Functions described by DW_AT_ranges (GCC hot/cold splitting at -O2).
if(NOT MSVC)
  add_library(donkey_ranges_fixture SHARED fixtures/dwarf/ranges.c)
  target_compile_options(donkey_ranges_fixture PRIVATE -O2 -g)
endif()
# DWARF types for the G05-T1 attach test: two compilation units describe the same types, and one
# struct has a _Atomic member that GCC describes with a DIE the reader does not record.
if(NOT MSVC)
  add_library(donkey_dwarf_types_fixture SHARED fixtures/dwarf/types_a.c fixtures/dwarf/types_b.c)
  target_include_directories(donkey_dwarf_types_fixture
                             PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/dwarf)
  target_compile_options(donkey_dwarf_types_fixture PRIVATE -O0 -g)
endif()

# Decompiler differential corpus (M8): the same source at three
# optimisation levels, built with the host C compiler.
set(DONKEY_CORPUS_LIBRARIES)
foreach(level O0 O2 O3)
  add_library(donkey_corpus_${level} SHARED corpus/corpus.c)
  if(NOT MSVC)
    target_compile_options(donkey_corpus_${level} PRIVATE -${level} -fno-stack-protector)
  endif()
  list(APPEND DONKEY_CORPUS_LIBRARIES donkey_corpus_${level})
endforeach()

# The same source with the stack protector on in every function (G21-T8), at the three levels, so
# that the canary read and check of each function are executed and compared. The protector's canary
# is read at fs:0x28, which exists on Linux x86-64 only.
set(DONKEY_CORPUS_CANARY_LIBRARIES)
if(NOT MSVC AND CMAKE_SYSTEM_NAME STREQUAL "Linux"
   AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
  foreach(level O0 O2 O3)
    add_library(donkey_corpus_canary_${level} SHARED corpus/corpus.c)
    target_compile_options(donkey_corpus_canary_${level} PRIVATE -${level} -fstack-protector-all)
    list(APPEND DONKEY_CORPUS_CANARY_LIBRARIES donkey_corpus_canary_${level})
  endforeach()
  list(APPEND DONKEY_CORPUS_LIBRARIES ${DONKEY_CORPUS_CANARY_LIBRARIES})
endif()

# The same source for x86-64-v2 (which adds POPCNT and SSE4.2) at -O3, so that the
# instructions of a newer baseline are measured too. The flag is x86 only.
if(NOT MSVC AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
  add_library(donkey_corpus_O3_v2 SHARED corpus/corpus.c)
  target_compile_options(donkey_corpus_O3_v2 PRIVATE -O3 -march=x86-64-v2 -fno-stack-protector)
  list(APPEND DONKEY_CORPUS_LIBRARIES donkey_corpus_O3_v2)
endif()

# A dense switch that compilers lower to a code jump table (G03-T3). Kept out
# of corpus.c so that the corpus function counts do not change.
add_library(donkey_jump_table_O2 SHARED corpus/jump_table.c)
if(NOT MSVC)
  target_compile_options(donkey_jump_table_O2 PRIVATE -O2 -fno-stack-protector)
endif()
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
  # GCC can move the default path into a .cold part that is laid out below the
  # entry. The lifter keeps blocks in address order (a conditional branch falls
  # through to the next block), so such a function is rejected by the verifier.
  # That limitation is recorded in the support matrix; this fixture keeps the
  # switch in one part so that it measures the jump table.
  target_compile_options(donkey_jump_table_O2 PRIVATE -fno-reorder-blocks-and-partition)
endif()
list(APPEND DONKEY_CORPUS_LIBRARIES donkey_jump_table_O2)

# Binary-diffing ground truth (G28-T1): two small libraries differing by named function
# (one changed, one added first so the rest move, one removed, plus identical twins).
# Built like the corpus libraries but kept out of DONKEY_CORPUS_LIBRARIES so the
# decompiler corpus counts do not change.
foreach(diff_version v1 v2)
  add_library(donkey_diff_${diff_version} SHARED corpus/diff_${diff_version}.c)
  if(NOT MSVC)
    target_compile_options(donkey_diff_${diff_version} PRIVATE -O0 -fno-stack-protector)
  else()
    target_compile_options(donkey_diff_${diff_version} PRIVATE /Od)
  endif()
endforeach()

# Scalar floating-point code (G01-T2 and G01-T3) on x86-64 and AArch64: each host
# builds its own machine code from the same source. Math errno is off so that sqrt
# is one instruction and no libm call remains.
if(NOT MSVC AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64|aarch64|arm64|ARM64)$")
  add_library(donkey_corpus_fp_O0 SHARED corpus/corpus_fp.c)
  target_compile_options(donkey_corpus_fp_O0 PRIVATE -O0 -fno-stack-protector -fno-math-errno
                         -ffp-contract=off)
  list(APPEND DONKEY_CORPUS_LIBRARIES donkey_corpus_fp_O0)
endif()

# G20-T4: the self-contained case of the pure-function oracle: trivial pure functions, called
# natively and through the IR interpreter. The test skips on hosts that do not build it.
if(NOT MSVC)
  add_library(donkey_r1_pure_fixture SHARED fixtures/r1/pure_fixture.c)
  target_compile_options(donkey_r1_pure_fixture PRIVATE -O0 -fno-stack-protector)
  set_target_properties(donkey_r1_pure_fixture PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

# Packed floating-point code (G08-T1) on x86-64: SSE intrinsics over lane
# buffers, so the compiled code is straight-line packed arithmetic and moves.
# Kept separate from corpus_fp.c so the scalar counts there do not change.
if(NOT MSVC AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
  add_library(donkey_corpus_simd_O2 SHARED corpus/corpus_simd.c)
  target_compile_options(donkey_corpus_simd_O2 PRIVATE -O2 -msse2 -fno-stack-protector
                         -fno-math-errno -ffp-contract=off)
  list(APPEND DONKEY_CORPUS_LIBRARIES donkey_corpus_simd_O2)
endif()

add_executable(donkey_unit_tests
  unit/acceptance_test.cpp
  unit/archive_test.cpp
  unit/bsim_index_test.cpp
  unit/tar_test.cpp
  unit/cpio_test.cpp
  unit/dyld_cache_test.cpp
  unit/fingerprint_test.cpp
  unit/firmware_test.cpp
  unit/uefi_fv_test.cpp
  unit/relocate_test.cpp
  unit/relocate_aarch64_test.cpp
  unit/demangle_test.cpp
  unit/demangle_msvc_test.cpp
  unit/demangle_rust_test.cpp
  unit/demangle_swift_test.cpp
  unit/rtti_test.cpp
  unit/signatures_test.cpp
  unit/call_paths_test.cpp
  unit/container_scan_test.cpp
  unit/coverage_test.cpp
  unit/problems_test.cpp
  unit/report_export_test.cpp
  unit/diff_test.cpp
  unit/diff_view_logic_test.cpp
  unit/diff_carry_test.cpp
  unit/signature_gen_test.cpp
  unit/signatures_musl_test.cpp
  unit/rtti_msvc_test.cpp
  unit/vtable_calls_test.cpp
  unit/link_test.cpp
  unit/link_calls_test.cpp
  unit/import_breakpoints_test.cpp
  unit/import_names_test.cpp
  unit/no_return_test.cpp
  unit/libc_models_test.cpp
  unit/link_aarch64_test.cpp
  unit/condition_test.cpp
  unit/string_literals_test.cpp
  unit/core_test.cpp
  unit/relocate_tls_test.cpp
  unit/inflate_test.cpp
  unit/zstd_test.cpp
  unit/debug_compressed_test.cpp
  unit/debug_separate_test.cpp
  unit/pdb_test.cpp
  unit/pdb_lines_test.cpp
  unit/minidump_test.cpp
  unit/relocate_got_test.cpp
  unit/relocate_common_test.cpp
  unit/records_test.cpp
  unit/decompiler_corpus_test.cpp
  unit/r1_oracle_test.cpp
  unit/binary_test.cpp
  unit/cfg_test.cpp
  unit/eh_frame_test.cpp
  unit/elf_main_discovery_test.cpp
  unit/lsda_test.cpp
  unit/gopclntab_test.cpp
  unit/gobuildinfo_test.cpp
  unit/pdata_test.cpp
  unit/xdata_test.cpp
  unit/function_starts_test.cpp
  unit/unwind_info_test.cpp
  unit/init_fini_test.cpp
  unit/data_pointers_test.cpp
  unit/data_refs_test.cpp
  unit/objc_test.cpp
  unit/overrides_test.cpp
  unit/gap_starts_test.cpp
  unit/debug_info_test.cpp
  unit/debug_test.cpp
  unit/decode_test.cpp
  unit/decode_isa_test.cpp
  unit/user_ranges_test.cpp
  unit/dwarf_line_test.cpp
  unit/incremental_test.cpp
  unit/analysis_cache_test.cpp
  unit/foundation_test.cpp
  unit/json_test.cpp
  unit/typelib_test.cpp
  unit/typelib_make_test.cpp
  unit/trace_test.cpp
  unit/typelib_apply_test.cpp
  unit/library_call_test.cpp
  unit/format_string_test.cpp
  unit/graph_layout_test.cpp
  unit/bitfields_test.cpp
  unit/ghidra_xml_test.cpp
  unit/graph_minimap_test.cpp
  unit/keymap_test.cpp
  unit/hex_inspector_test.cpp
  unit/interchange_test.cpp
  unit/struct_synth_test.cpp
  unit/symserver_test.cpp
  unit/ir_test.cpp
  unit/simd_shuffle_test.cpp
  unit/deobfuscate_test.cpp
  unit/emu_stubs_test.cpp
  unit/emulation_test.cpp
  unit/ir_json_test.cpp
  unit/slice_test.cpp
  unit/local_names_test.cpp
  unit/local_types_test.cpp
  unit/stack_delta_test.cpp
  unit/text_search_test.cpp
  unit/stack_strings_test.cpp
  unit/stack_delta_measure_test.cpp
  unit/large_file_test.cpp
  unit/nav_band_test.cpp
  unit/native_debug_test.cpp
  unit/gdb_remote_test.cpp
  unit/patch_test.cpp
  unit/plugin_extensions_test.cpp
  unit/plugin_test.cpp
  unit/project_test.cpp
  unit/equates_test.cpp
  unit/symbol_export_test.cpp
  unit/scheduler_test.cpp
  unit/sarif_test.cpp
  unit/pattern_search_test.cpp
  unit/search_test.cpp
  unit/session_test.cpp
  unit/stack_frame_model_test.cpp
  unit/rpc_backend_test.cpp
)
target_link_libraries(donkey_unit_tests PRIVATE donkey::session donkey::ir donkey::debug donkey::patch donkey::plugin GTest::gtest_main)
# G21-T1: the native callee probe (tests/corpus/call_probe.S) calls a compiled callee and captures
# its registers, so the summary the lifter inferred is checked against the real callee.
if(NOT MSVC AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64|aarch64|arm64|ARM64)$")
  enable_language(ASM)
  target_sources(donkey_unit_tests PRIVATE corpus/call_probe.S)
  target_compile_definitions(donkey_unit_tests PRIVATE DONKEY_NATIVE_CALL_PROBE=1)
endif()
# G20-T2: the R1 measurement library, and a shared library with an IFUNC symbol (ELF hosts with GCC
# or Clang) whose symbols the R1 ground truth is compared with readelf on.
if(TARGET donkey_r1)
  target_sources(donkey_unit_tests PRIVATE unit/r1_test.cpp unit/r1_ratchet_test.cpp)
  target_link_libraries(donkey_unit_tests PRIVATE donkey_r1)
  if(CMAKE_SYSTEM_NAME MATCHES "Linux|FreeBSD" AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_library(donkey_r1_ifunc SHARED r1/ifunc_lib.c)
    target_compile_options(donkey_r1_ifunc PRIVATE -O1 -g)
    target_compile_definitions(donkey_unit_tests PRIVATE
      DONKEY_R1_IFUNC_PATH="$<TARGET_FILE:donkey_r1_ifunc>")
    add_dependencies(donkey_unit_tests donkey_r1_ifunc)
  endif()
endif()
# Internal lifter declarations (src/ir/lift_internal.h) are unit-tested directly.
target_include_directories(donkey_unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src/ir)
# G31-T2: the dispatch-backend equivalence tests drive the CLI backend from
# its own translation unit, as fuzz_rpc does, against the live backend.
target_sources(donkey_unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../apps/donkey-cli/serve.cpp)
target_include_directories(donkey_unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../apps/donkey-cli)
target_compile_definitions(donkey_unit_tests PRIVATE
  DONKEY_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures"
  DONKEY_SIGNATURE_DIR="${PROJECT_SOURCE_DIR}/signatures"
  TEST_PLUGIN_VALID_PATH="$<TARGET_FILE:test_plugin_valid>"
  TEST_PLUGIN_BAD_ABI_PATH="$<TARGET_FILE:test_plugin_bad_abi>"
  TEST_PLUGIN_CRASH_PATH="$<TARGET_FILE:test_plugin_crash>"
  TEST_PLUGIN_HANG_PATH="$<TARGET_FILE:test_plugin_hang>"
  TEST_PLUGIN_CTOR_CRASH_PATH="$<TARGET_FILE:test_plugin_ctor_crash>"
  TEST_PLUGIN_NON_TERMINATED_PATH="$<TARGET_FILE:test_plugin_non_terminated>"
  DONKEY_TEST_DEBUGGEE_PATH="$<TARGET_FILE:donkey_test_debuggee>"
  DONKEY_TEST_MODULE_PATH="$<TARGET_FILE:donkey_test_module>"
  $<$<NOT:$<BOOL:${MSVC}>>:DONKEY_TEST_HIERARCHY_PATH="$<TARGET_FILE:donkey_test_hierarchy>">
  $<$<NOT:$<BOOL:${MSVC}>>:DONKEY_TEST_HIERARCHY_NOPIE_PATH="$<TARGET_FILE:donkey_test_hierarchy_nopie>">
  $<$<NOT:$<BOOL:${MSVC}>>:DONKEY_TEST_LOCALS_PATH="$<TARGET_FILE:donkey_test_locals>">
  $<$<NOT:$<BOOL:${MSVC}>>:DONKEY_RANGES_FIXTURE_PATH="$<TARGET_FILE:donkey_ranges_fixture>">
  $<$<NOT:$<BOOL:${MSVC}>>:DONKEY_TEST_DWARF_TYPES_PATH="$<TARGET_FILE:donkey_dwarf_types_fixture>">
  $<$<NOT:$<BOOL:${MSVC}>>:DONKEY_R1_PURE_FIXTURE_PATH="$<TARGET_FILE:donkey_r1_pure_fixture>">
  DONKEY_CORPUS_O0_PATH="$<TARGET_FILE:donkey_corpus_O0>"
  DONKEY_CORPUS_O2_PATH="$<TARGET_FILE:donkey_corpus_O2>"
  DONKEY_CORPUS_O3_PATH="$<TARGET_FILE:donkey_corpus_O3>"
  $<$<TARGET_EXISTS:donkey_corpus_canary_O0>:DONKEY_CORPUS_CANARY_O0_PATH="$<TARGET_FILE:donkey_corpus_canary_O0>">
  $<$<TARGET_EXISTS:donkey_corpus_canary_O2>:DONKEY_CORPUS_CANARY_O2_PATH="$<TARGET_FILE:donkey_corpus_canary_O2>">
  $<$<TARGET_EXISTS:donkey_corpus_canary_O3>:DONKEY_CORPUS_CANARY_O3_PATH="$<TARGET_FILE:donkey_corpus_canary_O3>">
  $<$<TARGET_EXISTS:donkey_corpus_O3_v2>:DONKEY_CORPUS_O3_V2_PATH="$<TARGET_FILE:donkey_corpus_O3_v2>">
  DONKEY_JUMP_TABLE_O2_PATH="$<TARGET_FILE:donkey_jump_table_O2>"
  DONKEY_DIFF_V1_PATH="$<TARGET_FILE:donkey_diff_v1>"
  DONKEY_DIFF_V2_PATH="$<TARGET_FILE:donkey_diff_v2>"
  $<$<TARGET_EXISTS:donkey_corpus_fp_O0>:DONKEY_CORPUS_FP_O0_PATH="$<TARGET_FILE:donkey_corpus_fp_O0>">
  $<$<TARGET_EXISTS:donkey_corpus_simd_O2>:DONKEY_CORPUS_SIMD_O2_PATH="$<TARGET_FILE:donkey_corpus_simd_O2>">
  DONKEY_CORPUS_REPORT="${CMAKE_CURRENT_BINARY_DIR}/decompiler-corpus-report.json"
  DONKEY_CORPUS_COMPILER="${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION} ${CMAKE_SYSTEM_PROCESSOR}"
  $<$<AND:$<NOT:$<BOOL:${MSVC}>>,$<NOT:$<BOOL:${CMAKE_CROSSCOMPILING}>>>:DONKEY_HOST_C_COMPILER="${CMAKE_C_COMPILER}">
  DONKEY_CORPUS_BUILD_DIR="${CMAKE_CURRENT_BINARY_DIR}"
  DONKEY_R1_PURE_MANIFEST="${PROJECT_SOURCE_DIR}/tools/r1/pure.json"
)
if(NOT MSVC)
  add_dependencies(donkey_unit_tests donkey_ranges_fixture donkey_dwarf_types_fixture)
endif()
if(NOT MSVC)
  add_dependencies(donkey_unit_tests donkey_test_hierarchy donkey_test_hierarchy_nopie)
  add_dependencies(donkey_unit_tests donkey_test_locals donkey_r1_pure_fixture)
endif()
add_dependencies(donkey_unit_tests donkey_demo donkey_test_debuggee donkey_test_module ${DONKEY_CORPUS_LIBRARIES} donkey_diff_v1 donkey_diff_v2 test_plugin_valid test_plugin_bad_abi test_plugin_crash test_plugin_hang test_plugin_ctor_crash test_plugin_non_terminated)
if(WIN32 AND TARGET donkey-plugin-worker)
  add_dependencies(donkey_unit_tests donkey-plugin-worker)
  add_custom_command(TARGET donkey_unit_tests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:donkey-plugin-worker>
            $<TARGET_FILE_DIR:donkey_unit_tests>/donkey-plugin-worker.exe
    VERBATIM)
endif()
donkey_apply_warnings(donkey_unit_tests)

gtest_discover_tests(donkey_unit_tests DISCOVERY_TIMEOUT 30)
if(WIN32)
  target_link_libraries(donkey_unit_tests PRIVATE psapi)
endif()

# 1 GiB memory-budget test (M10/A24). Release builds only: hashing and
# scanning a gigabyte takes tens of seconds unoptimised.
if(CMAKE_BUILD_TYPE STREQUAL "Release")
  add_executable(donkey_large_tests unit/large_file_test.cpp)
  target_link_libraries(donkey_large_tests PRIVATE donkey::analysis GTest::gtest_main)
  if(WIN32)
    target_link_libraries(donkey_large_tests PRIVATE psapi)
  endif()
  target_compile_definitions(donkey_large_tests PRIVATE
    DONKEY_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures"
    DONKEY_LARGE_FILE_TESTS=1)
  donkey_apply_warnings(donkey_large_tests)
  add_test(NAME large.load_and_analyse_1gib
           COMMAND donkey_large_tests --gtest_filter=LargeFile.Mapped1GiB*)
  set_tests_properties(large.load_and_analyse_1gib PROPERTIES TIMEOUT 600 LABELS large)
endif()

add_test(NAME cli.serve_session
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/check_serve.cmake)
set_tests_properties(cli.serve_session PROPERTIES TIMEOUT 300)
add_test(NAME cli.serve_project
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 -DLOCAL_FIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/names/add_three
                 -DUTF16_FIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/utf16/utf16
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/check_serve_project.cmake)
set_tests_properties(cli.serve_project PROPERTIES TIMEOUT 300)
add_test(NAME cli.batch_script
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/check_batch.cmake)
set_tests_properties(cli.batch_script PROPERTIES TIMEOUT 300)
# G12-T3: local names saved in a project are shown by the decompiler, a keyword name is refused,
# and a key that names nothing leaves a note.
add_test(NAME cli.local_names
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/names/add_three
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/check_local_names.cmake)
set_tests_properties(cli.local_names PROPERTIES TIMEOUT 300)
# G12-T3: local types saved in a project (a snippet and a type-store name) are shown by the
# decompiler, an unknown type is refused, and a key that names nothing leaves a note.
add_test(NAME cli.local_types
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/names/add_three
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/check_local_types.cmake)
set_tests_properties(cli.local_types PROPERTIES TIMEOUT 300)

# The optional Python client (G11-T2) is tested with pytest when Python and pytest are installed.
# The core build never depends on it, so the test is not registered without them.
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
  execute_process(COMMAND "${Python3_EXECUTABLE}" -c "import pytest"
                  RESULT_VARIABLE donkey_pytest_status
                  OUTPUT_QUIET ERROR_QUIET)
  if(donkey_pytest_status EQUAL 0)
    add_test(NAME python.rpc_client
             COMMAND ${Python3_EXECUTABLE} -m pytest -p no:cacheprovider -q
                     ${PROJECT_SOURCE_DIR}/bindings/python/tests)
    set_tests_properties(python.rpc_client PROPERTIES
      ENVIRONMENT "DONKEY_CLI=$<TARGET_FILE:donkey-cli>;PYTHONDONTWRITEBYTECODE=1"
      TIMEOUT 300)
  endif()
  # The counting rules of the import-call audit (tools/audit/import_calls.py, G24-T4).
  add_test(NAME tools.import_calls
           COMMAND ${Python3_EXECUTABLE} -I -B -m unittest discover
                   -s ${PROJECT_SOURCE_DIR}/tools/audit -p test_import_calls.py)
endif()
add_test(NAME cli.callgraph_json
         COMMAND donkey-cli callgraph $<TARGET_FILE:donkey_test_debuggee> --json)
set_tests_properties(cli.callgraph_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"edges\": \\[.*main\".*donkey_debuggee_tick.*\"unresolved\"")

# M0: the headless core never links the desktop shell's libraries.
add_test(NAME deps.core_has_no_ui_links
  COMMAND ${CMAKE_COMMAND} -DGRAPH=${CMAKE_BINARY_DIR}/donkey-core-link-graph.txt
          -P ${PROJECT_SOURCE_DIR}/cmake/checks/check_link_graph.cmake)
add_test(NAME deps.checker_rejects_ui_link
  COMMAND ${CMAKE_COMMAND} -DGRAPH=${PROJECT_SOURCE_DIR}/tests/fixtures/manifests/bad-link-graph.txt
          -P ${PROJECT_SOURCE_DIR}/cmake/checks/check_link_graph.cmake)
set_tests_properties(deps.checker_rejects_ui_link PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli.debuginfo_json
         COMMAND donkey-cli debuginfo $<TARGET_FILE:donkey_test_module> --json)
if(MSVC)
  # No DWARF with the MSVC toolchain: the command says so. On macOS the DWARF is read from the
  # dSYM bundle that dsymutil writes beside the module (see above), so the test expects it.
  set_tests_properties(cli.debuginfo_json PROPERTIES WILL_FAIL TRUE)
else()
  set_tests_properties(cli.debuginfo_json PROPERTIES
    PASS_REGULAR_EXPRESSION "\"prototype\": \"int donkey_module_answer\\(int value\\)\".*\"provenance\": \"DWARF [2-5] @")
endif()
add_test(NAME cli.debuginfo_reports_absence
         COMMAND donkey-cli debuginfo ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64)
set_tests_properties(cli.debuginfo_reports_absence PROPERTIES WILL_FAIL TRUE)
# G07-T2: the Mach-O executable's .dSYM is found by its UUID, and a file named with --debug-file is
# used only when it matches the executable (the mismatch below must fail).
add_test(NAME cli.debuginfo_dsym
         COMMAND donkey-cli debuginfo ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/dsym/dbg)
set_tests_properties(cli.debuginfo_dsym PROPERTIES
  PASS_REGULAR_EXPRESSION "separate debug file: .*dbg\\.dSYM[/\\\\]Contents[/\\\\]Resources[/\\\\]DWARF[/\\\\]dbg")
add_test(NAME cli.debuginfo_debug_file
         COMMAND donkey-cli debuginfo ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/dsym/dbg
                 --debug-file ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/dsym/dbg.dSYM/Contents/Resources/DWARF/dbg)
set_tests_properties(cli.debuginfo_debug_file PROPERTIES
  PASS_REGULAR_EXPRESSION "DWARF 4-4, 1 compile units")
add_test(NAME cli.debuginfo_debug_file_mismatch
         COMMAND donkey-cli debuginfo ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/dsym/dbg
                 --debug-file ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64)
set_tests_properties(cli.debuginfo_debug_file_mismatch PROPERTIES WILL_FAIL TRUE)
# #267 slice 2: DWARF line table CLI lookup via `donkey-cli lines`.
add_test(NAME cli.lines_reports_absence
         COMMAND donkey-cli lines ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64)
set_tests_properties(cli.lines_reports_absence PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.lines_dsym_json
         COMMAND donkey-cli lines ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/dsym/dbg --json --max-items 5)
set_tests_properties(cli.lines_dsym_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"tables\":[1-9][0-9]*,\"total_entries\":[1-9][0-9]*")
# G15-T3: a Windows minidump is recognised by its signature and summarised: the architecture, the
# exception and the threads it records.
add_test(NAME cli.core_minidump
         COMMAND donkey-cli core ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/minidump/sample.dmp)
set_tests_properties(cli.core_minidump PROPERTIES
  PASS_REGULAR_EXPRESSION "minidump: x86-64.*exception 0xc0000005 in thread 4660.*thread 4660")

add_test(NAME sbom.valid
  COMMAND ${CMAKE_COMMAND} -DSBOM=${PROJECT_BINARY_DIR}/donkey.spdx.json
          -P ${PROJECT_SOURCE_DIR}/cmake/checks/check_sbom.cmake)

# M12: the acceptance manifest names only registered tests and real fixtures.
set(DONKEY_ACCEPTANCE_UI OFF)
if(DONKEY_BUILD_UI AND DONKEY_UI_SMOKE_TEST)
  set(DONKEY_ACCEPTANCE_UI ON)
endif()
add_test(NAME acceptance.manifest
  COMMAND ${CMAKE_COMMAND} -DMANIFEST=${CMAKE_CURRENT_SOURCE_DIR}/acceptance/manifest.json
          -DBUILD_DIR=${PROJECT_BINARY_DIR} -DCTEST=${CMAKE_CTEST_COMMAND}
          -DUI=${DONKEY_ACCEPTANCE_UI} -DSOURCE_DIR=${PROJECT_SOURCE_DIR}
          -P ${PROJECT_SOURCE_DIR}/cmake/checks/check_acceptance.cmake)

add_test(NAME cli.version COMMAND donkey-cli --version)
set_tests_properties(cli.version PROPERTIES PASS_REGULAR_EXPRESSION "donkey-cli ${PROJECT_VERSION}")

add_test(NAME cli.help COMMAND donkey-cli --help)
set_tests_properties(cli.help PROPERTIES PASS_REGULAR_EXPRESSION "Usage:")

add_test(NAME cli.rejects_unknown_argument COMMAND donkey-cli --definitely-not-a-flag)
set_tests_properties(cli.rejects_unknown_argument PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli.info_elf_json
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --json)
set_tests_properties(cli.info_elf_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"schema_version\": 1.*\"format\": \"ELF\"")

# A C++ export keeps its raw name and gains its demangled form, in both outputs (G10-T4).
add_test(NAME cli.info_demangles_itanium_exports
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/cpp-exports-x86_64.so)
set_tests_properties(cli.info_demangles_itanium_exports PROPERTIES
  PASS_REGULAR_EXPRESSION "export   _ZN6shapes4areaERKNS_3BoxEi +0x[0-9a-f]+  \\[shapes::area\\(shapes::Box const&, int\\)\\]")
add_test(NAME cli.info_demangles_itanium_exports_json
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/cpp-exports-x86_64.so --json)
set_tests_properties(cli.info_demangles_itanium_exports_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"_ZN6shapes4areaERKNS_3BoxEi\", \"demangled\": \"shapes::area\\(shapes::Box const&, int\\)\"")

# Rust exports keep their raw name and gain the Rust demangling, not an Itanium one (G25-T2).
add_test(NAME cli.info_demangles_rust_exports
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/rust/rust-exports-x86_64.o)
set_tests_properties(cli.info_demangles_rust_exports PROPERTIES
  PASS_REGULAR_EXPRESSION "export +_RNvCs6OfmMC9Gti3_6sample5plain +0x[0-9a-f]+ +\\[sample::plain\\]")
add_test(NAME cli.info_demangles_rust_legacy_exports
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/rust/rust-legacy-exports-x86_64.o --json)
set_tests_properties(cli.info_demangles_rust_legacy_exports PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"_ZN6sample5plain17hf028b35a1e68d3f7E\", \"demangled\": \"sample::plain\"")

# Swift exports keep their raw name and gain the Swift demangling (G25-T4). The fixture is
# the Rust exports object with one Swift-mangled global added (no Swift toolchain on the
# generating host; see tests/fixtures/swift/PROVENANCE.md).
add_test(NAME cli.info_demangles_swift_exports
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/swift/swift-exports-x86_64.o --json)
set_tests_properties(cli.info_demangles_swift_exports PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"\\$s4main3fooyySiF\", \"demangled\": \"main\\.foo\\(Swift\\.Int\\) -> \\(\\)\"")

# Objective-C methods seed and name functions in a stripped Mach-O (G25-T3); the fixtures are
# synthetic (no llvm-objdump on the generating host; tests/fixtures/objc/PROVENANCE.md).
add_test(NAME cli.functions_objc_json
         COMMAND donkey-cli functions ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/objc/objc_x86_64 --json)
set_tests_properties(cli.functions_objc_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"-\\[Foo bar:\\]\".*\"from_objc\": true.*\"name\": \"\\+\\[Foo make\\]\"")
add_test(NAME cli.xrefs_objc_selref_json
         COMMAND donkey-cli xrefs ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/objc/objc_x86_64 --json)
set_tests_properties(cli.xrefs_objc_selref_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"to\": \"0x100001418\", \"to_name\": \"bar:\", \"kind\": \"data\"")
# A provable objc_msgSend call site gets a data xref to the selref slot it loads, whose
# to_name is the constant selector (G25-T3 follow-up; the unproven send cases in the same
# fixture get none, checked by ObjcMsgSendCallsGetSelectorXrefs).
add_test(NAME cli.xrefs_objc_msgsend_json
         COMMAND donkey-cli xrefs ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/objc/objc_msgsend_x86_64 --json)
set_tests_properties(cli.xrefs_objc_msgsend_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"from\": \"0x1000004a7\", \"to\": \"0x100001420\", \"to_name\": \"name\", \"kind\": \"data\"")

# The core command lists the thread and the mappings of an ELF core (G15-T3), with the values
# gdb reads from the same core.
add_test(NAME cli.core_lists_the_thread
         COMMAND donkey-cli core ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/core/sleeper.core)
set_tests_properties(cli.core_lists_the_thread PROPERTIES
  PASS_REGULAR_EXPRESSION "core of sleeper: 1 thread, 5 mappings\nthread 8251  signal 0  pc 0x4112f4")

if(NOT WIN32)
  add_test(NAME cli.info_isolated_json
           COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --isolate --json)
  set_tests_properties(cli.info_isolated_json PROPERTIES
    PASS_REGULAR_EXPRESSION "\"schema_version\": 1.*\"format\": \"ELF\"")
endif()

add_test(NAME cli.info_pe_human
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-pe-x86_64.exe)
set_tests_properties(cli.info_pe_human PROPERTIES
  PASS_REGULAR_EXPRESSION "ExitProcess")

add_test(NAME cli.info_macho_json
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-macho-arm64 --json)
set_tests_properties(cli.info_macho_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"architecture\": \"aarch64\"")

add_test(NAME cli.info_macho_i386_json
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-macho-i386 --json)
set_tests_properties(cli.info_macho_i386_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"format_detail\": \"Mach-O 32 \\(MH_EXECUTE\\)\".*\"architecture\": \"x86\"")

add_test(NAME cli.info_macho_fat_x86_json
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-macho-fat
                 --arch x86 --json)
set_tests_properties(cli.info_macho_fat_x86_json PROPERTIES
  PASS_REGULAR_EXPRESSION
    "\"architecture\": \"x86\".*\"fat_architectures\": \\[\"x86\", \"aarch64\"\\]")

add_test(NAME cli.disasm_raw_x86_64_json
         COMMAND donkey-cli disasm ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 --raw --arch x86_64 --base 0x1000 --address 0x1100 --count 3 --json)
set_tests_properties(cli.disasm_raw_x86_64_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"start\": \"0x1100\".*\"mnemonic\": \"push\"")

add_test(NAME cli.info_missing_file COMMAND donkey-cli info /definitely/not/here)
set_tests_properties(cli.info_missing_file PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli.disasm_elf_json
         COMMAND donkey-cli disasm ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --json)
set_tests_properties(cli.disasm_elf_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"mnemonic\": \"push\".*\"mnemonic\": \"call\".*\"target\": \"0x400109\"")

# Thumb code is decoded as Thumb and A32 as A32, per mapping-symbol range (G13): the CLI agrees
# with the analysis, where it used to read the whole listing as A32.
add_test(NAME cli.disasm_reads_thumb_ranges
         COMMAND donkey-cli disasm ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/isa/arm-thumb-mixed.elf
                 --address 0x1000 --count 8 --json)
set_tests_properties(cli.disasm_reads_thumb_ranges PROPERTIES
  PASS_REGULAR_EXPRESSION
    "\"instruction_count\": 3.*\"address\": \"0x1000\", \"bytes\": \"00bf\", \"length\": 2, \"mnemonic\": \"nop\".*\"address\": \"0x1002\", \"bytes\": \"0000a0e1\", \"length\": 4, \"mnemonic\": \"mov\".*\"address\": \"0x1006\", \"bytes\": \"7047\", \"length\": 2, \"mnemonic\": \"bx\"")

add_test(NAME cli.disasm_macho_human
         COMMAND donkey-cli disasm ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-macho-arm64)
set_tests_properties(cli.disasm_macho_human PROPERTIES
  PASS_REGULAR_EXPRESSION "0x100000f10 +c0035fd6 +ret")

add_test(NAME cli.strings_elf_json
         COMMAND donkey-cli strings ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --json)
set_tests_properties(cli.strings_elf_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"encoding\": \"ascii\", \"text\": \"hello world\"")

add_test(NAME cli.functions_elf_json
         COMMAND donkey-cli functions ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --json)
set_tests_properties(cli.functions_elf_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"_start\".*\"address\": \"0x400100\"")

add_test(NAME cli.xrefs_elf_json
         COMMAND donkey-cli xrefs ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --json)
set_tests_properties(cli.xrefs_elf_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"from\": \"0x400104\", \"to\": \"0x400109\", \"to_name\": \"[^\"]*\", \"kind\": \"call\"")

add_test(NAME cli.analyze_elf_json
         COMMAND donkey-cli analyze ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --json)
set_tests_properties(cli.analyze_elf_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"instructions\": 10, \"functions\": 2, \"xrefs\": 1, \"strings\": 1")

add_test(NAME cli.analyze_rejects_unknown_flag
         COMMAND donkey-cli analyze ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --nope)
set_tests_properties(cli.analyze_rejects_unknown_flag PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli.disasm_rejects_bad_address
         COMMAND donkey-cli disasm ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --address zz)
set_tests_properties(cli.disasm_rejects_bad_address PROPERTIES WILL_FAIL TRUE)

# ---------------------------------------------------------------------------
# Desktop shell smoke test. Default OFF: it needs a real display and GPU, so
# headless CI must never run it. Enable with -DDONKEY_UI_SMOKE_TEST=ON.
# ---------------------------------------------------------------------------

if(DONKEY_BUILD_UI AND DONKEY_UI_SMOKE_TEST)
  add_test(NAME ui.smoke_loads_elf
           COMMAND donkey ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                   --exit-after-frames 20 --config-dir ${CMAKE_CURRENT_BINARY_DIR}/ui-config/smoke)
  set_tests_properties(ui.smoke_loads_elf PROPERTIES TIMEOUT 120)

  # Each format exercises different views (PE code has instruction classes
  # the ELF fixture lacks); debug builds turn ImGui misuse into assertions.
  add_test(NAME ui.smoke_loads_pe
           COMMAND donkey ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-pe-x86_64.exe
                   --exit-after-frames 20 --config-dir ${CMAKE_CURRENT_BINARY_DIR}/ui-config/smoke)
  add_test(NAME ui.smoke_loads_macho
           COMMAND donkey ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-macho-arm64
                   --exit-after-frames 20 --config-dir ${CMAKE_CURRENT_BINARY_DIR}/ui-config/smoke)
  add_test(NAME ui.smoke_software_renderer
           COMMAND donkey --renderer software
                   ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                   --exit-after-frames 20 --config-dir ${CMAKE_CURRENT_BINARY_DIR}/ui-config/smoke)
  set_tests_properties(ui.smoke_loads_pe ui.smoke_loads_macho ui.smoke_software_renderer
                       PROPERTIES TIMEOUT 120)

  # An idle window must not keep drawing (#401): measured across Linux, macOS and Windows.
  if(Python3_Interpreter_FOUND)
    add_test(NAME ui.idle_cpu
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/ui/idle_cpu.py
                     $<TARGET_FILE:donkey>
                     ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 40)
    set_tests_properties(ui.idle_cpu PROPERTIES TIMEOUT 120)
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_test(NAME ui.idle_cpu
             COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/ui/idle_cpu.sh $<TARGET_FILE:donkey>
                     ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 40)
    set_tests_properties(ui.idle_cpu PROPERTIES TIMEOUT 120)
  endif()

  add_test(NAME ui.smoke_rejects_unknown_option COMMAND donkey --nope)
  set_tests_properties(ui.smoke_rejects_unknown_option PROPERTIES WILL_FAIL TRUE)

  # Scripted UI tests (tests/ui/*.donkeyui, docs/UI_TESTING.md): real SDL
  # input events through the real event loop, with assertions and a timing
  # report in ui-reports/. Each run gets its own layout directory.
  set(DONKEY_UI_REPORT_DIR ${CMAKE_CURRENT_BINARY_DIR}/ui-reports)
  set(DONKEY_UI_CONFIG_DIR ${CMAKE_CURRENT_BINARY_DIR}/ui-config)
  file(MAKE_DIRECTORY ${DONKEY_UI_REPORT_DIR})
  # The CTest limit only guards against a hang. The FreeBSD aarch64 CI VM runs without
  # hardware virtualisation and needs minutes per script: display_dpi_device_auto takes
  # about 150 s there against the 180 s default, so an ordinary slow run times out while
  # still making progress.
  set(DONKEY_UI_SCRIPT_TIMEOUT 180)
  if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
    set(DONKEY_UI_SCRIPT_TIMEOUT 600)
  endif()
  function(donkey_ui_script name)
    # FILE opens a file other than the debuggee (a fixture under tests/fixtures).
    # PROJECT opens a project database instead (the script then drives its type store, G05-T4).
    cmake_parse_arguments(ARG "" "CONFIG;RENDERER;FILE;PROJECT" "" ${ARGN})
    if(NOT ARG_CONFIG)
      set(ARG_CONFIG ${name})
    endif()
    if(NOT ARG_RENDERER)
      set(ARG_RENDERER software)
    endif()
    if(ARG_PROJECT)
      set(ARG_OPEN --project ${ARG_PROJECT})
    elseif(ARG_FILE)
      set(ARG_OPEN ${ARG_FILE})
    else()
      set(ARG_OPEN $<TARGET_FILE:donkey_test_debuggee>)
    endif()
    add_test(NAME ui.script_${name}
             COMMAND donkey --renderer ${ARG_RENDERER}
                     --config-dir ${DONKEY_UI_CONFIG_DIR}/${ARG_CONFIG}
                     --ui-script ${CMAKE_CURRENT_SOURCE_DIR}/ui/${name}.donkeyui
                     --ui-report ${DONKEY_UI_REPORT_DIR}/${name}.json
                     ${ARG_OPEN})
    set_tests_properties(ui.script_${name} PROPERTIES
      TIMEOUT ${DONKEY_UI_SCRIPT_TIMEOUT} PASS_REGULAR_EXPRESSION "donkey ui-test: PASS"
      FAIL_REGULAR_EXPRESSION "donkey ui-test: FAIL")
  endfunction()
  donkey_ui_script(keyboard_ime)
  donkey_ui_script(edits)
  # The data script expects the x86-64 Linux debuggee's interpreter path at a fixed offset (0x318),
  # so it runs only where that debuggee is built. Other hosts build a different interpreter path or
  # no .interp at all.
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    donkey_ui_script(data)
  endif()
  donkey_ui_script(utf16 FILE ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/utf16/utf16)
  # Inline data/array/string/undefined rows in Disassembly (G12-T2), cross-platform fixture.
  donkey_ui_script(default_layout)
  donkey_ui_script(partial_notes FILE ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/calls/lea_stack_argument-x86_64)
  donkey_ui_script(data_inline FILE ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/strings/hello-x86_64)
  # The rename gesture (G12-T3) names main's parameter and a frame slot in the Decompiler.
  donkey_ui_script(rename)
  # The type gesture (G12-T3) types main's parameter and a frame slot from the palette.
  donkey_ui_script(localtype)
  # The Types panel (G05-T4) lists a project's type store and sets a type on a local. The
  # project is the debuggee with a header's types added by the CLI, as `project type add` does;
  # the panel reads exactly what a user's project holds.
  set(DONKEY_UI_TYPES_DB "${CMAKE_CURRENT_BINARY_DIR}/ui-project-types.db")
  add_test(NAME ui.types_reset
           COMMAND ${CMAKE_COMMAND} -E rm -f ${DONKEY_UI_TYPES_DB} ${DONKEY_UI_TYPES_DB}-shm
                   ${DONKEY_UI_TYPES_DB}-wal)
  add_test(NAME ui.types_save
           COMMAND donkey-cli project save ${DONKEY_UI_TYPES_DB}
                   $<TARGET_FILE:donkey_test_debuggee> --clear --json)
  set_tests_properties(ui.types_reset PROPERTIES FIXTURES_SETUP ui_types_db)
  set_tests_properties(ui.types_save PROPERTIES DEPENDS ui.types_reset FIXTURES_SETUP ui_types_db)
  add_test(NAME ui.types_add
           COMMAND donkey-cli project type add ${DONKEY_UI_TYPES_DB}
                   ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/types/ui-types.h)
  set_tests_properties(ui.types_add PROPERTIES DEPENDS ui.types_save FIXTURES_SETUP ui_types_db)
  donkey_ui_script(types PROJECT ${DONKEY_UI_TYPES_DB})
  set_tests_properties(ui.script_types PROPERTIES DEPENDS ui.types_add FIXTURES_REQUIRED
                                                  ui_types_db)
  # G05-T4: add/edit/remove types in the Types panel with located parse-error refusal and undo/redo,
  # using its own project database so it never collides with ui.script_types.
  set(DONKEY_UI_TYPES_EDIT_DB "${CMAKE_CURRENT_BINARY_DIR}/ui-project-types-edit.db")
  add_test(NAME ui.types_edit_reset
           COMMAND ${CMAKE_COMMAND} -E rm -f ${DONKEY_UI_TYPES_EDIT_DB}
                   ${DONKEY_UI_TYPES_EDIT_DB}-shm ${DONKEY_UI_TYPES_EDIT_DB}-wal)
  add_test(NAME ui.types_edit_save
           COMMAND donkey-cli project save ${DONKEY_UI_TYPES_EDIT_DB}
                   $<TARGET_FILE:donkey_test_debuggee> --clear --json)
  set_tests_properties(ui.types_edit_reset PROPERTIES FIXTURES_SETUP ui_types_edit_db)
  set_tests_properties(ui.types_edit_save PROPERTIES DEPENDS ui.types_edit_reset
                       FIXTURES_SETUP ui_types_edit_db)
  add_test(NAME ui.types_edit_add
           COMMAND donkey-cli project type add ${DONKEY_UI_TYPES_EDIT_DB}
                   ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/types/ui-types.h)
  set_tests_properties(ui.types_edit_add PROPERTIES DEPENDS ui.types_edit_save
                       FIXTURES_SETUP ui_types_edit_db)
  donkey_ui_script(types_edit PROJECT ${DONKEY_UI_TYPES_EDIT_DB})
  set_tests_properties(ui.script_types_edit PROPERTIES DEPENDS ui.types_edit_add
                       FIXTURES_REQUIRED ui_types_edit_db)
  # The emulation gesture (G27-T3) interprets the selected function's verified IR and
  # keeps the result as a comment. The script presets rdi, so it runs only on x86-64
  # hosts, whose debuggee it emulates there.
  if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    donkey_ui_script(emulate)
  endif()
  # The emulate-from-stop gesture (G27-T4b): with no target stopped the run
  # is refused with emulation.target_not_stopped, and where a native
  # debugger exists a real breakpoint stop is emulated from (its static PC
  # asserted, the target still stopped afterwards). Hosts without a native
  # debugger skip the stop half behind require_native_debugger.
  donkey_ui_script(emulate_stop)
  # G31-T2: the Script Console runner over the live session RPC. The fixture
  # is tiny-elf-x86_64, whose _start sits at the fixed 0x400100 the script
  # renames, decompiles and navigates within.
  donkey_ui_script(script_console FILE ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64)
  donkey_ui_script(command_palette)
  donkey_ui_script(sync)
  # The search and xref graph scripts assert the x86-64 Linux debuggee's fixed addresses and
  # instruction text (the .interp at 0x318, "sub rsp, 8" at 0x1004, and the call graph counts), so
  # they run only where that debuggee is built, as the data and strings scripts above do.
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    donkey_ui_script(search)
    donkey_ui_script(xref_graph)
  endif()
  # The Classes panel (G10-T4) lists the RTTI of the hierarchy fixture: the bases of each class
  # are the ones the fixture declares. The fixture exists only where the RTTI test builds it, and
  # only the ELF readers load Itanium RTTI, so PE and Mach-O hosts have nothing to list.
  if((CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
     AND TARGET donkey_test_hierarchy)
    donkey_ui_script(classes FILE $<TARGET_FILE:donkey_test_hierarchy>)
  endif()
  # readable_names and symbols assert the x86-64 Linux hierarchy fixture's addresses and loader
  # symbol counts (90, 7 and 3), which the other hosts' builds of the fixture do not share.
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$"
     AND TARGET donkey_test_hierarchy)
    donkey_ui_script(readable_names FILE $<TARGET_FILE:donkey_test_hierarchy>)
    donkey_ui_script(symbols FILE $<TARGET_FILE:donkey_test_hierarchy>)
  endif()
  # The strings script defines a string in the desktop app and expects the decompiled main to print it
  # as a literal (G12-T2). The fixture is the x86-64 Linux string fixture (non-PIE, fixed addresses).
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    donkey_ui_script(strings FILE ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/strings/hello-x86_64)
  endif()
  donkey_ui_script(gallery_keyboard)
  # The mouse sweeps the window on the demo program; Dear ImGui must report no conflicting IDs.
  donkey_ui_script(id_conflicts FILE $<TARGET_FILE:donkey_demo>)
  # Its time grows with the area of the panels it sweeps, one frame for each grid point.
  set_tests_properties(ui.script_id_conflicts PROPERTIES TIMEOUT 600)
  donkey_ui_script(virtualization)
  donkey_ui_script(display_dpi_device)
  # Device loss on the default (SDL_GPU where available) renderer too.
  add_test(NAME ui.script_display_dpi_device_auto
           COMMAND donkey --renderer auto --config-dir ${DONKEY_UI_CONFIG_DIR}/dpi-auto
                   --ui-script ${CMAKE_CURRENT_SOURCE_DIR}/ui/display_dpi_device.donkeyui
                   --ui-report ${DONKEY_UI_REPORT_DIR}/display_dpi_device_auto.json
                   $<TARGET_FILE:donkey_test_debuggee>)
  set_tests_properties(ui.script_display_dpi_device_auto PROPERTIES
    TIMEOUT ${DONKEY_UI_SCRIPT_TIMEOUT} PASS_REGULAR_EXPRESSION "donkey ui-test: PASS"
    FAIL_REGULAR_EXPRESSION "donkey ui-test: FAIL")
  # Documentation screenshots of the demo program (BMP; see docs/UI_TESTING.md).
  add_test(NAME ui.screenshots
           COMMAND ${CMAKE_COMMAND} -E env DONKEY_SCREENSHOT_DIR=${CMAKE_CURRENT_BINARY_DIR}/screenshots
                   $<TARGET_FILE:donkey> --renderer software
                   --config-dir ${DONKEY_UI_CONFIG_DIR}/screenshots
                   --ui-script ${CMAKE_CURRENT_SOURCE_DIR}/ui/screenshots.donkeyui
                   $<TARGET_FILE:donkey_demo>)
  file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/screenshots)
  # Always from the default layout, never one a previous run saved.
  add_test(NAME ui.screenshots_clean
           COMMAND ${CMAKE_COMMAND} -E rm -rf ${DONKEY_UI_CONFIG_DIR}/screenshots)
  set_tests_properties(ui.screenshots_clean PROPERTIES FIXTURES_SETUP ui_screenshots_clean)
  set_tests_properties(ui.screenshots PROPERTIES FIXTURES_REQUIRED ui_screenshots_clean

    TIMEOUT 180 PASS_REGULAR_EXPRESSION "donkey ui-test: PASS"
    FAIL_REGULAR_EXPRESSION "donkey ui-test: FAIL")

  # The responsiveness run starts 8 analysis threads; keep it alone.
  donkey_ui_script(responsiveness)
  set_tests_properties(ui.script_responsiveness PROPERTIES RUN_SERIAL TRUE)

  # Layout persistence: clean directory, save a changed layout, reopen.
  add_test(NAME ui.layout_clean
           COMMAND ${CMAKE_COMMAND} -E rm -rf ${DONKEY_UI_CONFIG_DIR}/layout)
  donkey_ui_script(layout_save CONFIG layout)
  donkey_ui_script(layout_restore CONFIG layout)
  set_tests_properties(ui.layout_clean PROPERTIES FIXTURES_SETUP ui_layout_clean)
  set_tests_properties(ui.script_layout_save PROPERTIES
    FIXTURES_REQUIRED ui_layout_clean FIXTURES_SETUP ui_layout_saved)
  set_tests_properties(ui.script_layout_restore PROPERTIES FIXTURES_REQUIRED ui_layout_saved)

  # Theme persistence (G17): clean directory, save a changed font scale from
  # the Theme window's path, reopen and reset it.
  add_test(NAME ui.theme_clean
           COMMAND ${CMAKE_COMMAND} -E rm -rf ${DONKEY_UI_CONFIG_DIR}/theme)
  donkey_ui_script(theme_save CONFIG theme)
  donkey_ui_script(theme_restore CONFIG theme)
  set_tests_properties(ui.theme_clean PROPERTIES FIXTURES_SETUP ui_theme_clean)
  set_tests_properties(ui.script_theme_save PROPERTIES
    FIXTURES_REQUIRED ui_theme_clean FIXTURES_SETUP ui_theme_saved)
  set_tests_properties(ui.script_theme_restore PROPERTIES FIXTURES_REQUIRED ui_theme_saved)
endif()

add_test(NAME cli.cfg_elf_json
         COMMAND donkey-cli cfg ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --json)
set_tests_properties(cli.cfg_elf_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"address\": \"0x400100\".*\"kind\": \"call\"")

# G21-T6-S2 review: two functions share the tail holding `call rax` at 0x1030 (hand-assembled
# x86-64 bytes, loaded raw at 0x1000). Filtering by the second function (0x1018, which loads
# a different constant before the shared tail) must still list the record, in JSON and text.
add_test(NAME cli.cfg_shared_tail_indirect_json
         COMMAND donkey-cli cfg ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/cfg/shared-tail.bin
                 --raw --arch x86_64 --base 0x1000 --function 0x1018 --json)
set_tests_properties(cli.cfg_shared_tail_indirect_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"indirect_calls\": \\[[^]]*\"site\": \"0x1030\"")
add_test(NAME cli.cfg_shared_tail_indirect_text
         COMMAND donkey-cli cfg ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/cfg/shared-tail.bin
                 --raw --arch x86_64 --base 0x1000 --function 0x1018)
set_tests_properties(cli.cfg_shared_tail_indirect_text PROPERTIES
  PASS_REGULAR_EXPRESSION "indirect 0x1030 ")

add_test(NAME cli.decompile_elf_json
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --json)
# _start contains a direct call, whose effects are not modelled, so it is Partial.
set_tests_properties(cli.decompile_elf_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"_start\".*\"status\": \"Partial\".*u64 _start")

add_test(NAME cli.decompile_elf_function_filter
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 --function 0x400100 --json)
set_tests_properties(cli.decompile_elf_function_filter PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"_start\".*\"pseudocode\"")

add_test(NAME cli.decompile_rejects_unknown_function
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 --function 0x1234)
set_tests_properties(cli.decompile_rejects_unknown_function PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli.decompile_macho_aarch64
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-macho-arm64 --json)
set_tests_properties(cli.decompile_macho_aarch64 PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"_main\".*\"pseudocode\":.*sp - 0x10")

# G21: a direct call to a same-image helper prints its inferred arguments and result. The fixture is
# tests/fixtures/calls/calls.c built with gcc -O0; caller_add passes its two arguments to add2.
add_test(NAME cli.decompile_prints_call_arguments
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/calls/calls-x86_64)
set_tests_properties(cli.decompile_prints_call_arguments PROPERTIES
  PASS_REGULAR_EXPRESSION
    "// caller_add\n[^\n]*\n[^\n]*\n[^\n]*\n.*rax = sub_[0-9a-f]+\\(\\(u32\\)rdi, \\(u32\\)rsi\\); /\\* arguments inferred from callee \\*/")

# G21-T6-S5: a proven indirect call keeps its indirect operand, prints the agreed arguments and the
# bounded target comment, records its targets in JSON, and the functions listing shows the site as
# resolved. The fixture is tests/fixtures/calls/indirect_dispatch-x86_64, laid out by
# make_indirect_dispatch.py (see PROVENANCE.md): the caller dispatches through a bounded table of
# target_a (0x1040) and target_b (0x1050), both function starts.
add_test(NAME cli.decompile_prints_an_indirect_call_with_proven_targets
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/calls/indirect_dispatch-x86_64
                 --function 0x1000)
set_tests_properties(cli.decompile_prints_an_indirect_call_with_proven_targets PROPERTIES
  PASS_REGULAR_EXPRESSION
    "\\(\\(void \\(\\*\\)\\(void\\)\\)rax\\)\\(\\(u32\\)rdi\\); /\\* 2 proven targets: target_a \\| target_b; signature agreed \\*/")

add_test(NAME cli.decompile_json_records_indirect_targets
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/calls/indirect_dispatch-x86_64
                 --function 0x1000 --json)
set_tests_properties(cli.decompile_json_records_indirect_targets PROPERTIES
  PASS_REGULAR_EXPRESSION
    "\"signature_inferred\": true, \"indirect_calls\": \\[\\{\"address\": \"0x1011\", \"targets\": \\[\"0x1040\", \"0x1050\"\\], \"signature_inferred\": true\\}\\]")

add_test(NAME cli.functions_json_shows_a_resolved_indirect_call
         COMMAND donkey-cli functions ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/calls/indirect_dispatch-x86_64
                 --json)
set_tests_properties(cli.functions_json_shows_a_resolved_indirect_call PROPERTIES
  PASS_REGULAR_EXPRESSION
    "\"indirect_calls\": \\[\\{\"site\": \"0x1011\", \"state\": \"agreed\", \"complete\": true, \"targets\": \\[\"0x1040\", \"0x1050\"\\]\\}\\]")

add_test(NAME cli.functions_shows_a_resolved_indirect_call
         COMMAND donkey-cli functions ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/calls/indirect_dispatch-x86_64)
set_tests_properties(cli.functions_shows_a_resolved_indirect_call PROPERTIES
  PASS_REGULAR_EXPRESSION
    "caller[^\n]*\n[^\n]*indirect call 0x1011 resolved: 0x1040 0x1050")

add_test(NAME cli.decompile_elf_i386
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-i386 --json)
set_tests_properties(cli.decompile_elf_i386 PROPERTIES
  PASS_REGULAR_EXPRESSION
    "\"name\": \"_start\".*\"status\": \"Partial\".*u32 _start\\(void\\).*esp = esp - 0x4")

# G10-T3: a virtual call through a proven vtable slot is named, and stays indirect. In the MSVC
# fixture (tests/fixtures/rtti/msvc/virtual_call.cpp) the constructor is inlined, so the vptr
# store and the call are in one function.
add_test(NAME cli.decompile_names_vtable_call
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/rtti/msvc/virtual_call.exe)
set_tests_properties(cli.decompile_names_vtable_call PROPERTIES
  PASS_REGULAR_EXPRESSION "vtable slot: Derived::vtable\\[1\\]")

# G21-T6-S1: the census entry of a call the RTTI pass named says it is a vtable slot (the call
# stays indirect, with no target).
add_test(NAME cli.decompile_json_lists_a_vtable_slot
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/rtti/msvc/virtual_call.exe
                 --json --no-pseudocode)
set_tests_properties(cli.decompile_json_lists_a_vtable_slot PROPERTIES
  PASS_REGULAR_EXPRESSION "\"unresolved_calls\": \\[\\{\"address\": \"0x140001082\", \"kind\": \"indirect\", \"class\": \"vtable_slot\"\\}\\]")

# The naming pass is modelled for x86-64 and AArch64 only: x86-32 RTTI is read, but no call is named.
add_test(NAME cli.decompile_no_vtable_names_on_x86
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/rtti/msvc/hierarchy_x86.exe)
set_tests_properties(cli.decompile_no_vtable_names_on_x86 PROPERTIES
  FAIL_REGULAR_EXPRESSION "vtable slot")

# G-audit Goal 2: a whole-binary decompile states its cap. tiny-elf-x86_64 has two functions.
add_test(NAME cli.decompile_truncation_json
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 --json --max-functions 1)
set_tests_properties(cli.decompile_truncation_json PROPERTIES
  PASS_REGULAR_EXPRESSION
    "\"total_functions\": 2,.*\"shown_functions\": 1,.*\"truncated\": true")

add_test(NAME cli.decompile_truncation_text
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 --max-functions 1)
set_tests_properties(cli.decompile_truncation_text PROPERTIES
  PASS_REGULAR_EXPRESSION "truncated: showing 1 of 2 functions. raise the limit with --max-functions N")

add_test(NAME cli.decompile_no_truncation_at_the_limit
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 --json --max-functions 2)
set_tests_properties(cli.decompile_no_truncation_at_the_limit PROPERTIES
  PASS_REGULAR_EXPRESSION
    "\"total_functions\": 2,.*\"shown_functions\": 2,.*\"truncated\": false")

add_test(NAME cli.decompile_rejects_zero_max_functions
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 --max-functions 0)
set_tests_properties(cli.decompile_rejects_zero_max_functions PROPERTIES WILL_FAIL TRUE)

# G27-T1: CLI emulation of one function over the lifted IR. The tiny ELF's
# _start stops at its unmodelled call, so the run is a stopped outcome
# document (printed, exit status 1) with registers and steps read back.
add_test(NAME cli.emulate_tiny_elf_json
         COMMAND donkey-cli emulate ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 --function 0x400100 --json)
set_tests_properties(cli.emulate_tiny_elf_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"lift\": \"Partial\".*\"outcome\": \"stopped\".*\"code\": \"ir\\.eval_call\".*\"return_value\": null.*\"steps\":.*\"registers\": \\[")

add_test(NAME cli.emulate_unknown_function
         COMMAND donkey-cli emulate ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 --function 0x1234 --json)
set_tests_properties(cli.emulate_unknown_function PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli.emulate_step_limit_json
         COMMAND donkey-cli emulate ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 --function 0x400100 --max-steps 1 --json)
set_tests_properties(cli.emulate_step_limit_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"outcome\": \"stopped\".*\"code\": \"ir\\.eval_step_limit\".*\"steps\": 1, \"max_steps\": 1")

# caller_add (0x1141 in the calls fixture) returns add2(40, 2) + 1 = 43
# through a resolved direct call, with the arguments placed by ABI.
add_test(NAME cli.emulate_returns_value_json
         COMMAND donkey-cli emulate ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/calls/calls-x86_64
                 --function 0x1141 --arg 40 --arg 2 --json)
set_tests_properties(cli.emulate_returns_value_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"lift\": \"Complete\".*\"outcome\": \"returned\".*\"stop\": null.*\"return_value\": \"0x2b\"")

# A preset of r8d writes four bytes: the stored value is zero-extended, so
# 0x100000005 lands in r8 as 5.
add_test(NAME cli.emulate_preset_width_four
         COMMAND donkey-cli emulate ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/calls/calls-x86_64
                 --function 0x1141 --arg 40 --arg 2 --register r8d=4294967301 --json)
set_tests_properties(cli.emulate_preset_width_four PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"r8\", \"value\": \"0x5\"")

add_test(NAME cli.emulate_rejects_unknown_register
         COMMAND donkey-cli emulate ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/calls/calls-x86_64
                 --function 0x1141 --register bogus=1 --json)
set_tests_properties(cli.emulate_rejects_unknown_register PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli.emulate_map_overlap_rejected
         COMMAND donkey-cli emulate ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 --function 0x400100 --map 0x400100=aa --json)
set_tests_properties(cli.emulate_map_overlap_rejected PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli.emulate_help
         COMMAND donkey-cli --help)
set_tests_properties(cli.emulate_help PROPERTIES
  PASS_REGULAR_EXPRESSION "donkey-cli emulate <binary> --function")

# G27-T2: --writable-image stores land in the emulation copy of the raw
# fixture (`writable-store`), are reported, and leave the file byte-identical
# (the check script hashes it before and after). Without the flag the same
# store stops with ir.eval_memory, the read-only oracle default.
add_test(NAME cli.emulate_writable_image_json
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DFIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/emulation/writable-store-x86_64.raw
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/check_emulate_writable.cmake)
set_tests_properties(cli.emulate_writable_image_json PROPERTIES TIMEOUT 300)

add_test(NAME cli.emulate_readonly_image_stops
         COMMAND donkey-cli emulate ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/emulation/writable-store-x86_64.raw
                 --raw --arch x86_64 --base 0x1000 --entry 0x1000 --function 0x1000 --json)
set_tests_properties(cli.emulate_readonly_image_stops PROPERTIES
  PASS_REGULAR_EXPRESSION "\"outcome\": \"stopped\".*\"code\": \"ir\\.eval_memory\".*\"writable_image\": false")

# G27-T2: --import-return answers the two unresolved imports of consumer_fn
# (0x1650 in the link fixture): 40 + 2 = 42, with the heap echoed in inputs.
add_test(NAME cli.emulate_import_return_json
         COMMAND donkey-cli emulate ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libconsumer.so
                 --function 0x1650 --arg 5 --import-return provided_fn=40
                 --import-return missing_fn=2 --heap-size 4096 --json)
set_tests_properties(cli.emulate_import_return_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"outcome\": \"returned\".*\"return_value\": \"0x2a\".*\"heap_size\": 4096.*\"import_returns\": \\[\"provided_fn=0x28\", \"missing_fn=0x2\"\\]")

add_test(NAME cli.emulate_import_return_unknown_rejected
         COMMAND donkey-cli emulate ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libconsumer.so
                 --function 0x1650 --import-return no_such_import=1 --json)
set_tests_properties(cli.emulate_import_return_unknown_rejected PROPERTIES WILL_FAIL TRUE)

# ---------------------------------------------------------------------------
# Project persistence CLI.
# ---------------------------------------------------------------------------

set(DONKEY_CLI_PROJECT_DB "${CMAKE_CURRENT_BINARY_DIR}/cli-project-save.db")

add_test(NAME cli.project_save_elf_json
         COMMAND donkey-cli project save ${DONKEY_CLI_PROJECT_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --json)
set_tests_properties(cli.project_save_elf_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"schema\": 10.*\"integrity\": true.*\"sha256\"")

add_test(NAME cli.project_info_elf_json
         COMMAND donkey-cli project info ${DONKEY_CLI_PROJECT_DB} --json)
set_tests_properties(cli.project_info_elf_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"project_schema\": 10.*\"integrity\": true.*\"format\": \"ELF\""
  DEPENDS cli.project_save_elf_json)

if(DONKEY_BUILD_UI AND DONKEY_UI_SMOKE_TEST)
  add_test(NAME ui.smoke_loads_project
           COMMAND donkey --project ${DONKEY_CLI_PROJECT_DB} --exit-after-frames 20
                   --config-dir ${CMAKE_CURRENT_BINARY_DIR}/ui-config/smoke)
  set_tests_properties(ui.smoke_loads_project PROPERTIES
    TIMEOUT 120
    DEPENDS cli.project_save_elf_json)
endif()

# User-defined strings as literals (G12-T2): the string the fixture passes to puts is defined in a
# project, and the decompiled main prints it. Without the project the address is printed.
add_test(NAME cli.decompile_without_a_string_prints_the_address
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/strings/hello-x86_64
                 --function 0x401130)
set_tests_properties(cli.decompile_without_a_string_prints_the_address PROPERTIES
  PASS_REGULAR_EXPRESSION "rdi = 0x402004.")
set(DONKEY_CLI_STRING_DB "${CMAKE_CURRENT_BINARY_DIR}/cli-project-string.db")
add_test(NAME cli.project_string_reset
         COMMAND ${CMAKE_COMMAND} -E rm -f ${DONKEY_CLI_STRING_DB}
                 ${DONKEY_CLI_STRING_DB}-shm ${DONKEY_CLI_STRING_DB}-wal)
add_test(NAME cli.project_string_save
         COMMAND donkey-cli project save ${DONKEY_CLI_STRING_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/strings/hello-x86_64 --json)
set_tests_properties(cli.project_string_save PROPERTIES DEPENDS cli.project_string_reset)
add_test(NAME cli.project_string_define
         COMMAND donkey-cli project string ${DONKEY_CLI_STRING_DB} 1 0x402004 --json)
set_tests_properties(cli.project_string_define PROPERTIES
  PASS_REGULAR_EXPRESSION "\\\"text\\\": \\\"string:14\\\""
  DEPENDS cli.project_string_save)
add_test(NAME cli.project_string_decompile_prints_the_literal
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/strings/hello-x86_64
                 --project ${DONKEY_CLI_STRING_DB} --function 0x401130)
set_tests_properties(cli.project_string_decompile_prints_the_literal PROPERTIES
  PASS_REGULAR_EXPRESSION "rdi = \\(u64\\)\\(\"hello, donkey\"\\)."
  DEPENDS cli.project_string_define)
add_test(NAME cli.project_string_refuses_an_unmapped_address
         COMMAND donkey-cli project string ${DONKEY_CLI_STRING_DB} 1 0x9999999)
set_tests_properties(cli.project_string_refuses_an_unmapped_address PROPERTIES WILL_FAIL TRUE)

# Several images in one project (G15-T2): the images are linked in the order they were saved,
# so the executable is saved first and the provider last.
set(DONKEY_CLI_LINK_DB "${CMAKE_CURRENT_BINARY_DIR}/cli-project-link.db")
add_test(NAME cli.project_link_reset
         COMMAND ${CMAKE_COMMAND} -E rm -f ${DONKEY_CLI_LINK_DB}
                 ${DONKEY_CLI_LINK_DB}-shm ${DONKEY_CLI_LINK_DB}-wal)
add_test(NAME cli.project_link_save_executable
         COMMAND donkey-cli project save ${DONKEY_CLI_LINK_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libconsumer.so --json)
set_tests_properties(cli.project_link_save_executable PROPERTIES DEPENDS cli.project_link_reset)
add_test(NAME cli.project_link_save_other
         COMMAND donkey-cli project save ${DONKEY_CLI_LINK_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libother.so.1 --json)
set_tests_properties(cli.project_link_save_other PROPERTIES DEPENDS cli.project_link_save_executable)
add_test(NAME cli.project_link_save_provider
         COMMAND donkey-cli project save ${DONKEY_CLI_LINK_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libprovider.so.1 --json)
set_tests_properties(cli.project_link_save_provider PROPERTIES DEPENDS cli.project_link_save_other)
add_test(NAME cli.project_link_reports_calls
         COMMAND donkey-cli project link ${DONKEY_CLI_LINK_DB} --json)
set_tests_properties(cli.project_link_reports_calls PROPERTIES
  PASS_REGULAR_EXPRESSION "\"partial\": false.*\"name\": \"provided_fn\", \"provider\": \".*libprovider.so.1\", \"to\": \"0x15f0\".*\"name\": \"missing_fn\", \"provider\": null, \"to\": null"
  DEPENDS cli.project_link_save_provider)

add_test(NAME cli.project_link_refusals
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -DFIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/project_link_refusals.cmake)

# PE images in one project (G15-T2): the consumer imports provided_fn from provider.dll, and
# other.dll (saved before provider.dll) exports the same name. The PE import descriptor's DLL name
# decides the provider, and the call through the IAT is bound to its export.
set(DONKEY_CLI_LINK_PE_DB "${CMAKE_CURRENT_BINARY_DIR}/cli-project-link-pe.db")
add_test(NAME cli.project_link_pe_reset
         COMMAND ${CMAKE_COMMAND} -E rm -f ${DONKEY_CLI_LINK_PE_DB}
                 ${DONKEY_CLI_LINK_PE_DB}-shm ${DONKEY_CLI_LINK_PE_DB}-wal)
add_test(NAME cli.project_link_pe_save_executable
         COMMAND donkey-cli project save ${DONKEY_CLI_LINK_PE_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/pe/consumer.exe --json)
set_tests_properties(cli.project_link_pe_save_executable PROPERTIES DEPENDS cli.project_link_pe_reset)
add_test(NAME cli.project_link_pe_save_other
         COMMAND donkey-cli project save ${DONKEY_CLI_LINK_PE_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/pe/other.dll --json)
set_tests_properties(cli.project_link_pe_save_other PROPERTIES
  DEPENDS cli.project_link_pe_save_executable)
add_test(NAME cli.project_link_pe_save_provider
         COMMAND donkey-cli project save ${DONKEY_CLI_LINK_PE_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/pe/provider.dll --json)
set_tests_properties(cli.project_link_pe_save_provider PROPERTIES
  DEPENDS cli.project_link_pe_save_other)
add_test(NAME cli.project_link_pe_reports_calls
         COMMAND donkey-cli project link ${DONKEY_CLI_LINK_PE_DB} --json)
set_tests_properties(cli.project_link_pe_reports_calls PROPERTIES
  # partial is the analyses' completeness, not the binding's: consumer.exe's CRT code has SEH
  # protected regions, which G23-T5 reports as analysis.exception_handling_not_modelled, so the
  # link report is partial even though the IAT call binds.
  PASS_REGULAR_EXPRESSION "\"partial\": true.*\"kind\": \"call\", \"stub\": \"0x[0-9a-f]+\", \"name\": \"provided_fn\", \"provider\": \"[^\"]*provider.dll\", \"to\": \"0x[0-9a-f]+\""
  DEPENDS cli.project_link_pe_save_provider)


add_test(NAME cli.decompile_stack_argument_caller_passes_it
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/calls/stack_argument-x86_64)
set_tests_properties(cli.decompile_stack_argument_caller_passes_it PROPERTIES
  PASS_REGULAR_EXPRESSION "rax = seven\\(rdi, rsi, rdx, rcx, r8, r9, \\*\\(u64 \\*\\)\\(rsp\\)\\); /\\* arguments inferred from callee \\*/")

add_test(NAME cli.decompile_lea_stack_argument_caller_is_partial
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/calls/lea_stack_argument-x86_64)
set_tests_properties(cli.decompile_lea_stack_argument_caller_is_partial PROPERTIES
  PASS_REGULAR_EXPRESSION "// caller  \\[partial\\]\n// note: x86-64 subset[^\n]*\n[^\n]*caller\\(.*outgoing call arguments")

# G23-T4: a function with an Itanium LSDA protected range is Partial, its note marks the range,
# and each call in it prints the landing pad it may unwind to. The fixture is a C++ AArch64 ELF
# build (GCC 13.3, -O0) with a destructor cleanup region in use_hierarchy.
add_test(NAME cli.decompile_marks_the_landing_pad
         COMMAND donkey-cli decompile
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/rtti/hierarchy-aarch64-nopie
                 --function 0x400a84)
set_tests_properties(cli.decompile_marks_the_landing_pad PROPERTIES
  PASS_REGULAR_EXPRESSION
    "// _Z13use_hierarchyi  \\[partial\\].*exception handling is not modelled: protected range 0x400b30\\.\\.0x400b50 may unwind to landing pad 0x400b90.*may throw: landing pad 0x400b90")

add_test(NAME cli.project_info_rejects_non_database
         COMMAND donkey-cli project info
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64)
set_tests_properties(cli.project_info_rejects_non_database PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli.project_info_rejects_missing
         COMMAND donkey-cli project info ${CMAKE_CURRENT_BINARY_DIR}/does-not-exist.db)
set_tests_properties(cli.project_info_rejects_missing PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli.project_rejects_unknown_subcommand COMMAND donkey-cli project nope)

set_tests_properties(cli.project_rejects_unknown_subcommand PROPERTIES WILL_FAIL TRUE)

# ---------------------------------------------------------------------------
# Persisted annotations (schema v3).
# ---------------------------------------------------------------------------

set(DONKEY_CLI_ANN_DB "${CMAKE_CURRENT_BINARY_DIR}/cli-project-annotations.db")

# C types in a project (G05-T4): add a header, list the types, apply one to an address.
set(DONKEY_CLI_TYPES_DB "${CMAKE_CURRENT_BINARY_DIR}/cli-project-types.db")
# --clear does not empty the type table, so the database is removed first: a second
# run of the suite must start from the same state as the first.
add_test(NAME cli.project_type_reset
         COMMAND ${CMAKE_COMMAND} -E rm -f ${DONKEY_CLI_TYPES_DB}
                 ${DONKEY_CLI_TYPES_DB}-shm ${DONKEY_CLI_TYPES_DB}-wal)
add_test(NAME cli.project_type_save
         COMMAND donkey-cli project save ${DONKEY_CLI_TYPES_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --clear --json)
set_tests_properties(cli.project_type_save PROPERTIES
  PASS_REGULAR_EXPRESSION "\"schema\": 10.*\"integrity\": true"
  DEPENDS cli.project_type_reset)

add_test(NAME cli.project_type_add
         COMMAND donkey-cli project type add ${DONKEY_CLI_TYPES_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/types/cli-types.h)
set_tests_properties(cli.project_type_add PROPERTIES
  PASS_REGULAR_EXPRESSION "Added [1-9][0-9]* types from"
  DEPENDS cli.project_type_save)

add_test(NAME cli.project_type_list_json
         COMMAND donkey-cli project type list ${DONKEY_CLI_TYPES_DB} --json)
set_tests_properties(cli.project_type_list_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"kind\": \"struct\".*\"name\": \"point\".*\"size\": 8.*\"kind\": \"function\".*\"name\": \"point_sum\""
  DEPENDS cli.project_type_add)

add_test(NAME cli.project_type_apply_data
         COMMAND donkey-cli project type apply ${DONKEY_CLI_TYPES_DB} 1 0x400100 point)
set_tests_properties(cli.project_type_apply_data PROPERTIES
  PASS_REGULAR_EXPRESSION "Applied point to 0x400100 in image 1"
  DEPENDS cli.project_type_add)

add_test(NAME cli.project_type_apply_prototype
         COMMAND donkey-cli project type apply ${DONKEY_CLI_TYPES_DB} 1 0x400200 point_sum --json)
set_tests_properties(cli.project_type_apply_prototype PROPERTIES
  PASS_REGULAR_EXPRESSION "\"applied_as\": \"prototype\""
  DEPENDS cli.project_type_apply_data)

# A type library loaded into the project (G22-T3): its types join the table once, and the
# project lists it. point and point_sum are the project's own names, not the library's.
add_test(NAME cli.project_type_library_add
         COMMAND donkey-cli project type library add ${DONKEY_CLI_TYPES_DB}
                 ${PROJECT_SOURCE_DIR}/typelibs/musl-1.2.4-x86_64-linux.dtl --json)
set_tests_properties(cli.project_type_library_add PROPERTIES
  PASS_REGULAR_EXPRESSION "\"library\": \"musl-libc\".*\"added_types\": [1-9][0-9]*"
  DEPENDS cli.project_type_apply_prototype)
add_test(NAME cli.project_type_library_add_again
         COMMAND donkey-cli project type library add ${DONKEY_CLI_TYPES_DB}
                 ${PROJECT_SOURCE_DIR}/typelibs/musl-1.2.4-x86_64-linux.dtl)
set_tests_properties(cli.project_type_library_add_again PROPERTIES
  PASS_REGULAR_EXPRESSION "project.type_library_loaded"
  DEPENDS cli.project_type_library_add)
add_test(NAME cli.project_type_library_list
         COMMAND donkey-cli project type library list ${DONKEY_CLI_TYPES_DB} --json)
set_tests_properties(cli.project_type_library_list PROPERTIES
  PASS_REGULAR_EXPRESSION "\"libraries\": \\[.*\"library_version\": \"1.2.4\""
  DEPENDS cli.project_type_library_add)
add_test(NAME cli.project_type_list_shows_library_types
         COMMAND donkey-cli project type list ${DONKEY_CLI_TYPES_DB} --json)
set_tests_properties(cli.project_type_list_shows_library_types PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"puts\", \"size\": 0, \"provenance\": \"library\""
  DEPENDS cli.project_type_library_add)

add_test(NAME cli.project_type_rejects_bad_header
         COMMAND donkey-cli project type add ${DONKEY_CLI_TYPES_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/types/cli-types-bad.h)
set_tests_properties(cli.project_type_rejects_bad_header PROPERTIES WILL_FAIL TRUE
  DEPENDS cli.project_type_add)

add_test(NAME cli.project_annotation_save
         COMMAND donkey-cli project save ${DONKEY_CLI_ANN_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --json)
set_tests_properties(cli.project_annotation_save PROPERTIES
  PASS_REGULAR_EXPRESSION "\"schema\": 10.*\"image_id\": 1")

add_test(NAME cli.project_rename
         COMMAND donkey-cli project rename ${DONKEY_CLI_ANN_DB} 1 0x400100 entry_point)
set_tests_properties(cli.project_rename PROPERTIES DEPENDS cli.project_annotation_save)

add_test(NAME cli.project_comment
         COMMAND donkey-cli project comment ${DONKEY_CLI_ANN_DB} 1 0x400104 "calls the helper")
set_tests_properties(cli.project_comment PROPERTIES DEPENDS cli.project_annotation_save)

add_test(NAME cli.project_bookmark
         COMMAND donkey-cli project bookmark ${DONKEY_CLI_ANN_DB} 1 0x400100 "important")
set_tests_properties(cli.project_bookmark PROPERTIES DEPENDS cli.project_annotation_save)

add_test(NAME cli.project_annotations_json
         COMMAND donkey-cli project annotations ${DONKEY_CLI_ANN_DB} 1 --json)
set_tests_properties(cli.project_annotations_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"kind\": \"bookmark\".*\"address\": \"0x400100\".*\"kind\": \"rename\".*\"text\": \"entry_point\".*\"kind\": \"comment\""
  DEPENDS "cli.project_rename;cli.project_comment;cli.project_bookmark")

add_test(NAME cli.project_annotation_clear
         COMMAND donkey-cli project rename ${DONKEY_CLI_ANN_DB} 1 0x400100 --clear)
set_tests_properties(cli.project_annotation_clear PROPERTIES
  DEPENDS "cli.project_rename;cli.project_comment;cli.project_bookmark;cli.project_annotations_json")

add_test(NAME cli.project_annotations_after_clear
         COMMAND donkey-cli project annotations ${DONKEY_CLI_ANN_DB} 1 --json)
set_tests_properties(cli.project_annotations_after_clear PROPERTIES
  PASS_REGULAR_EXPRESSION "\"kind\": \"comment\""
  FAIL_REGULAR_EXPRESSION "entry_point"
  DEPENDS cli.project_annotation_clear)

add_test(NAME cli.project_annotation_missing_image
         COMMAND donkey-cli project rename ${DONKEY_CLI_ANN_DB} 99 0x400100 nope)
set_tests_properties(cli.project_annotation_missing_image PROPERTIES
  WILL_FAIL TRUE DEPENDS cli.project_annotation_save)

add_test(NAME cli.project_annotations_reject_bad_id
         COMMAND donkey-cli project annotations ${DONKEY_CLI_ANN_DB} not-a-number)
set_tests_properties(cli.project_annotations_reject_bad_id PROPERTIES WILL_FAIL TRUE)

# ---------------------------------------------------------------------------
# Project backup and restore.
# ---------------------------------------------------------------------------

set(DONKEY_CLI_BACKUP_DB "${CMAKE_CURRENT_BINARY_DIR}/cli-project-backup.db")

add_test(NAME cli.project_backup_save
         COMMAND donkey-cli project save ${DONKEY_CLI_ANN_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --json)
set_tests_properties(cli.project_backup_save PROPERTIES
  PASS_REGULAR_EXPRESSION "\"schema\": 10"
  DEPENDS cli.project_annotations_after_clear)

add_test(NAME cli.project_backup_json
         COMMAND donkey-cli project backup ${DONKEY_CLI_ANN_DB} ${DONKEY_CLI_BACKUP_DB} --force
                 --json)
set_tests_properties(cli.project_backup_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"backup\":.*\"project_schema\": 10.*\"integrity\": true"
  DEPENDS cli.project_backup_save)

add_test(NAME cli.project_backup_refuses_overwrite
         COMMAND donkey-cli project backup ${DONKEY_CLI_ANN_DB} ${DONKEY_CLI_BACKUP_DB})
set_tests_properties(cli.project_backup_refuses_overwrite PROPERTIES
  WILL_FAIL TRUE DEPENDS cli.project_backup_json)

add_test(NAME cli.project_backup_force
         COMMAND donkey-cli project backup ${DONKEY_CLI_ANN_DB} ${DONKEY_CLI_BACKUP_DB} --force --json)
set_tests_properties(cli.project_backup_force PROPERTIES
  PASS_REGULAR_EXPRESSION "\"integrity\": true"
  DEPENDS cli.project_backup_json)

add_test(NAME cli.project_restore_json
         COMMAND donkey-cli project restore ${DONKEY_CLI_BACKUP_DB} ${DONKEY_CLI_BACKUP_DB} --json)
set_tests_properties(cli.project_restore_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"project_schema\": 10.*\"integrity\": true.*\"images\": 1"
  DEPENDS cli.project_backup_force)

add_test(NAME cli.project_restore_rejects_non_database
         COMMAND donkey-cli project restore ${DONKEY_CLI_BACKUP_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64)
set_tests_properties(cli.project_restore_rejects_non_database PROPERTIES
  WILL_FAIL TRUE DEPENDS cli.project_restore_json)

# ---------------------------------------------------------------------------
# Debugger CLI
# ---------------------------------------------------------------------------

add_test(NAME cli.debug_launch_mock_json
         COMMAND donkey-cli debug launch ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --mock --json)
set_tests_properties(cli.debug_launch_mock_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"state\": \"Stopped\".*\"stop_reason\": \"Entrypoint\".*\"frames\":")

# G27-T4a: --emulate-at-stop against the mock adapter, whose entry stop
# (static PC 0x100001000) is the debug-stop fixture's entry statement:
# rax = [rsp] + rdi over the mock's registers and stack bytes returns
# 0x0706050403020100, exactly as a direct `emulate` of the same inputs.
add_test(NAME cli.debug_launch_emulate_mock_json
         COMMAND donkey-cli debug launch
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/emulation/debug-stop-x86_64.elf
                 --mock --emulate-at-stop --json)
set_tests_properties(cli.debug_launch_emulate_mock_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"adapter\": \"mock\".*\"emulation\": \\{.*\"outcome\": \"returned\".*\"return_value\": \"0x706050403020100\".*\"exit_code\": null")

# A malformed condition is refused before the target is started.
add_test(NAME cli.debug_break_if_rejects_a_malformed_condition
         COMMAND donkey-cli debug launch ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 --mock --break-if _start "rax ==")
set_tests_properties(cli.debug_break_if_rejects_a_malformed_condition PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli.debug_launch_human
         COMMAND donkey-cli debug launch ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64 --mock)
set_tests_properties(cli.debug_launch_human PROPERTIES
  PASS_REGULAR_EXPRESSION "Debugger .mock adapter.: stopped at Entrypoint.*Call stack:")

# Real native debugging through the CLI where the host has a backend. Windows x64 and Windows on
# Arm both have one (native_windows.cpp, G14-T4); the old x64-only exclusion predates that backend.
if((CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|aarch64|arm64")
   OR (WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 8)
   OR (APPLE AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|aarch64|arm64"))
  # The fixture's default loop calls donkey_debuggee_tick three times on the main thread, so this
  # covers the main-thread path on every host (the worker-thread gap is covered by
  # NativeDebug.BreakpointInACreatedThreadStopsTheProcessOnThatThread, which skips on macOS).
  add_test(NAME cli.debug_native_run_json
           COMMAND donkey-cli debug launch $<TARGET_FILE:donkey_test_debuggee>
                   --break donkey_debuggee_tick --run --json)
  set_tests_properties(cli.debug_native_run_json PROPERTIES
    PASS_REGULAR_EXPRESSION "\"adapter\": \"native\".*\"stop_reason\": \"Entrypoint\".*\"stops\": \\[.*\"Breakpoint\".*donkey_debuggee_tick.*\"Breakpoint\".*\"Breakpoint\".*\"exit_code\": 42")
  # G27-T4a on a real target: the first stop at a statement boundary (the
  # entry stop) is emulated from its live registers and stack -- refused
  # with emulation.address_space under ASLR, as M6 requires -- and the
  # target still runs through its breakpoints to its own exit code.
  add_test(NAME cli.debug_native_emulate_at_stop_json
           COMMAND donkey-cli debug launch $<TARGET_FILE:donkey_test_debuggee>
                   --break donkey_debuggee_tick --run --json --emulate-at-stop)
  set_tests_properties(cli.debug_native_emulate_at_stop_json PROPERTIES
    PASS_REGULAR_EXPRESSION "\"emulation\": \\{.*\"function\": \\{.*(\"code\": \"emulation\\.address_space\"|\"outcome\": \"(returned|stopped)\").*\"exit_code\": 42"
    FAIL_REGULAR_EXPRESSION "\"outcome\": \"no_boundary_stop\"")
  # Hardware watchpoints from the command line (G14-T5): the debuggee writes its counter once per
  # tick, so the watch stops three times, then the program exits with its own code.
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
    add_test(NAME cli.debug_native_watch_json
             COMMAND donkey-cli debug launch $<TARGET_FILE:donkey_test_debuggee>
                     --watch donkey_debuggee_counter --run --json)
    set_tests_properties(cli.debug_native_watch_json PROPERTIES
      PASS_REGULAR_EXPRESSION "\"stops\": \\[.*\"Watchpoint\".*\"Watchpoint\".*\"Watchpoint\".*\"exit_code\": 42")
    # A conditional watch (G14-T5): the counter is written with 1, 2 and 3, and the condition stops
    # the target only where it equals 2. Exactly one watch stop, then the program exits with 42.
    add_test(NAME cli.debug_native_watch_if_json
             COMMAND donkey-cli debug launch $<TARGET_FILE:donkey_test_debuggee>
                     --watch-if donkey_debuggee_counter "*donkey_debuggee_counter == 2" --run --json)
    set_tests_properties(cli.debug_native_watch_if_json PROPERTIES
      PASS_REGULAR_EXPRESSION "\"stops\": \\[.*\"Watchpoint\".*\"exit_code\": 42"
      FAIL_REGULAR_EXPRESSION "\"Watchpoint\".*\"Watchpoint\"")
  endif()
  # The simulation adapter has no watchpoints, and the command says so rather than pretending.
  add_test(NAME cli.debug_mock_watch_is_unsupported
           COMMAND donkey-cli debug launch ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                   --mock --watch _start)
  set_tests_properties(cli.debug_mock_watch_is_unsupported PROPERTIES
    PASS_REGULAR_EXPRESSION "debug\\.watchpoints_unsupported")
  # Conditional breakpoints from the command line (G14-T5): the condition holds at the third call
  # only, so the program stops once there, and then runs to its own exit. Only the Linux adapter
  # implements conditions; the Windows adapter refuses them with debug.conditions_unsupported.
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_test(NAME cli.debug_native_condition_json
             COMMAND donkey-cli debug launch $<TARGET_FILE:donkey_test_debuggee>
                     --break-if donkey_debuggee_tick "*donkey_debuggee_counter == 2" --run --json)
    set_tests_properties(cli.debug_native_condition_json PROPERTIES
      PASS_REGULAR_EXPRESSION "\\\"stops\\\": \\[.*\\\"reason\\\": \\\"Breakpoint\\\".*\\\"function\\\": \\\"donkey_debuggee_tick\\\".*\\\"exit_code\\\": 42")
  endif()
  # The simulation adapter has no conditional breakpoints, and the command says so.
  add_test(NAME cli.debug_mock_condition_is_unsupported
           COMMAND donkey-cli debug launch ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                   --mock --break-if _start "rax == 0")
  set_tests_properties(cli.debug_mock_condition_is_unsupported PROPERTIES
    PASS_REGULAR_EXPRESSION "debug\\.conditions_unsupported")
else()
  # Only hosts with no native debugger backend reach this branch (see the condition above).
  # The unsupported-platform diagnostic is the contract there, so the test asserts it.
  add_test(NAME cli.debug_native_unsupported
           COMMAND donkey-cli debug launch $<TARGET_FILE:donkey_test_debuggee>)
  set_tests_properties(cli.debug_native_unsupported PROPERTIES
    PASS_REGULAR_EXPRESSION "debug\\.unsupported_platform")
endif()

add_test(NAME cli.debug_rejects_unknown_subcommand
         COMMAND donkey-cli debug invalid-cmd)
set_tests_properties(cli.debug_rejects_unknown_subcommand PROPERTIES WILL_FAIL TRUE)

add_test(NAME cli.debug_rejects_missing_file
         COMMAND donkey-cli debug launch)
set_tests_properties(cli.debug_rejects_missing_file PROPERTIES WILL_FAIL TRUE)

# ---------------------------------------------------------------------------
# Patch CLI
# ---------------------------------------------------------------------------

set(DONKEY_CLI_PATCH_OUT "${CMAKE_CURRENT_BINARY_DIR}/cli_test_patched_arm64")

add_test(NAME cli.patch_apply_json
         COMMAND donkey-cli patch apply ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-macho-arm64
                 --offset 0 --replacement deadbeef --output ${DONKEY_CLI_PATCH_OUT} --json)
set_tests_properties(cli.patch_apply_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"status\": \"ok\".*\"destination\": \".*cli_test_patched_arm64\".*\"bytes_written\":")

add_test(NAME cli.patch_refuses_overwrite_without_force
         COMMAND donkey-cli patch apply ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-macho-arm64
                 --offset 0 --replacement deadbeef --output ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-macho-arm64)
set_tests_properties(cli.patch_refuses_overwrite_without_force PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.patch_diff
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -DBINARY=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/patch_diff.cmake)
# #258 slice 1: `donkey-cli debug remote` usage and port validation.
add_test(NAME cli.debug_remote_usage_error
         COMMAND donkey-cli debug remote not-a-host-port)
set_tests_properties(cli.debug_remote_usage_error PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.debug_remote_bad_port
         COMMAND donkey-cli debug remote 127.0.0.1:99999)
set_tests_properties(cli.debug_remote_bad_port PROPERTIES WILL_FAIL TRUE)

# ---------------------------------------------------------------------------
# Plugin CLI
# ---------------------------------------------------------------------------

add_test(NAME cli.plugin_info_json
         COMMAND donkey-cli plugin info $<TARGET_FILE:test_plugin_valid> --json)
set_tests_properties(cli.plugin_info_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"id\": \"org.donkey.test.valid\".*\"abi_version\": \\{\"major\": 1, \"minor\": 0\\}")

add_test(NAME cli.plugin_run_isolated_json
         COMMAND donkey-cli plugin run $<TARGET_FILE:test_plugin_valid> --isolate --json)
set_tests_properties(cli.plugin_run_isolated_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"success\": true.*status.*ok")

add_test(NAME cli.plugin_info_catches_ctor_crash
         COMMAND donkey-cli plugin info $<TARGET_FILE:test_plugin_ctor_crash>)
set_tests_properties(cli.plugin_info_catches_ctor_crash PROPERTIES
  PASS_REGULAR_EXPRESSION "plugin\\.crashed")

add_test(NAME cli.plugin_run_isolated_catches_crash
         COMMAND donkey-cli plugin run $<TARGET_FILE:test_plugin_crash> --isolate --json)
set_tests_properties(cli.plugin_run_isolated_catches_crash PROPERTIES
  PASS_REGULAR_EXPRESSION "\"success\": false.*\"error_code\": \"plugin.crashed\"")

add_test(NAME cli.plugin_run_isolated_non_terminated
         COMMAND donkey-cli plugin run $<TARGET_FILE:test_plugin_non_terminated> --isolate --json)
set_tests_properties(cli.plugin_run_isolated_non_terminated PROPERTIES
  PASS_REGULAR_EXPRESSION "\"success\": true")

add_test(NAME cli.plugin_rejects_bad_abi
         COMMAND donkey-cli plugin info $<TARGET_FILE:test_plugin_bad_abi>)
set_tests_properties(cli.plugin_rejects_bad_abi PROPERTIES
  PASS_REGULAR_EXPRESSION "plugin\\.abi_version_mismatch")

if(WIN32)
  add_test(NAME cli.binary_isolated_fails_closed_on_windows
           COMMAND donkey-cli info $<TARGET_FILE:test_plugin_valid> --isolate --json)
  set_tests_properties(cli.binary_isolated_fails_closed_on_windows PROPERTIES
    PASS_REGULAR_EXPRESSION "binary\\.isolation_unavailable")
endif()

add_test(NAME cli.plugin_run_trusted_non_terminated
         COMMAND donkey-cli plugin run $<TARGET_FILE:test_plugin_non_terminated> --json)
set_tests_properties(cli.plugin_run_trusted_non_terminated PROPERTIES
  PASS_REGULAR_EXPRESSION "\"success\": true")

# Every CLI project test reads or writes the same database files; CTest must
# never run two of them at once (`ctest -j`).
# The desktop tests open windows and wait for a number of frames. Run beside another window, a
# covered window gets no frames on macOS and Windows (the compositor stops presenting it); run
# beside the heaviest tests (the 100 MiB mapped-file test, the decompiler corpus), a software
# renderer gets too little CPU to draw 20 frames in its timeout (seen on Linux under Xvfb and on
# Windows). So each desktop test runs alone.
get_property(_donkey_all_tests DIRECTORY PROPERTY TESTS)
foreach(_donkey_test IN LISTS _donkey_all_tests)
  if(_donkey_test MATCHES "^cli\\.project_")
    set_property(TEST ${_donkey_test} APPEND PROPERTY RESOURCE_LOCK donkey_cli_project_db)
  endif()
  if(_donkey_test MATCHES "^ui\\.")
    set_property(TEST ${_donkey_test} PROPERTY RUN_SERIAL TRUE)
  endif()
endforeach()

# Static archives (G15-T1): a real GNU ar archive lists the members that `ar t` lists.
add_test(NAME cli.archive_list_gnu
         COMMAND donkey-cli archive list ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/archives/libcheck.a --json)
set_tests_properties(cli.archive_list_gnu PROPERTIES
  PASS_REGULAR_EXPRESSION "\"partial\": false.*\"name\": \"a_function_with_a_rather_long_name.o\".*\"name\": \"other.o\"")

add_test(NAME cli.archive_rejects_a_non_archive
         COMMAND donkey-cli archive list ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/types/cli-types.h)
set_tests_properties(cli.archive_rejects_a_non_archive PROPERTIES WILL_FAIL TRUE)

# Dyld shared cache (G30-T2): the synthetic cache lists both images and its one
# subcache; one image opens by selector, and the cache without one is refused.
add_test(NAME cli.dyld_list
         COMMAND donkey-cli dyld list ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/dyld_cache/dyld_shared_cache)
set_tests_properties(cli.dyld_list PROPERTIES
  PASS_REGULAR_EXPRESSION "2 images, 2 mappings.*#1 0x100011000 0x12000 /usr/lib/libBeta\\.dylib")
add_test(NAME cli.dyld_list_json
         COMMAND donkey-cli dyld list ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/dyld_cache/dyld_shared_cache --json)
set_tests_properties(cli.dyld_list_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"slide_info_present\": true.*\"path\": \"/usr/lib/libBeta\\.dylib\".*\"extension\": \"\\.test\\.data\"")
add_test(NAME cli.dyld_image_info
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/dyld_cache/dyld_shared_cache --dyld-image "#1")
set_tests_properties(cli.dyld_image_info PROPERTIES
  PASS_REGULAR_EXPRESSION "_beta_func")
add_test(NAME cli.dyld_without_image_is_refused
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/dyld_cache/dyld_shared_cache)
set_tests_properties(cli.dyld_without_image_is_refused PROPERTIES WILL_FAIL TRUE)

# Firmware (G30-T3): the synthetic firmware places by the user memory map, the
# vector table supplies the entry, and the user-supplied SVD names registers.
add_test(NAME cli.firmware_memory_map_loads
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/firmware.bin
                 --memory-map ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/memory_map.txt)
set_tests_properties(cli.firmware_memory_map_loads PROPERTIES
  PASS_REGULAR_EXPRESSION "firmware \\(user memory map\\).*\nArch:.*\nBase:.*\nEntry:.*0x8001000")
add_test(NAME cli.firmware_fwmap_flag_loads
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/firmware.bin
                 --fwmap ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/memory_map.txt)
set_tests_properties(cli.firmware_fwmap_flag_loads PROPERTIES
  PASS_REGULAR_EXPRESSION "Entry:.*0x8001000")
add_test(NAME cli.svd_marks_register_symbols
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/firmware.bin
                 --memory-map ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/memory_map.txt
                 --svd ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/device.svd)
set_tests_properties(cli.svd_marks_register_symbols PROPERTIES
  PASS_REGULAR_EXPRESSION "object +DR +0x40011000 \\(DEMO_UART\\)")
add_test(NAME cli.svd_marks_register_symbols_json
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/firmware.bin
                 --memory-map ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/memory_map.txt
                 --svd ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/device.svd --json)
set_tests_properties(cli.svd_marks_register_symbols_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"kind\": \"object\", \"name\": \"DR\", \"demangled\": \"\", \"module\": \"DEMO_UART\", \"address\": \"0x40011000\"")
add_test(NAME cli.firmware_bad_memory_map_is_refused
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/firmware.bin
                 --memory-map ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/bad_memory_map.txt)
set_tests_properties(cli.firmware_bad_memory_map_is_refused PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli.svd_bad_file_is_refused
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/firmware.bin
                 --memory-map ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/memory_map.txt
                 --svd ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/firmware/memory_map.txt)
set_tests_properties(cli.svd_bad_file_is_refused PROPERTIES WILL_FAIL TRUE)
# Signature generation (G09-T2): the fixture archive gives five functions (four global, one static),
# with no skips and no partial reading.
add_test(NAME cli.sig_make_writes_a_set_from_an_archive
         COMMAND donkey-cli sig make ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sig/gen/libsigfuncs.a
                 --lib sigfuncs --version 1.0 --license MIT
                 --out ${CMAKE_CURRENT_BINARY_DIR}/sigfuncs.sig.json --json)
set_tests_properties(cli.sig_make_writes_a_set_from_an_archive PROPERTIES
  PASS_REGULAR_EXPRESSION "\"signatures\": 5,.*\"functions\": 5,.*\"skipped\": 0,.*\"partial\": false")
# An executable is not something to generate signatures from: the command exits with an error, and
# the unit tests check that the error is sig.not_relocatable.
add_test(NAME cli.sig_make_refuses_an_executable
         COMMAND donkey-cli sig make ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sig/gen/sig_static
                 --lib sigfuncs --version 1.0 --license MIT
                 --out ${CMAKE_CURRENT_BINARY_DIR}/refused.sig.json)
set_tests_properties(cli.sig_make_refuses_an_executable PROPERTIES WILL_FAIL TRUE)

# COFF (G09-T2): the MinGW-built archive gives five functions (four global, one static),
# with no skips and no partial reading.
add_test(NAME cli.sig_make_writes_a_set_from_a_coff_archive
         COMMAND donkey-cli sig make ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sig/gen_coff/libsigfuncs_coff.a
                 --lib sigfuncs --version 1.0 --license MIT
                 --out ${CMAKE_CURRENT_BINARY_DIR}/sigfuncs_coff.sig.json --json)
set_tests_properties(cli.sig_make_writes_a_set_from_a_coff_archive PROPERTIES
  PASS_REGULAR_EXPRESSION "\"signatures\": 5,.*\"functions\": 5,.*\"skipped\": 0,.*\"partial\": false")

# Signature matching (G09-T1): match the shipped musl 1.2.4 set against the stripped static fixture
# and check the counts against symbols.txt (34 named, 28 ambiguous, 5 unmatched, 0 wrong), plus
# refusals for wrong-architecture binaries and malformed, truncated, oversized or missing inputs.
add_test(NAME cli.sig_match_musl_json
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -DMUSL_BIN=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sig/musl/sig_musl
                 -DMUSL_SIG=${PROJECT_SOURCE_DIR}/signatures/musl-1.2.4.json
                 -DMUSL_SYMBOLS=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sig/musl/symbols.txt
                 -DMODE=musl
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/sig_match.cmake)
add_test(NAME cli.sig_match_refuses_wrong_arch
         COMMAND ${CMAKE_COMMAND}
                 "-DREFUSED_COMMAND=$<TARGET_FILE:donkey-cli>;sig;match;${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-macho-arm64;${PROJECT_SOURCE_DIR}/signatures/musl-1.2.4.json"
                 "-DEXPECT=sig\\.architecture"
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/expect_refusal.cmake)
add_test(NAME cli.sig_match_refuses_bad_inputs
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -DMUSL_BIN=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sig/musl/sig_musl
                 -DMUSL_SIG=${PROJECT_SOURCE_DIR}/signatures/musl-1.2.4.json
                 -DMUSL_SYMBOLS=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sig/musl/symbols.txt
                 -DMODE=refusals
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/sig_match.cmake)

# Several images (G15-T2): the consumer's import is bound to the library it needs, not to the
# first input that exports the name (libother.so.1 is listed before libprovider.so.1).
add_test(NAME cli.link_binds_imports_to_needed_libraries
         COMMAND donkey-cli link ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libconsumer.so
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libother.so.1
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libprovider.so.1 --json)
set_tests_properties(cli.link_binds_imports_to_needed_libraries PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"provided_fn\", \"provider\": \".*libprovider.so.1\", \"library\": \"libprovider.so.1\".*\"name\": \"missing_fn\", \"provider\": null, \"library\": \"\", \"address\": null")

# Calls through PLT stubs (G15-T2): the consumer's call to provided_fn is bound to the export the
# consumer needs, and its call to missing_fn is listed as unbound rather than dropped.
add_test(NAME cli.link_reports_calls_through_plt_stubs
         COMMAND donkey-cli link ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libconsumer.so
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libother.so.1
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libprovider.so.1 --json)
set_tests_properties(cli.link_reports_calls_through_plt_stubs PROPERTIES
  PASS_REGULAR_EXPRESSION "\"partial\": false.*\"name\": \"provided_fn\", \"provider\": \".*libprovider.so.1\", \"to\": \"0x15f0\".*\"name\": \"missing_fn\", \"provider\": null, \"to\": null")

# Calls through GOT slots (G15-T2): the -fno-plt consumer's call to provided_fn reads its GOT slot
# and is bound to the export the consumer needs. The function it defines itself, which it calls
# through a PLT stub, is not an import and must not be listed.
add_test(NAME cli.link_reports_calls_through_got_slots
         COMMAND donkey-cli link ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libconsumer_got.so
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libprovider.so.1 --json)
set_tests_properties(cli.link_reports_calls_through_got_slots PROPERTIES
  PASS_REGULAR_EXPRESSION "\"partial\": false.*\"name\": \"provided_fn\", \"provider\": \".*libprovider.so.1\", \"to\": \"0x15f0\".*\"name\": \"missing_fn\", \"provider\": null, \"to\": null"
  FAIL_REGULAR_EXPRESSION "own_fn")

# A link needs at least two images: the executable and one library.
add_test(NAME cli.link_needs_a_library
         COMMAND donkey-cli link ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/libconsumer.so)
set_tests_properties(cli.link_needs_a_library PROPERTIES WILL_FAIL TRUE)

# PE imports (G15-T2): the consumer's import descriptor names provider.dll, and other.dll (listed
# first) exports the same name, so provider.dll is the provider.
add_test(NAME cli.link_binds_pe_imports_by_dll
         COMMAND donkey-cli link ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/pe/consumer.exe
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/pe/other.dll
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/pe/provider.dll --json)
set_tests_properties(cli.link_binds_pe_imports_by_dll PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"provided_fn\", \"provider\": \"[^\"]*provider.dll\", \"library\": \"provider.dll\", \"address\": \"0x[0-9a-f]+\"")

# A PE call through an IAT slot is bound to the export the DLL provides (the slot is the PE form
# of a GOT slot).
add_test(NAME cli.link_reports_calls_through_iat_slots
         COMMAND donkey-cli link ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/pe/consumer.exe
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/pe/other.dll
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/pe/provider.dll --json)
set_tests_properties(cli.link_reports_calls_through_iat_slots PROPERTIES
  # partial: true, as for cli.project_link_pe_reports_calls: consumer.exe is Partial since
  # G23-T5 modelled its SEH protected regions as unmodelled exception handling.
  PASS_REGULAR_EXPRESSION "\"partial\": true.*\"kind\": \"call\", \"stub\": \"0x[0-9a-f]+\", \"name\": \"provided_fn\", \"provider\": \"[^\"]*provider.dll\", \"to\": \"0x[0-9a-f]+\"")

# A PE call to a MinGW import thunk is bound too: the call goes to the thunk, which jumps through
# the IAT slot.
add_test(NAME cli.link_reports_calls_through_import_thunks
         COMMAND donkey-cli link ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/pe/consumer.exe
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/link/pe/provider.dll --json)
set_tests_properties(cli.link_reports_calls_through_import_thunks PROPERTIES
  PASS_REGULAR_EXPRESSION "\"kind\": \"call\", \"stub\": \"0x[0-9a-f]+\", \"name\": \"provided_thunk_fn\", \"provider\": \"[^\"]*provider.dll\", \"to\": \"0x[0-9a-f]+\"")

# Binary diffing (G28-T1): the corpus pair's changed function is paired as changed, the
# designed added/removed names are listed, and the identical twins are never paired.
add_test(NAME cli.diff_corpus_pair_json
         COMMAND donkey-cli diff $<TARGET_FILE:donkey_diff_v1> $<TARGET_FILE:donkey_diff_v2> --json)
set_tests_properties(cli.diff_corpus_pair_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"status\": \"changed\", \"evidence\": \"call_graph_cfg\", \"old_name\": \"_?diff_changed\", \"new_name\": \"_?diff_changed\"")
add_test(NAME cli.diff_corpus_pair_added_removed
         COMMAND donkey-cli diff $<TARGET_FILE:donkey_diff_v1> $<TARGET_FILE:donkey_diff_v2> --json)
set_tests_properties(cli.diff_corpus_pair_added_removed PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"_?diff_removed\", \"size\": [0-9]+")
add_test(NAME cli.diff_corpus_pair_added
         COMMAND donkey-cli diff $<TARGET_FILE:donkey_diff_v1> $<TARGET_FILE:donkey_diff_v2> --json)
set_tests_properties(cli.diff_corpus_pair_added PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"_?diff_added\", \"size\": [0-9]+")
add_test(NAME cli.diff_refuses_an_architecture_mismatch
         COMMAND donkey-cli diff ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-macho-arm64
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sig/gen/sig_static)
set_tests_properties(cli.diff_refuses_an_architecture_mismatch PROPERTIES
  WILL_FAIL TRUE)

# Carrying annotations to a new build (G28-T2): dry run writes nothing, apply carries in one
# transaction and never overwrites existing work, and a changed file is refused.
add_test(NAME cli.project_carry_dry_run_json
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -DDIFF_V1=$<TARGET_FILE:donkey_diff_v1>
                 -DDIFF_V2=$<TARGET_FILE:donkey_diff_v2>
                 -DTYPES_HDR=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/types/cli-types.h
                 -DMODE=dry
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/project_carry.cmake)
add_test(NAME cli.project_carry_applies_and_reports
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -DDIFF_V1=$<TARGET_FILE:donkey_diff_v1>
                 -DDIFF_V2=$<TARGET_FILE:donkey_diff_v2>
                 -DTYPES_HDR=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/types/cli-types.h
                 -DMODE=apply
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/project_carry.cmake)
add_test(NAME cli.project_carry_refuses_a_changed_file
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -DDIFF_V1=$<TARGET_FILE:donkey_diff_v1>
                 -DDIFF_V2=$<TARGET_FILE:donkey_diff_v2>
                 -DTYPES_HDR=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/types/cli-types.h
                 -DMODE=changed
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/project_carry.cmake)
add_test(NAME cli.export_c
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -DBINARY=$<TARGET_FILE:donkey_diff_v1>
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/export_c.cmake)
add_test(NAME cli.project_export_symbols
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -DBINARY=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/project_export_symbols.cmake)
add_test(NAME cli.coverage
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -DBINARY=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/binaries/tiny-elf-x86_64
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/coverage.cmake)
add_test(NAME cli.export_listing
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -DBINARY=$<TARGET_FILE:donkey_diff_v1>
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/export_listing.cmake)

# Open annotation interchange (`donkey.annotations.v1`, #257 Slice 1).
add_test(NAME cli.project_annotations_roundtrip
         COMMAND ${CMAKE_COMMAND}
                 -DDONKEY_CLI=$<TARGET_FILE:donkey-cli>
                 -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                 -DBIN_A=$<TARGET_FILE:donkey_diff_v1>
                 -DBIN_B=$<TARGET_FILE:donkey_diff_v2>
                 -DTYPES_HDR=${CMAKE_CURRENT_SOURCE_DIR}/fixtures/types/cli-types.h
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/cli/project_annotations.cmake)

# G22-T2: the shipped musl type library loads and describes itself.
add_test(NAME cli.typelib_make_rejects_a_bad_char_signed
         COMMAND donkey-cli typelib make missing.i --out unused.dtl --char-signed tru)
set_tests_properties(cli.typelib_make_rejects_a_bad_char_signed PROPERTIES
  PASS_REGULAR_EXPRESSION "--char-signed takes true or false")
add_test(NAME cli.typelib_show_musl
         COMMAND donkey-cli typelib show ${PROJECT_SOURCE_DIR}/typelibs/musl-1.2.4-x86_64-linux.dtl)
set_tests_properties(cli.typelib_show_musl PROPERTIES
  PASS_REGULAR_EXPRESSION "musl-libc 1.2.4 \\(linux x86_64 sysv LP64\\).*licence: MIT")

# G24-T4: import stubs are listed by their import (`abort@plt`), and the decompiler prints a call
# to one by the import's own name. Fixture: tests/fixtures/stubs (PROVENANCE.md there).
add_test(NAME cli.functions_lists_import_stubs_by_name
         COMMAND donkey-cli functions ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/stubs/stubs_x86_64 --json)
set_tests_properties(cli.functions_lists_import_stubs_by_name PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"abort@plt\", \"address\": \"0x1060\".*\"import\": \"abort\"")
add_test(NAME cli.decompile_prints_import_calls_by_name
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/stubs/stubs_x86_64)
set_tests_properties(cli.decompile_prints_import_calls_by_name PROPERTIES
  PASS_REGULAR_EXPRESSION "\n    abort\\(\\);(  /\\* note: [^\n]*\\*/)?\n"
  FAIL_REGULAR_EXPRESSION "sub_1060\\(|abort@plt\\(")
add_test(NAME cli.xrefs_name_import_stubs
         COMMAND donkey-cli xrefs ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/stubs/stubs_x86_64 --json)
set_tests_properties(cli.xrefs_name_import_stubs PROPERTIES
  PASS_REGULAR_EXPRESSION "\"from\": \"0x1179\", \"to\": \"0x1060\", \"to_name\": \"abort@plt\"")
add_test(NAME cli.callgraph_names_import_stubs
         COMMAND donkey-cli callgraph ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/stubs/stubs_x86_64 --json)
set_tests_properties(cli.callgraph_names_import_stubs PROPERTIES
  PASS_REGULAR_EXPRESSION "\"callee\": \"0x1060\", \"callee_name\": \"abort@plt\"")

# G22-T3: the musl library's prototypes applied to the import stubs of a program linked against
# musl (abort, puts), which bind to musl's loader in the fixture sysroot; listed with their source,
# and noted on the stub in the decompiler's output.
set(DONKEY_CLI_TYPELIB_DB "${CMAKE_CURRENT_BINARY_DIR}/cli-project-typelib.db")
set(DONKEY_MUSL_PROGRAM "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/musl/stubs_musl_x86_64")
set(DONKEY_MUSL_SYSROOT "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/musl/sysroot-x86_64")
add_test(NAME cli.project_type_library_apply_setup
         COMMAND ${CMAKE_COMMAND} -E rm -f ${DONKEY_CLI_TYPELIB_DB}
                 ${DONKEY_CLI_TYPELIB_DB}-shm ${DONKEY_CLI_TYPELIB_DB}-wal)
set_tests_properties(cli.project_type_library_apply_setup PROPERTIES
  FIXTURES_SETUP typelib_db_reset)
add_test(NAME cli.project_type_library_apply_save
         COMMAND donkey-cli project save ${DONKEY_CLI_TYPELIB_DB} ${DONKEY_MUSL_PROGRAM})
set_tests_properties(cli.project_type_library_apply_save PROPERTIES
  FIXTURES_REQUIRED typelib_db_reset FIXTURES_SETUP typelib_db_saved)
add_test(NAME cli.project_type_library_apply_needs_a_library
         COMMAND ${CMAKE_COMMAND}
                 "-DREFUSED_COMMAND=$<TARGET_FILE:donkey-cli>;project;type;library;apply;${DONKEY_CLI_TYPELIB_DB};1"
                 "-DEXPECT=project.no_type_library"
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/expect_refusal.cmake)
set_tests_properties(cli.project_type_library_apply_needs_a_library PROPERTIES
  FIXTURES_REQUIRED typelib_db_saved FIXTURES_SETUP typelib_db_checked)
add_test(NAME cli.project_type_library_apply_add
         COMMAND donkey-cli project type library add ${DONKEY_CLI_TYPELIB_DB}
                 ${PROJECT_SOURCE_DIR}/typelibs/musl-1.2.4-x86_64-linux.dtl)
set_tests_properties(cli.project_type_library_apply_add PROPERTIES
  FIXTURES_REQUIRED "typelib_db_saved;typelib_db_checked" FIXTURES_SETUP typelib_db_loaded)
add_test(NAME cli.project_type_library_list_shows_the_provider
         COMMAND donkey-cli project type library list ${DONKEY_CLI_TYPELIB_DB} --json)
set_tests_properties(cli.project_type_library_list_shows_the_provider PROPERTIES
  FIXTURES_REQUIRED typelib_db_loaded
  PASS_REGULAR_EXPRESSION "\"abi\": \"sysv\", \"data_model\": \"LP64\", \"provides\": \\[\"ld-musl-x86_64.so.1\", \"libc.musl-x86_64.so.1\"\\]")
add_test(NAME cli.project_type_library_apply
         COMMAND donkey-cli project type library apply ${DONKEY_CLI_TYPELIB_DB} 1 --json
                 --sysroot ${DONKEY_MUSL_SYSROOT})
set_tests_properties(cli.project_type_library_apply PROPERTIES
  FIXTURES_REQUIRED typelib_db_loaded FIXTURES_SETUP typelib_db_applied
  PASS_REGULAR_EXPRESSION "\"analysis_partial\": false.*\"import\": \"puts\", \"address\": \"0x1020\", \"library\": \"musl-libc 1.2.4\", \"prototype\": \"int puts\\(char \\*\\)\", \"source\": \"library\".*\"import\": \"abort\", \"address\": \"0x1030\", \"library\": \"musl-libc 1.2.4\", \"prototype\": \"void abort\\(void\\)\".*\"import\": \"__cxa_finalize\", \"address\": \"0x1050\", \"not_applied\": \"no prototype\"")
add_test(NAME cli.project_type_applications_show_the_source
         COMMAND donkey-cli project type applications ${DONKEY_CLI_TYPELIB_DB} 1)
set_tests_properties(cli.project_type_applications_show_the_source PROPERTIES
  FIXTURES_REQUIRED typelib_db_applied
  PASS_REGULAR_EXPRESSION "0x1020  prototype library  int puts\\(char \\*\\)")
add_test(NAME cli.project_type_applications_refuses_a_missing_image
         COMMAND ${CMAKE_COMMAND}
                 "-DREFUSED_COMMAND=$<TARGET_FILE:donkey-cli>;project;type;applications;${DONKEY_CLI_TYPELIB_DB};2"
                 "-DEXPECT=project.image_missing"
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/expect_refusal.cmake)
set_tests_properties(cli.project_type_applications_refuses_a_missing_image PROPERTIES
  FIXTURES_REQUIRED typelib_db_applied)
add_test(NAME cli.decompile_notes_a_library_prototype
         COMMAND donkey-cli decompile ${DONKEY_MUSL_PROGRAM}
                 --project ${DONKEY_CLI_TYPELIB_DB} --function 0x1020)
set_tests_properties(cli.decompile_notes_a_library_prototype PROPERTIES
  FIXTURES_REQUIRED typelib_db_applied
  # It opens the shared project database, so it runs alone with the cli.project_ tests.
  RESOURCE_LOCK donkey_cli_project_db
  PASS_REGULAR_EXPRESSION "// note: [^\n]*library prototype \\(musl-libc 1.2.4\\): int puts\\(char \\*\\)")

# The musl library does not apply to a glibc program: its imports bind to libc.so.6 (the fixture
# sysroot's stand-in), which the library does not describe. Nor to a program of another
# architecture (stubs_aarch64), nor to a Mach-O image, whose stubs are not bound to their imports.
set(DONKEY_CLI_TYPELIB_GLIBC_DB "${CMAKE_CURRENT_BINARY_DIR}/cli-project-typelib-glibc.db")
add_test(NAME cli.project_type_library_glibc_setup
         COMMAND ${CMAKE_COMMAND} -E rm -f ${DONKEY_CLI_TYPELIB_GLIBC_DB}
                 ${DONKEY_CLI_TYPELIB_GLIBC_DB}-shm ${DONKEY_CLI_TYPELIB_GLIBC_DB}-wal)
set_tests_properties(cli.project_type_library_glibc_setup PROPERTIES
  FIXTURES_SETUP typelib_glibc_reset)
# Images 1, 2 and 3, saved in that order.
add_test(NAME cli.project_type_library_glibc_save
         COMMAND donkey-cli project save ${DONKEY_CLI_TYPELIB_GLIBC_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/stubs/stubs_x86_64)
set_tests_properties(cli.project_type_library_glibc_save PROPERTIES
  FIXTURES_REQUIRED typelib_glibc_reset FIXTURES_SETUP typelib_glibc_saved1)
add_test(NAME cli.project_type_library_glibc_save_aarch64
         COMMAND donkey-cli project save ${DONKEY_CLI_TYPELIB_GLIBC_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/stubs/stubs_aarch64)
set_tests_properties(cli.project_type_library_glibc_save_aarch64 PROPERTIES
  FIXTURES_REQUIRED typelib_glibc_saved1 FIXTURES_SETUP typelib_glibc_saved2)
add_test(NAME cli.project_type_library_glibc_save_mach_o
         COMMAND donkey-cli project save ${DONKEY_CLI_TYPELIB_GLIBC_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/dsym/dbg)
set_tests_properties(cli.project_type_library_glibc_save_mach_o PROPERTIES
  FIXTURES_REQUIRED typelib_glibc_saved2 FIXTURES_SETUP typelib_glibc_saved)
add_test(NAME cli.project_type_library_glibc_add
         COMMAND donkey-cli project type library add ${DONKEY_CLI_TYPELIB_GLIBC_DB}
                 ${PROJECT_SOURCE_DIR}/typelibs/musl-1.2.4-x86_64-linux.dtl)
set_tests_properties(cli.project_type_library_glibc_add PROPERTIES
  FIXTURES_REQUIRED typelib_glibc_saved FIXTURES_SETUP typelib_glibc_loaded)
add_test(NAME cli.project_type_library_apply_refuses_another_c_library
         COMMAND donkey-cli project type library apply ${DONKEY_CLI_TYPELIB_GLIBC_DB} 1 --json
                 --sysroot ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/sysroot-x86_64)
set_tests_properties(cli.project_type_library_apply_refuses_another_c_library PROPERTIES
  FIXTURES_REQUIRED typelib_glibc_loaded
  PASS_REGULAR_EXPRESSION "\"applied\": 0,.*\"import\": \"puts\", \"address\": \"0x1070\", \"library\": \"musl-libc 1.2.4\", \"not_applied\": \"bound to libc.so.6, which musl-libc 1.2.4 does not describe\"")
add_test(NAME cli.project_type_library_apply_refuses_another_architecture
         COMMAND donkey-cli project type library apply ${DONKEY_CLI_TYPELIB_GLIBC_DB} 2 --json)
set_tests_properties(cli.project_type_library_apply_refuses_another_architecture PROPERTIES
  FIXTURES_REQUIRED typelib_glibc_loaded
  PASS_REGULAR_EXPRESSION "\"applied\": 0,.*\"not_applied\": \"musl-libc 1.2.4 is for x86_64 sysv LP64, the image is aarch64 aapcs64 LP64\"")
add_test(NAME cli.project_type_library_apply_refuses_mach_o
         COMMAND ${CMAKE_COMMAND}
                 "-DREFUSED_COMMAND=$<TARGET_FILE:donkey-cli>;project;type;library;apply;${DONKEY_CLI_TYPELIB_GLIBC_DB};3"
                 "-DEXPECT=project.type_library_format.*Mach-O image is not supported"
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/expect_refusal.cmake)
set_tests_properties(cli.project_type_library_apply_refuses_mach_o PROPERTIES
  FIXTURES_REQUIRED typelib_glibc_loaded)

# G24-T3: a call to a bound no-return import ends its path; no `return` follows it, and the
# function list says why the import does not return.
add_test(NAME cli.decompile_prints_no_return_call_without_return
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/stubs/stubs_x86_64
                 --sysroot ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/sysroot-x86_64)
set_tests_properties(cli.decompile_prints_no_return_call_without_return PROPERTIES
  PASS_REGULAR_EXPRESSION "    abort\\(\\).\n  } else {"
  FAIL_REGULAR_EXPRESSION "abort\\(\\).\n *return")
add_test(NAME cli.functions_list_no_return_evidence
         COMMAND donkey-cli functions ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/stubs/stubs_x86_64 --json
                 --sysroot ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/sysroot-x86_64)
set_tests_properties(cli.functions_list_no_return_evidence PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"abort@plt\".*\"no_return\": true, \"no_return_reason\": \"known-name:abort version:GLIBC_2.2.5 bound:libc.so.6 path:[^\"]*/lib/x86_64-linux-gnu/libc.so.6\"")
# A versioned import that an earlier library's unversioned definition takes (the loader's own
# binding, tests/fixtures/loadscope/PROVENANCE.md) is not marked; nor is one whose libraries
# cannot be found, and the analysis says so.
add_test(NAME cli.functions_no_mark_when_an_earlier_library_defines_the_name
         COMMAND donkey-cli functions ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/steal_consumer --json
                 --sysroot ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/sysroot-x86_64
                 --library-path ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/steal)
set_tests_properties(cli.functions_no_mark_when_an_earlier_library_defines_the_name PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"exit@plt\"[^}]*\"no_return\": false"
  FAIL_REGULAR_EXPRESSION "\"no_return\": true")
# The same search, analysed: libsteal.so.1 was found in the library path and the binding was
# proven (to libsteal's exit), so nothing is reported as unverified. Without --library-path the
# library is missing and the next test reports it.
add_test(NAME cli.analyze_proves_the_binding_to_the_earlier_library
         COMMAND donkey-cli analyze ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/steal_consumer --json
                 --sysroot ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/sysroot-x86_64
                 --library-path ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/steal)
set_tests_properties(cli.analyze_proves_the_binding_to_the_earlier_library PROPERTIES
  PASS_REGULAR_EXPRESSION "\"schema_version\""
  FAIL_REGULAR_EXPRESSION "analysis.no_return_unverified")
# An option where a directory belongs is refused, not taken as the directory.
add_test(NAME cli.analyze_refuses_an_option_as_the_sysroot
         COMMAND donkey-cli analyze ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/steal_consumer
                 --sysroot --json)
set_tests_properties(cli.analyze_refuses_an_option_as_the_sysroot PROPERTIES
  WILL_FAIL TRUE)
add_test(NAME cli.analyze_refuses_an_option_as_the_sysroot_message
         COMMAND donkey-cli analyze ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/steal_consumer
                 --library-path --json)
set_tests_properties(cli.analyze_refuses_an_option_as_the_sysroot_message PROPERTIES
  PASS_REGULAR_EXPRESSION "--library-path needs a directory")
# `link` analyses each image, so it takes the same library search.
add_test(NAME cli.link_takes_the_library_search
         COMMAND donkey-cli link ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/steal_consumer
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/clean/libsteal.so.1
                 --sysroot ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/sysroot-x86_64 --json)
set_tests_properties(cli.link_takes_the_library_search PROPERTIES
  PASS_REGULAR_EXPRESSION "\"schema_version\"")
# A shared library's imports bind first in the scope of the program that loads it: without
# --program the binding is unknown and reported, with it the abort import is proven.
add_test(NAME cli.analyze_needs_the_program_of_a_library
         COMMAND donkey-cli analyze ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/libaborts.so.1 --json
                 --sysroot ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/sysroot-x86_64)
set_tests_properties(cli.analyze_needs_the_program_of_a_library PROPERTIES
  PASS_REGULAR_EXPRESSION "no program was given")
add_test(NAME cli.analyze_binds_a_library_through_its_program
         COMMAND donkey-cli analyze ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/libaborts.so.1 --json
                 --sysroot ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/sysroot-x86_64
                 --library-path ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/clean
                 --program ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/steal_consumer)
set_tests_properties(cli.analyze_binds_a_library_through_its_program PROPERTIES
  PASS_REGULAR_EXPRESSION "\"schema_version\""
  FAIL_REGULAR_EXPRESSION "analysis.no_return_unverified")
# The mark itself: `functions` shows the abort stub marked, bound to the sysroot's libc.so.6.
add_test(NAME cli.functions_mark_a_library_import_through_its_program
         COMMAND donkey-cli functions ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/libaborts.so.1 --json
                 --sysroot ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/sysroot-x86_64
                 --library-path ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/clean
                 --program ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/steal_consumer)
set_tests_properties(cli.functions_mark_a_library_import_through_its_program PROPERTIES
  PASS_REGULAR_EXPRESSION "\"import\": \"abort\"[^}]*\"no_return\": true, \"no_return_reason\": \"known-name:abort version:GLIBC_2.2.5 bound:libc.so.6")
add_test(NAME cli.analyze_reports_unverified_no_return
         COMMAND donkey-cli analyze ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/steal_consumer
                 --sysroot ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/loadscope/sysroot-x86_64)
set_tests_properties(cli.analyze_reports_unverified_no_return PROPERTIES
  PASS_REGULAR_EXPRESSION "analysis.no_return_unverified")

# G20-T1: the R1 fetch and build script refuses a wrong hash, unsafe archive members and a manifest
# outside its schema, and unpacks a good archive (local file:// archives; no network).
add_test(NAME r1.build_script_refusals
         COMMAND ${CMAKE_COMMAND} -DR1_SCRIPT=${PROJECT_SOURCE_DIR}/tools/r1/build.cmake
                 -DWORK=${CMAKE_CURRENT_BINARY_DIR}/r1_refusals
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/r1_build_refusals.cmake)

# G23-T3: a stripped Mach-O keeps its LC_FUNCTION_STARTS table; the functions it lists are found
# and marked (tests/fixtures/function_starts, PROVENANCE.md there).
# G23-T3: a stripped Mach-O linked without LC_FUNCTION_STARTS gets the starts of its compact
# unwind entries, marked as unwind starts (tests/fixtures/unwind_info, PROVENANCE.md there).
add_test(NAME cli.functions_marks_unwind_info
         COMMAND donkey-cli functions ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/unwind_info/unwind_x86_64 --json)
set_tests_properties(cli.functions_marks_unwind_info PROPERTIES
  PASS_REGULAR_EXPRESSION "\"address\": \"0x1000003a0\"[^}]*\"from_unwind\": true")
add_test(NAME cli.functions_marks_function_starts
         COMMAND donkey-cli functions ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/function_starts/starts_x86_64 --json)
set_tests_properties(cli.functions_marks_function_starts PROPERTIES
  PASS_REGULAR_EXPRESSION "\"address\": \"0x1000003b0\"[^}]*\"from_function_starts\": true")
# G25-T1: a stripped Go binary's functions come from its pclntab, marked and named
# (tests/fixtures/go, PROVENANCE.md there; addresses from `go tool nm` on the unstripped build).
add_test(NAME cli.functions_go_json
         COMMAND donkey-cli functions ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/go/go-linux-amd64-stripped --json)
set_tests_properties(cli.functions_go_json PROPERTIES
  PASS_REGULAR_EXPRESSION "\"name\": \"main\\.helper\"[^}]*\"from_gopclntab\": true")
# G25-T1 step 5: `donkey-cli info` reports the Go build information of the stripped Go fixtures
# (Go version, module path/version and build settings; tests/fixtures/go, PROVENANCE.md there).
add_test(NAME cli.info_go_buildinfo
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/go/go-linux-amd64-stripped --json)
set_tests_properties(cli.info_go_buildinfo PROPERTIES
  PASS_REGULAR_EXPRESSION "\"go_buildinfo\": \\{\"go_version\": \"go1\\.23\\.0\"[^}]*\"main_module_version\": \"\\(devel\\)\"")
add_test(NAME cli.info_go_buildinfo_darwin
         COMMAND donkey-cli info ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/go/go-darwin-arm64-stripped --json)
set_tests_properties(cli.info_go_buildinfo_darwin PROPERTIES
  PASS_REGULAR_EXPRESSION "\"key\": \"GOOS\", \"value\": \"darwin\"")

# A floor under every test's timeout (DONKEY_TEST_TIMEOUT_FLOOR, 0 by default). It raises a limit,
# never lowers one, and leaves every test and assertion in place. The tests gtest discovers at test
# time take CTest's --timeout instead, which the same job sets to the floor.
if(DONKEY_TEST_TIMEOUT_FLOOR GREATER 0)
  get_property(_donkey_tests DIRECTORY PROPERTY TESTS)
  foreach(_donkey_test IN LISTS _donkey_tests)
    get_test_property(${_donkey_test} TIMEOUT _donkey_timeout)
    if(NOT _donkey_timeout OR _donkey_timeout LESS DONKEY_TEST_TIMEOUT_FLOOR)
      set_tests_properties(${_donkey_test} PROPERTIES TIMEOUT ${DONKEY_TEST_TIMEOUT_FLOOR})
    endif()
  endforeach()
endif()

# `project type add` lays out bit-fields by the project's images: one ELF x86-64 image gives the
# System V rules; images of several ABIs (x86-64, AArch64, Mach-O) give none, so the parser refuses
# a bit-field rather than guess.
add_test(NAME cli.project_type_add_lays_out_bit_fields_for_the_image
         COMMAND donkey-cli project type add ${DONKEY_CLI_TYPELIB_DB}
                 ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/types/cli-types-bitfield.h)
set_tests_properties(cli.project_type_add_lays_out_bit_fields_for_the_image PROPERTIES
  FIXTURES_REQUIRED typelib_db_applied
  RESOURCE_LOCK donkey_cli_project_db
  FAIL_REGULAR_EXPRESSION "cdecl\\.")
add_test(NAME cli.project_type_add_refuses_bit_fields_without_one_abi
         COMMAND ${CMAKE_COMMAND}
                 "-DREFUSED_COMMAND=$<TARGET_FILE:donkey-cli>;project;type;add;${DONKEY_CLI_TYPELIB_GLIBC_DB};${CMAKE_CURRENT_SOURCE_DIR}/fixtures/types/cli-types-bitfield.h"
                 "-DEXPECT=cdecl.bitfield_abi"
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/expect_refusal.cmake)
set_tests_properties(cli.project_type_add_refuses_bit_fields_without_one_abi PROPERTIES
  FIXTURES_REQUIRED typelib_glibc_loaded)


# G22-T4: a call through an import stub with a library prototype prints its arguments and result,
# labelled with the library (`1186: call 1020 <puts@plt>` in the musl program, whose imports bind
# to musl's loader; the musl library applies to no glibc program).
# G20-T2: decompile --json lists each function's notes, and --no-pseudocode leaves out the text and
# the source map, keeping the status, the structure and the notes.
add_test(NAME cli.decompile_json_lists_notes
         COMMAND donkey-cli decompile ${DONKEY_MUSL_PROGRAM} --json --function 0x117e)
set_tests_properties(cli.decompile_json_lists_notes PROPERTIES
  PASS_REGULAR_EXPRESSION "\"structured_notes\": \\[.*\"code\": \"call_args_unknown\".*\"address\": \"0x1186\".*\\], \"notes\": \\[\"[^\"]+\"[^]]*\\], \"unsupported\": \\[[^]]*\\], \"unresolved_calls\": \\[[^]]*\\], \"pseudocode\": \"")
add_test(NAME cli.decompile_no_pseudocode
         COMMAND donkey-cli decompile ${DONKEY_MUSL_PROGRAM} --json --no-pseudocode --function 0x117e)
set_tests_properties(cli.decompile_no_pseudocode PROPERTIES
  PASS_REGULAR_EXPRESSION "\"status\": \"Partial\".*\"notes\": \\[\"[^]]*\\], \"unsupported\": \\[[^]]*\\], \"unresolved_calls\": \\[[^]]*\\]}"
  FAIL_REGULAR_EXPRESSION "pseudocode\"|source_map")
# The analysis's own state is stated: here a run stopped by --max-instructions says so, so a reader
# (donkey-r1 measure) can tell a function list that may be missing functions.
add_test(NAME cli.decompile_json_reports_an_analysis_limit
         COMMAND donkey-cli decompile ${DONKEY_MUSL_PROGRAM} --json --no-pseudocode
                 --max-instructions 4)
set_tests_properties(cli.decompile_json_reports_an_analysis_limit PROPERTIES
  PASS_REGULAR_EXPRESSION "\"analysis_partial\": true,[ \n]*\"analysis_diagnostics\": \\[[^]]*\"analysis\\.instruction_limit\"")
# G21 call census: each call left without arguments and a result is listed with the kind of its
# target. In the musl program, main's call of puts (no project, so no prototype) is an import call;
# in the AArch64 Mach-O fixture the call is to a function of the image, and the AArch64 tail call of
# the stub fixture to an import (G21-T6-S1 classifies AArch64 calls by target kind like x86).
add_test(NAME cli.decompile_json_lists_unresolved_calls
         COMMAND donkey-cli decompile ${DONKEY_MUSL_PROGRAM} --json --no-pseudocode --function 0x117e)
set_tests_properties(cli.decompile_json_lists_unresolved_calls PROPERTIES
  PASS_REGULAR_EXPRESSION "\"unresolved_calls\": \\[\\{\"address\": \"0x1186\", \"kind\": \"import\", \"target\": \"0x1020\", \"name\": \"puts\"\\}\\]")
add_test(NAME cli.decompile_json_lists_aarch64_calls
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/unwind_info/unwind_arm64
                 --json --no-pseudocode --function 0x1000003b4)
set_tests_properties(cli.decompile_json_lists_aarch64_calls PROPERTIES
  PASS_REGULAR_EXPRESSION "\"unresolved_calls\": \\[\\{\"address\": \"0x1000003e8\", \"kind\": \"same_image\", \"target\": \"0x100000454\"\\}\\]")
# An unresolved tail call (b to an import stub) is a call site of the census too.
add_test(NAME cli.decompile_json_lists_aarch64_tail_calls
         COMMAND donkey-cli decompile ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/stubs/stubs_aarch64
                 --json --no-pseudocode --function 0x674)
set_tests_properties(cli.decompile_json_lists_aarch64_tail_calls PROPERTIES
  PASS_REGULAR_EXPRESSION "\"unresolved_calls\": \\[\\{\"address\": \"0x680\", \"kind\": \"import\", \"target\": \"0x610\", \"name\": \"__gmon_start__\"\\}\\]")
add_test(NAME cli.decompile_no_pseudocode_needs_json
         COMMAND ${CMAKE_COMMAND}
                 "-DREFUSED_COMMAND=$<TARGET_FILE:donkey-cli>;decompile;${DONKEY_MUSL_PROGRAM};--no-pseudocode"
                 "-DEXPECT=--no-pseudocode needs --json"
                 -P ${PROJECT_SOURCE_DIR}/cmake/checks/expect_refusal.cmake)
add_test(NAME cli.decompile_prints_library_call_arguments
         COMMAND donkey-cli decompile ${DONKEY_MUSL_PROGRAM}
                 --project ${DONKEY_CLI_TYPELIB_DB} --function 0x117e)
set_tests_properties(cli.decompile_prints_library_call_arguments PROPERTIES
  FIXTURES_REQUIRED typelib_db_applied
  # It opens the shared project database, so it runs alone with the cli.project_ tests.
  RESOURCE_LOCK donkey_cli_project_db
  PASS_REGULAR_EXPRESSION "rax = puts\\(rdi\\); /\\* prototype from musl-libc 1.2.4 \\*/"
  FAIL_REGULAR_EXPRESSION "\\[complete\\]")
