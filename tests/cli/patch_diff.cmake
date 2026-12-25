# `donkey-cli patch diff` (#262 slice 4). Run as a script:
#   cmake -DDONKEY_CLI=<path> -DWORK_DIR=<dir> -DBINARY=<path> -P <this file>

if(NOT DEFINED DONKEY_CLI OR NOT DEFINED WORK_DIR OR NOT DEFINED BINARY)
  message(FATAL_ERROR "DONKEY_CLI, WORK_DIR and BINARY must be set")
endif()

set(DIR "${WORK_DIR}/patch-diff-test")
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")

macro(run_ok description)
  execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "${description} failed (${rc}): ${out}${err}")
  endif()
endmacro()

set(PATCHED "${DIR}/patched.bin")
run_ok("patch apply" "${DONKEY_CLI}" patch apply "${BINARY}"
       --offset 0x40 --replacement 9090 --output "${PATCHED}" --force)

# 1. Text diff reports the offset and replacement bytes.
run_ok("patch diff text" "${DONKEY_CLI}" patch diff "${BINARY}" "${PATCHED}")
string(FIND "${out}" "# Donkey Patch Diff (1 entries)" HDR_POS)
string(FIND "${out}" "0x40 (file 0x40):" OFF_POS)
string(FIND "${out}" "-> 90 90" REP_POS)
if(HDR_POS EQUAL -1 OR OFF_POS EQUAL -1 OR REP_POS EQUAL -1)
  message(FATAL_ERROR "unexpected text patch diff output:\n${out}")
endif()

# 2. JSON diff emits donkey.patch_diff.v1 with file_offset and replacement.
run_ok("patch diff json" "${DONKEY_CLI}" patch diff "${BINARY}" "${PATCHED}" --format json)
string(FIND "${out}" "\"format\": \"donkey.patch_diff.v1\"" FMT_POS)
string(FIND "${out}" "\"file_offset\": \"0x40\"" JOFF_POS)
string(FIND "${out}" "\"replacement\": \"90 90\"" JREP_POS)
if(FMT_POS EQUAL -1 OR JOFF_POS EQUAL -1 OR JREP_POS EQUAL -1)
  message(FATAL_ERROR "unexpected json patch diff output:\n${out}")
endif()

# 3. Identical files report zero entries.
run_ok("patch diff identical" "${DONKEY_CLI}" patch diff "${BINARY}" "${BINARY}")
string(FIND "${out}" "# Donkey Patch Diff (0 entries)" ZERO_POS)
if(ZERO_POS EQUAL -1)
  message(FATAL_ERROR "expected zero-entry diff for identical files:\n${out}")
endif()

# 4. Different file sizes are rejected explicitly.
set(TINY "${DIR}/tiny.bin")
file(WRITE "${TINY}" "abc")
execute_process(COMMAND "${DONKEY_CLI}" patch diff "${BINARY}" "${TINY}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(rc EQUAL 0)
  message(FATAL_ERROR "expected non-zero exit for mismatched file sizes")
endif()
string(FIND "${err}" "patch.diff_size_mismatch" CODE_POS)
if(CODE_POS EQUAL -1)
  message(FATAL_ERROR "expected patch.diff_size_mismatch diagnostic, got: ${err}")
endif()

file(REMOVE_RECURSE "${DIR}")
