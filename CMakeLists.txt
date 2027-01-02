cmake_minimum_required(VERSION 3.25)

project(donkey VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(DONKEY_BUILD_UI "Build the SDL3 + Dear ImGui desktop shell" OFF)
option(DONKEY_UI_SMOKE_TEST "Register display-dependent UI smoke tests" OFF)
option(DONKEY_BUILD_TESTS "Build the test suite" ON)
option(DONKEY_BUILD_R1_TOOL "Build donkey-r1, the R1 measurement tool (G20); not installed" ${DONKEY_BUILD_TESTS})
option(DONKEY_BUILD_FUZZERS "Build libFuzzer targets (Clang only)" OFF)
option(DONKEY_WARNINGS_AS_ERRORS "Treat project warnings as errors" OFF)
# Seconds every registered test may run at least (0: each test's own limit). For a host whose
# clock keeps running while the whole machine is stopped, such as the emulated FreeBSD aarch64
# VM in CI: a stop of half an hour is otherwise charged to whichever test is running.
set(DONKEY_TEST_TIMEOUT_FLOOR 0 CACHE STRING "Lower bound on every test's timeout, in seconds")
option(DONKEY_STATIC_RUNTIME
       "Link the C/C++ runtime statically (self-contained release executables)" OFF)

if(DONKEY_STATIC_RUNTIME)
  if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  elseif(MINGW)
    # Fully static: no libstdc++, libgcc or libwinpthread DLLs to ship.
    add_link_options(-static)
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # glibc stays dynamic (it cannot be linked statically in a portable way);
    # libstdc++ and libgcc travel with the executable.
    add_link_options(-static-libstdc++ -static-libgcc)
  endif()
endif()

# A fuzz build instruments every target, the libraries and their dependencies included: libFuzzer
# needs coverage from the parsers it drives, and ASan and UBSan must check their code, not only the
# harness. `fuzzer-no-link` adds the coverage without libFuzzer's `main`; the fuzz executables
# below link libFuzzer itself with `-fsanitize=fuzzer`.
if(DONKEY_BUILD_FUZZERS AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-fsanitize=fuzzer-no-link,address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(DonkeyWarnings)
include(DonkeyDependencies)
include(DonkeyStorageDependencies)

# ---------------------------------------------------------------------------
# Core libraries. Every target below must build and test without SDL, ImGui,
# a display server or a GPU.
# ---------------------------------------------------------------------------

add_library(donkey_foundation STATIC
  src/foundation/diagnostics.cpp
  src/foundation/json.cpp
  src/foundation/scheduler.cpp
  src/foundation/thread_priority.cpp
  src/foundation/sha256.cpp
  src/foundation/version.cpp
)
add_library(donkey::foundation ALIAS donkey_foundation)
target_include_directories(donkey_foundation
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(donkey_foundation PUBLIC cxx_std_20)
# Workers, SQLite's sorter threads and std::thread users need the platform
# thread library (a separate libpthread on FreeBSD and older glibc).
find_package(Threads REQUIRED)
target_link_libraries(donkey_foundation PUBLIC Threads::Threads)
target_compile_definitions(donkey_foundation PRIVATE DONKEY_VERSION="${PROJECT_VERSION}")
donkey_apply_warnings(donkey_foundation)

add_library(donkey_binary STATIC
  src/binary/archive.cpp
  src/binary/tar.cpp
  src/binary/cpio.cpp
  src/binary/dyld_cache.cpp
  src/binary/firmware.cpp
  src/binary/svd.cpp
  src/binary/symserver.cpp
  src/binary/uefi_fv.cpp
  src/binary/byte_buffer.cpp
  src/binary/byte_reader.cpp
  src/binary/dwarf.cpp
  src/binary/dwarf_line.cpp
  src/binary/eh_frame.cpp
  src/binary/gopclntab.cpp
  src/binary/gobuildinfo.cpp
  src/binary/function_starts.cpp
  src/binary/unwind_info.cpp
  src/binary/lsda.cpp
  src/binary/init_fini.cpp
  src/binary/code_pointers.cpp
  src/binary/container_scan.cpp
  src/binary/objc.cpp
  src/binary/elf.cpp
  src/binary/image.cpp
  src/binary/isolation.cpp
  src/binary/macho.cpp
  src/binary/pdata.cpp
  src/binary/xdata.cpp
  src/binary/pe.cpp
  src/binary/demangle.cpp
  src/binary/demangle_msvc.cpp
  src/binary/demangle_rust.cpp
  src/binary/demangle_swift.cpp
  src/binary/rtti.cpp
  src/binary/rtti_msvc.cpp
  src/binary/link.cpp
  src/binary/elf_versions.cpp
  src/binary/elf_load_scope.cpp
  src/binary/plt.cpp
  src/binary/elf_dynamic.cpp
  src/binary/core.cpp
  src/binary/minidump.cpp
  src/binary/inflate.cpp
  src/binary/zstd.cpp
  src/binary/separate_debug.cpp
  src/binary/pdb.cpp
  src/binary/pdb_lines.cpp
  src/binary/records.cpp
  src/binary/relocate.cpp
)
add_library(donkey::binary ALIAS donkey_binary)
target_include_directories(donkey_binary
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(donkey_binary PUBLIC donkey::foundation)
target_compile_features(donkey_binary PUBLIC cxx_std_20)
donkey_apply_warnings(donkey_binary)

add_library(donkey_decode STATIC
  src/decode/decode.cpp
)
add_library(donkey::decode ALIAS donkey_decode)
target_include_directories(donkey_decode
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(donkey_decode PUBLIC donkey::binary PRIVATE capstone_static)
target_compile_features(donkey_decode PUBLIC cxx_std_20)
donkey_apply_warnings(donkey_decode)

add_library(donkey_analysis STATIC
  src/analysis/analysis.cpp
  src/analysis/analysis_cache.cpp
  src/analysis/call_paths.cpp
  src/analysis/cfg.cpp
  src/analysis/coverage.cpp
  src/analysis/data_refs.cpp
  src/analysis/report_export.cpp
  src/analysis/diff.cpp
  src/analysis/problems.cpp
  src/analysis/no_return.cpp
  src/analysis/signatures.cpp
  src/analysis/signature_gen.cpp
  src/analysis/link_calls.cpp
  src/analysis/pattern_search.cpp
  src/analysis/search.cpp
  src/analysis/graph_layout.cpp
)
add_library(donkey::analysis ALIAS donkey_analysis)
target_include_directories(donkey_analysis
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(donkey_analysis PUBLIC donkey::decode)
target_compile_features(donkey_analysis PUBLIC cxx_std_20)
donkey_apply_warnings(donkey_analysis)

add_library(donkey_ir STATIC
  src/ir/abi.cpp
  src/ir/deobfuscate.cpp
  src/ir/emu_stubs.cpp
  src/ir/eval.cpp
  src/ir/fingerprint.cpp
  src/ir/format_string.cpp
  src/ir/libc_models.cpp
  src/ir/ir.cpp
  src/ir/ir_json.cpp
  src/ir/lift.cpp
  src/ir/lift_aarch64.cpp
  src/ir/frame_check.cpp
  src/ir/canonical.cpp
  src/ir/debug_names.cpp
  src/ir/local_names.cpp
  src/ir/optimize.cpp
  src/ir/overrides.cpp
  src/ir/prototype.cpp
  src/ir/structure.cpp
  src/ir/structure_check.cpp
  src/ir/structure_goto.cpp
  src/ir/stack_delta.cpp
  src/ir/slice.cpp
  src/ir/text_search.cpp
  src/ir/stack_strings.cpp
  src/ir/vtable_calls.cpp
)
add_library(donkey::ir ALIAS donkey_ir)
target_include_directories(donkey_ir
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(donkey_ir PUBLIC donkey::analysis)
target_compile_features(donkey_ir PUBLIC cxx_std_20)
donkey_apply_warnings(donkey_ir)

add_library(donkey_project STATIC
  src/project/bsim_index.cpp
  src/project/carry.cpp
  src/project/cdecl.cpp
  src/project/equates.cpp
  src/project/interchange.cpp
  src/project/local_types.cpp
  src/project/project.cpp
  src/project/sarif.cpp
  src/project/string_literals.cpp
  src/project/symbol_export.cpp
  src/project/typelib.cpp
  src/project/typelib_gen.cpp
  src/project/typelib_apply.cpp
  src/project/bitfields.cpp
  src/project/struct_synth.cpp
  src/project/ghidra_xml.cpp
  src/project/types.cpp
)
add_library(donkey::project ALIAS donkey_project)
target_include_directories(donkey_project
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(donkey_project
  PUBLIC donkey::analysis donkey::ir donkey::sqlite
)
target_compile_features(donkey_project PUBLIC cxx_std_20)
donkey_apply_warnings(donkey_project)

add_library(donkey_debug STATIC
  src/debug/condition.cpp
  src/debug/controller.cpp
  src/debug/debug.cpp
  src/debug/emulate_start.cpp
  src/debug/gdb_remote.cpp
  src/debug/gdb_remote_protocol.cpp
  src/debug/import_breakpoints.cpp
  src/debug/mock_adapter.cpp
  src/debug/native_linux.cpp
  src/debug/native_unsupported.cpp
  src/debug/native_windows.cpp
  src/debug/trace.cpp
)
add_library(donkey::debug ALIAS donkey_debug)
if(APPLE)
  # Mach task ports and BSD ptrace; the source also self-guards on the host
  # architecture, as the Linux and Windows backends do.
  target_sources(donkey_debug PRIVATE src/debug/native_macos.cpp)
endif()
target_include_directories(donkey_debug
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/debug>
)
target_link_libraries(donkey_debug PUBLIC donkey::foundation donkey::analysis)
# G27-T4: the stop conversion presets and runs the IR evaluator; `ir` links
# `analysis` only, so this private link adds no cycle.
target_link_libraries(donkey_debug PRIVATE donkey::ir)
if(WIN32)
  target_link_libraries(donkey_debug PRIVATE dbghelp psapi ws2_32)
endif()
target_compile_features(donkey_debug PUBLIC cxx_std_20)
donkey_apply_warnings(donkey_debug)

add_library(donkey_patch STATIC
  src/patch/patch.cpp
)
add_library(donkey::patch ALIAS donkey_patch)
target_include_directories(donkey_patch
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(donkey_patch PUBLIC donkey::binary donkey::foundation)
target_compile_features(donkey_patch PUBLIC cxx_std_20)
donkey_apply_warnings(donkey_patch)

add_library(donkey_plugin STATIC
  src/plugin/extensions.cpp
  src/plugin/plugin.cpp
  src/plugin/isolated_host.cpp
)
add_library(donkey::plugin ALIAS donkey_plugin)
target_include_directories(donkey_plugin
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(donkey_plugin PUBLIC donkey::foundation ${CMAKE_DL_LIBS})
target_compile_features(donkey_plugin PUBLIC cxx_std_20)
donkey_apply_warnings(donkey_plugin)

# The shared JSON-RPC dispatch (G31-T2): one protocol over the CLI backend
# (`donkey-cli serve`) and the live desktop session backend. Core types
# only -- no SDL, ImGui or session types -- so both transports run the
# identical method code.
add_library(donkey_rpc STATIC
  src/rpc/rpc.cpp
)
add_library(donkey::rpc ALIAS donkey_rpc)
target_include_directories(donkey_rpc
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(donkey_rpc
  PUBLIC donkey::foundation donkey::analysis donkey::project donkey::patch donkey::debug
  PRIVATE donkey::ir
)
target_compile_features(donkey_rpc PUBLIC cxx_std_20)
donkey_apply_warnings(donkey_rpc)

# The session owns loading, analysis and project persistence on a worker
# thread. It has no SDL or ImGui dependency, so it is built headless and is
# covered by the unit tests even when the desktop shell is disabled. It also
# holds the live RPC backend and the script runner's scheduling core
# (G31-T2), which are likewise ImGui-free.
add_library(donkey_session STATIC
  src/ui/graph_minimap.cpp
  src/ui/keymap.cpp
  src/ui/hex_inspector.cpp
  src/ui/diff_logic.cpp
  src/ui/names.cpp
  src/ui/nav_band.cpp
  src/ui/rpc_live_session.cpp
  src/ui/script_runner.cpp
  src/ui/session.cpp
  src/ui/stack_frame_model.cpp
)
add_library(donkey::session ALIAS donkey_session)
target_include_directories(donkey_session
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src/ui>
)
target_link_libraries(donkey_session PUBLIC donkey::analysis donkey::project donkey::rpc)
target_compile_features(donkey_session PUBLIC cxx_std_20)
donkey_apply_warnings(donkey_session)

# ---------------------------------------------------------------------------
# Executables
# ---------------------------------------------------------------------------

if(WIN32)
  add_executable(donkey-plugin-worker apps/donkey-plugin-worker/main.cpp)
  target_link_libraries(donkey-plugin-worker PRIVATE donkey::plugin)
  target_compile_features(donkey-plugin-worker PRIVATE cxx_std_20)
  donkey_apply_warnings(donkey-plugin-worker)
endif()

add_subdirectory(apps/donkey-cli)

# The R1 measurement (G20-T2): a developer tool, built for the tests and the r1 CI job, never
# installed or packaged.
if(DONKEY_BUILD_R1_TOOL)
  add_library(donkey_r1 STATIC tools/r1/r1_measure.cpp tools/r1/r1_ratchet.cpp)
  target_include_directories(donkey_r1 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/tools/r1)
  target_link_libraries(donkey_r1 PUBLIC donkey::binary)
  donkey_apply_warnings(donkey_r1)
  add_executable(donkey-r1 tools/r1/r1_tool.cpp)
  target_link_libraries(donkey-r1 PRIVATE donkey_r1)
  donkey_apply_warnings(donkey-r1)
endif()

# ---------------------------------------------------------------------------
# Desktop shell (SDL3 + Dear ImGui). Never a dependency of the core targets.
# ---------------------------------------------------------------------------

if(DONKEY_BUILD_UI)
  include(DonkeyUiDependencies)

  add_library(donkey_ui STATIC
    src/ui/application.cpp
    src/ui/components.cpp
    src/ui/debugger_view.cpp
    src/ui/decompiler_view.cpp
    src/ui/diff_view.cpp
    src/ui/disasm_view.cpp
    src/ui/gallery_view.cpp
    src/ui/graph_view.cpp
    src/ui/hex_view.cpp
    src/ui/panels_view.cpp
    src/ui/script_console_view.cpp
    src/ui/search_view.cpp
    src/ui/symbols_view.cpp
    src/ui/xref_graph_view.cpp
    src/ui/theme.cpp
    src/ui/theme_view.cpp
    src/ui/ui_test.cpp
    src/ui/workspace.cpp
  )
  add_library(donkey::ui ALIAS donkey_ui)
  target_include_directories(donkey_ui
    PUBLIC
      $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  )
  target_link_libraries(donkey_ui
    PUBLIC donkey::analysis donkey::session
    PUBLIC donkey::patch
    PRIVATE donkey::ir donkey::project donkey::debug donkey_imgui
  )
  target_compile_features(donkey_ui PUBLIC cxx_std_20)
  donkey_apply_warnings(donkey_ui)

  add_subdirectory(apps/donkey)
endif()

# ---------------------------------------------------------------------------
# Fuzzers. Clang-only, sanitizer-backed, never part of the default build.
# ---------------------------------------------------------------------------

if(DONKEY_BUILD_FUZZERS)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "DONKEY_BUILD_FUZZERS requires Clang (libFuzzer)")
  endif()
  set(DONKEY_FUZZ_SANITIZE -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer -g)
  add_executable(fuzz_binary fuzz/fuzz_binary.cpp)
  target_link_libraries(fuzz_binary PRIVATE donkey::ir)
  target_compile_features(fuzz_binary PRIVATE cxx_std_20)
  target_compile_options(fuzz_binary PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_binary PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_ir fuzz/fuzz_ir.cpp)
  target_link_libraries(fuzz_ir PRIVATE donkey::ir)
  target_compile_features(fuzz_ir PRIVATE cxx_std_20)
  target_compile_options(fuzz_ir PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_ir PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_rtti fuzz/fuzz_rtti.cpp)
  target_link_libraries(fuzz_rtti PRIVATE donkey::binary)
  target_compile_features(fuzz_rtti PRIVATE cxx_std_20)
  target_compile_options(fuzz_rtti PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_rtti PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_inflate fuzz/fuzz_inflate.cpp)
  target_link_libraries(fuzz_inflate PRIVATE donkey::binary)
  target_compile_features(fuzz_inflate PRIVATE cxx_std_20)
  target_compile_options(fuzz_inflate PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_inflate PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_drcov fuzz/fuzz_drcov.cpp)
  target_link_libraries(fuzz_drcov PRIVATE donkey::analysis)
  target_compile_features(fuzz_drcov PRIVATE cxx_std_20)
  target_compile_options(fuzz_drcov PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_drcov PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_dwarf_line fuzz/fuzz_dwarf_line.cpp)
  target_link_libraries(fuzz_dwarf_line PRIVATE donkey::binary)
  target_compile_features(fuzz_dwarf_line PRIVATE cxx_std_20)
  target_compile_options(fuzz_dwarf_line PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_dwarf_line PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_pdb_lines fuzz/fuzz_pdb_lines.cpp)
  target_link_libraries(fuzz_pdb_lines PRIVATE donkey::binary)
  target_compile_features(fuzz_pdb_lines PRIVATE cxx_std_20)
  target_compile_options(fuzz_pdb_lines PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_pdb_lines PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_uefi_fv fuzz/fuzz_uefi_fv.cpp)
  target_link_libraries(fuzz_uefi_fv PRIVATE donkey::binary)
  target_compile_features(fuzz_uefi_fv PRIVATE cxx_std_20)
  target_compile_options(fuzz_uefi_fv PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_uefi_fv PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_rpc fuzz/fuzz_rpc.cpp apps/donkey-cli/serve.cpp apps/donkey-cli/commands.cpp)
  target_include_directories(fuzz_rpc PRIVATE ${PROJECT_SOURCE_DIR}/apps/donkey-cli)
  target_link_libraries(fuzz_rpc PRIVATE donkey::rpc donkey::project donkey::ir donkey::debug donkey::patch donkey::plugin)
  target_compile_features(fuzz_rpc PRIVATE cxx_std_20)
  target_compile_options(fuzz_rpc PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_rpc PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_rsp fuzz/fuzz_rsp.cpp)
  target_link_libraries(fuzz_rsp PRIVATE donkey::debug)
  target_compile_features(fuzz_rsp PRIVATE cxx_std_20)
  target_compile_options(fuzz_rsp PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_rsp PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_tenet fuzz/fuzz_tenet.cpp)
  target_link_libraries(fuzz_tenet PRIVATE donkey::debug)
  target_compile_features(fuzz_tenet PRIVATE cxx_std_20)
  target_compile_options(fuzz_tenet PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_tenet PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_json fuzz/fuzz_json.cpp)
  target_link_libraries(fuzz_json PRIVATE donkey::foundation)
  target_compile_features(fuzz_json PRIVATE cxx_std_20)
  target_compile_options(fuzz_json PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_json PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_ghidra_xml fuzz/fuzz_ghidra_xml.cpp)
  target_link_libraries(fuzz_ghidra_xml PRIVATE donkey::project)
  target_compile_features(fuzz_ghidra_xml PRIVATE cxx_std_20)
  target_compile_options(fuzz_ghidra_xml PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_ghidra_xml PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_sarif fuzz/fuzz_sarif.cpp)
  target_link_libraries(fuzz_sarif PRIVATE donkey::project)
  target_compile_features(fuzz_sarif PRIVATE cxx_std_20)
  target_compile_options(fuzz_sarif PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_sarif PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_zstd fuzz/fuzz_zstd.cpp)
  target_link_libraries(fuzz_zstd PRIVATE donkey::binary)
  target_compile_features(fuzz_zstd PRIVATE cxx_std_20)
  target_compile_options(fuzz_zstd PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_zstd PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_pdb fuzz/fuzz_pdb.cpp)
  target_link_libraries(fuzz_pdb PRIVATE donkey::binary)
  target_compile_features(fuzz_pdb PRIVATE cxx_std_20)
  target_compile_options(fuzz_pdb PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_pdb PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_minidump fuzz/fuzz_minidump.cpp)
  target_link_libraries(fuzz_minidump PRIVATE donkey::binary)
  target_compile_features(fuzz_minidump PRIVATE cxx_std_20)
  target_compile_options(fuzz_minidump PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_minidump PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_pdata fuzz/fuzz_pdata.cpp)
  target_link_libraries(fuzz_pdata PRIVATE donkey::binary)
  target_compile_features(fuzz_pdata PRIVATE cxx_std_20)
  target_compile_options(fuzz_pdata PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_pdata PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_xdata fuzz/fuzz_xdata.cpp)
  target_link_libraries(fuzz_xdata PRIVATE donkey::binary)
  target_compile_features(fuzz_xdata PRIVATE cxx_std_20)
  target_compile_options(fuzz_xdata PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_xdata PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_eh_frame fuzz/fuzz_eh_frame.cpp)
  target_link_libraries(fuzz_eh_frame PRIVATE donkey::binary)
  target_compile_features(fuzz_eh_frame PRIVATE cxx_std_20)
  target_compile_options(fuzz_eh_frame PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_eh_frame PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_gopclntab fuzz/fuzz_gopclntab.cpp)
  target_link_libraries(fuzz_gopclntab PRIVATE donkey::binary)
  target_compile_features(fuzz_gopclntab PRIVATE cxx_std_20)
  target_compile_options(fuzz_gopclntab PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_gopclntab PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_gobuildinfo fuzz/fuzz_gobuildinfo.cpp)
  target_link_libraries(fuzz_gobuildinfo PRIVATE donkey::binary)
  target_compile_features(fuzz_gobuildinfo PRIVATE cxx_std_20)
  target_compile_options(fuzz_gobuildinfo PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_gobuildinfo PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_load_scope fuzz/fuzz_load_scope.cpp)
  target_link_libraries(fuzz_load_scope PRIVATE donkey::binary)
  target_compile_features(fuzz_load_scope PRIVATE cxx_std_20)
  target_compile_options(fuzz_load_scope PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_load_scope PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_function_starts fuzz/fuzz_function_starts.cpp)
  target_link_libraries(fuzz_function_starts PRIVATE donkey::binary)
  target_compile_features(fuzz_function_starts PRIVATE cxx_std_20)
  target_compile_options(fuzz_function_starts PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_function_starts PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_code_pointers fuzz/fuzz_code_pointers.cpp)
  target_link_libraries(fuzz_code_pointers PRIVATE donkey::binary)
  target_compile_features(fuzz_code_pointers PRIVATE cxx_std_20)
  target_compile_options(fuzz_code_pointers PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_code_pointers PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_unwind_info fuzz/fuzz_unwind_info.cpp)
  target_link_libraries(fuzz_unwind_info PRIVATE donkey::binary)
  target_compile_features(fuzz_unwind_info PRIVATE cxx_std_20)
  target_compile_options(fuzz_unwind_info PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_unwind_info PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_lsda fuzz/fuzz_lsda.cpp)
  target_link_libraries(fuzz_lsda PRIVATE donkey::binary)
  target_compile_features(fuzz_lsda PRIVATE cxx_std_20)
  target_compile_options(fuzz_lsda PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_lsda PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_elf_versions fuzz/fuzz_elf_versions.cpp)
  target_link_libraries(fuzz_elf_versions PRIVATE donkey::binary)
  target_compile_features(fuzz_elf_versions PRIVATE cxx_std_20)
  target_compile_options(fuzz_elf_versions PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_elf_versions PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_core fuzz/fuzz_core.cpp)
  target_link_libraries(fuzz_core PRIVATE donkey::binary)
  target_compile_features(fuzz_core PRIVATE cxx_std_20)
  target_compile_options(fuzz_core PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_core PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_demangle fuzz/fuzz_demangle.cpp)
  target_link_libraries(fuzz_demangle PRIVATE donkey::binary)
  target_compile_features(fuzz_demangle PRIVATE cxx_std_20)
  target_compile_options(fuzz_demangle PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_demangle PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_objc fuzz/fuzz_objc.cpp)
  target_link_libraries(fuzz_objc PRIVATE donkey::binary)
  target_compile_features(fuzz_objc PRIVATE cxx_std_20)
  target_compile_options(fuzz_objc PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_objc PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_records fuzz/fuzz_records.cpp)
  target_link_libraries(fuzz_records PRIVATE donkey::binary)
  target_compile_features(fuzz_records PRIVATE cxx_std_20)
  target_compile_options(fuzz_records PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_records PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_archive fuzz/fuzz_archive.cpp)
  target_link_libraries(fuzz_archive PRIVATE donkey::binary)
  target_compile_features(fuzz_archive PRIVATE cxx_std_20)
  target_compile_options(fuzz_archive PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_archive PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_tar fuzz/fuzz_tar.cpp)
  target_link_libraries(fuzz_tar PRIVATE donkey::binary)
  target_compile_features(fuzz_tar PRIVATE cxx_std_20)
  target_compile_options(fuzz_tar PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_tar PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_cpio fuzz/fuzz_cpio.cpp)
  target_link_libraries(fuzz_cpio PRIVATE donkey::binary)
  target_compile_features(fuzz_cpio PRIVATE cxx_std_20)
  target_compile_options(fuzz_cpio PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_cpio PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_dyld_cache fuzz/fuzz_dyld_cache.cpp)
  target_link_libraries(fuzz_dyld_cache PRIVATE donkey::binary)
  target_compile_features(fuzz_dyld_cache PRIVATE cxx_std_20)
  target_compile_options(fuzz_dyld_cache PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_dyld_cache PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_memory_map fuzz/fuzz_memory_map.cpp)
  target_link_libraries(fuzz_memory_map PRIVATE donkey::binary)
  target_compile_features(fuzz_memory_map PRIVATE cxx_std_20)
  target_compile_options(fuzz_memory_map PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_memory_map PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_svd fuzz/fuzz_svd.cpp)
  target_link_libraries(fuzz_svd PRIVATE donkey::binary)
  target_compile_features(fuzz_svd PRIVATE cxx_std_20)
  target_compile_options(fuzz_svd PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_svd PRIVATE ${DONKEY_FUZZ_SANITIZE})

  add_executable(fuzz_cdecl fuzz/fuzz_cdecl.cpp)
  target_link_libraries(fuzz_cdecl PRIVATE donkey::project)
  target_compile_features(fuzz_cdecl PRIVATE cxx_std_20)
  target_compile_options(fuzz_cdecl PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_cdecl PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_typelib fuzz/fuzz_typelib.cpp)
  target_link_libraries(fuzz_typelib PRIVATE donkey::project)
  target_compile_features(fuzz_typelib PRIVATE cxx_std_20)
  target_compile_options(fuzz_typelib PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_typelib PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_sig fuzz/fuzz_sig.cpp)
  target_link_libraries(fuzz_sig PRIVATE donkey::analysis)
  target_compile_features(fuzz_sig PRIVATE cxx_std_20)
  target_compile_options(fuzz_sig PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_sig PRIVATE ${DONKEY_FUZZ_SANITIZE})
  add_executable(fuzz_sig_object fuzz/fuzz_sig_object.cpp)
  target_link_libraries(fuzz_sig_object PRIVATE donkey::analysis)
  target_compile_features(fuzz_sig_object PRIVATE cxx_std_20)
  target_compile_options(fuzz_sig_object PRIVATE ${DONKEY_FUZZ_SANITIZE})
  target_link_options(fuzz_sig_object PRIVATE ${DONKEY_FUZZ_SANITIZE})
endif()

# ---------------------------------------------------------------------------
# Install rules and release packaging (CPack)
# ---------------------------------------------------------------------------

include(DonkeyDependencyGraph)
include(DonkeyPackaging)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------

if(DONKEY_BUILD_TESTS)
  include(CTest)
  enable_testing()
  add_subdirectory(tests)
endif()
