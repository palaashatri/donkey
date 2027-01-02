cmake_minimum_required(VERSION 3.25)

set(DIR "${WORK_DIR}/cli-export-symbols")
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")

function(run_ok label)
  execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "${label} failed (${rc}): ${err}\n${out}")
  endif()
  set(out "${out}" PARENT_SCOPE)
endfunction()

set(DB "${DIR}/syms.db")
run_ok("project save" "${DONKEY_CLI}" project save "${DB}" "${BINARY}" --json)
string(REGEX MATCH "\"image_id\": ([0-9]+)" _m "${out}")
set(IMG_ID "${CMAKE_MATCH_1}")
if("${IMG_ID}" STREQUAL "")
  message(FATAL_ERROR "missing image_id")
endif()

run_ok("project rename" "${DONKEY_CLI}" project rename "${DB}" "${IMG_ID}" "0x400100" "sym_alpha")
set(OUT_ELF "${DIR}/symbols.elf")
run_ok("project export-symbols" "${DONKEY_CLI}" project export-symbols "${DB}" "${IMG_ID}"
       "${OUT_ELF}" --base 0x400000 --json)
string(FIND "${out}" "\"exported\": 1" POS_EXP)
if(POS_EXP EQUAL -1)
  message(FATAL_ERROR "expected 1 exported symbol, got: ${out}")
endif()
if(NOT EXISTS "${OUT_ELF}")
  message(FATAL_ERROR "exported symbol ELF was not created")
endif()
file(READ "${OUT_ELF}" ELF_MAGIC LIMIT 4 HEX)
if(NOT ELF_MAGIC STREQUAL "7f454c46")
  message(FATAL_ERROR "exported file is not an ELF binary (magic=${ELF_MAGIC})")
endif()
file(READ "${OUT_ELF}" ELF_HEX HEX)
string(FIND "${ELF_HEX}" "73796d5f616c70686100" SYM_POS)
if(SYM_POS EQUAL -1)
  message(FATAL_ERROR "exported symbol ELF does not contain null-terminated sym_alpha")
endif()

# Refuse overwriting the project database.
execute_process(
  COMMAND "${DONKEY_CLI}" project export-symbols "${DB}" "${IMG_ID}" "${DB}"
  RESULT_VARIABLE bad_rc
  OUTPUT_VARIABLE bad_out
  ERROR_VARIABLE bad_err)
if(bad_rc EQUAL 0)
  message(FATAL_ERROR "export-symbols unexpectedly allowed overwriting the project database")
endif()

# Refuse overwriting the recorded target binary.
set(BIN_COPY "${DIR}/target_copy.bin")
set(DB_COPY "${DIR}/target_copy.db")
file(COPY_FILE "${BINARY}" "${BIN_COPY}")
file(SHA256 "${BIN_COPY}" BIN_SHA_BEFORE)
run_ok("project save copy" "${DONKEY_CLI}" project save "${DB_COPY}" "${BIN_COPY}" --json)
string(REGEX MATCH "\"image_id\": ([0-9]+)" _m2 "${out}")
set(COPY_IMG_ID "${CMAKE_MATCH_1}")
if("${COPY_IMG_ID}" STREQUAL "")
  message(FATAL_ERROR "missing image_id for copied binary")
endif()
execute_process(
  COMMAND "${DONKEY_CLI}" project export-symbols "${DB_COPY}" "${COPY_IMG_ID}" "${BIN_COPY}"
  RESULT_VARIABLE bin_rc
  OUTPUT_VARIABLE bin_out
  ERROR_VARIABLE bin_err)
if(bin_rc EQUAL 0)
  message(FATAL_ERROR "export-symbols unexpectedly allowed overwriting the target binary")
endif()
file(SHA256 "${BIN_COPY}" BIN_SHA_AFTER)
if(NOT BIN_SHA_BEFORE STREQUAL BIN_SHA_AFTER)
  message(FATAL_ERROR "target binary bytes changed after refused export-symbols")
endif()

# Refuse overwriting when saved via a relative path in one directory and exported from another,
# and also refuse overwriting an existing file whose SHA-256 matches the recorded binary.
set(DIR_A "${DIR}/dir_a")
set(DIR_B "${DIR}/dir_b")
file(MAKE_DIRECTORY "${DIR_A}")
file(MAKE_DIRECTORY "${DIR_B}")
set(REL_BIN "${DIR_A}/rel_target.bin")
set(REL_DB "${DIR}/rel_target.db")
file(COPY_FILE "${BINARY}" "${REL_BIN}")
file(SHA256 "${REL_BIN}" REL_SHA_BEFORE)
execute_process(
  COMMAND "${DONKEY_CLI}" project save "${REL_DB}" "rel_target.bin" --json
  WORKING_DIRECTORY "${DIR_A}"
  RESULT_VARIABLE rel_save_rc
  OUTPUT_VARIABLE rel_save_out
  ERROR_VARIABLE rel_save_err)
if(NOT rel_save_rc EQUAL 0)
  message(FATAL_ERROR "relative project save failed (${rel_save_rc}): ${rel_save_err}\n${rel_save_out}")
endif()
string(REGEX MATCH "\"image_id\": ([0-9]+)" _m3 "${rel_save_out}")
set(REL_IMG_ID "${CMAKE_MATCH_1}")
if("${REL_IMG_ID}" STREQUAL "")
  message(FATAL_ERROR "missing image_id for relative save")
endif()
execute_process(
  COMMAND "${DONKEY_CLI}" project export-symbols "${REL_DB}" "${REL_IMG_ID}" "${REL_BIN}"
  WORKING_DIRECTORY "${DIR_B}"
  RESULT_VARIABLE rel_exp_rc
  OUTPUT_VARIABLE rel_exp_out
  ERROR_VARIABLE rel_exp_err)
if(rel_exp_rc EQUAL 0)
  message(FATAL_ERROR "export-symbols unexpectedly allowed overwriting relative-saved binary from another cwd")
endif()
file(SHA256 "${REL_BIN}" REL_SHA_AFTER)
if(NOT REL_SHA_BEFORE STREQUAL REL_SHA_AFTER)
  message(FATAL_ERROR "relative-saved binary bytes changed after refused export-symbols")
endif()

set(IDENTICAL_COPY "${DIR_B}/identical_copy.bin")
file(COPY_FILE "${BINARY}" "${IDENTICAL_COPY}")
execute_process(
  COMMAND "${DONKEY_CLI}" project export-symbols "${REL_DB}" "${REL_IMG_ID}" "${IDENTICAL_COPY}"
  WORKING_DIRECTORY "${DIR_B}"
  RESULT_VARIABLE sha_exp_rc
  OUTPUT_VARIABLE sha_exp_out
  ERROR_VARIABLE sha_exp_err)
if(sha_exp_rc EQUAL 0)
  message(FATAL_ERROR "export-symbols unexpectedly allowed overwriting an existing file matching recorded SHA-256")
endif()
file(SHA256 "${IDENTICAL_COPY}" COPY_SHA_AFTER)
if(NOT REL_SHA_BEFORE STREQUAL COPY_SHA_AFTER)
  message(FATAL_ERROR "identical-copy binary bytes changed after refused export-symbols")
endif()
