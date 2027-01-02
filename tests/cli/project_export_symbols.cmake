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
