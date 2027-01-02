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
string(FIND "${out}" "\"elf_class\": 64" POS_CLS64)
if(POS_CLS64 EQUAL -1)
  message(FATAL_ERROR "expected elf_class 64, got: ${out}")
endif()
if(NOT EXISTS "${OUT_ELF}")
  message(FATAL_ERROR "exported symbol ELF was not created")
endif()
file(READ "${OUT_ELF}" ELF_MAGIC LIMIT 6 HEX)
if(NOT ELF_MAGIC STREQUAL "7f454c460201")
  message(FATAL_ERROR "exported file is not little-endian ELF64 (ident=${ELF_MAGIC})")
endif()
file(READ "${OUT_ELF}" ELF_HEX HEX)
string(FIND "${ELF_HEX}" "73796d5f616c70686100" SYM_POS)
if(SYM_POS EQUAL -1)
  message(FATAL_ERROR "exported symbol ELF does not contain null-terminated sym_alpha")
endif()
# Round-trip parse the exported ELF64 ET_REL symbol object back through donkey-cli info.
run_ok("info exported ELF64" "${DONKEY_CLI}" info "${OUT_ELF}" --json)
string(FIND "${out}" "\"name\": \"sym_alpha\"" POS_INFO64)
if(POS_INFO64 EQUAL -1)
  message(FATAL_ERROR "donkey-cli info did not parse sym_alpha from exported ELF64: ${out}")
endif()

# Verify 32-bit ELF symbol export (ELF32 ET_REL) on a 32-bit little-endian fixture.
if(DEFINED BINARY32 AND EXISTS "${BINARY32}")
  set(DB32 "${DIR}/syms32.db")
  run_ok("project save 32" "${DONKEY_CLI}" project save "${DB32}" "${BINARY32}" --json)
  string(REGEX MATCH "\"image_id\": ([0-9]+)" _m32 "${out}")
  set(IMG32_ID "${CMAKE_MATCH_1}")
  if("${IMG32_ID}" STREQUAL "")
    message(FATAL_ERROR "missing image_id for 32-bit binary")
  endif()
  run_ok("project rename 32" "${DONKEY_CLI}" project rename "${DB32}" "${IMG32_ID}" "0x1000" "sym_arm32")
  set(OUT_ELF32 "${DIR}/symbols32.elf")
  run_ok("project export-symbols 32" "${DONKEY_CLI}" project export-symbols "${DB32}" "${IMG32_ID}"
         "${OUT_ELF32}" --base 0x1000 --json)
  string(FIND "${out}" "\"exported\": 1" POS_EXP32)
  string(FIND "${out}" "\"elf_class\": 32" POS_CLS32)
  if(POS_EXP32 EQUAL -1 OR POS_CLS32 EQUAL -1)
    message(FATAL_ERROR "expected 1 exported ELF32 symbol, got: ${out}")
  endif()
  file(READ "${OUT_ELF32}" ELF32_MAGIC LIMIT 6 HEX)
  if(NOT ELF32_MAGIC STREQUAL "7f454c460101")
    message(FATAL_ERROR "exported 32-bit file is not little-endian ELF32 (ident=${ELF32_MAGIC})")
  endif()
  file(READ "${OUT_ELF32}" ELF32_HEX HEX)
  string(FIND "${ELF32_HEX}" "73796d5f61726d333200" SYM32_POS)
  if(SYM32_POS EQUAL -1)
    message(FATAL_ERROR "exported ELF32 does not contain null-terminated sym_arm32")
  endif()
  run_ok("info exported ELF32" "${DONKEY_CLI}" info "${OUT_ELF32}" --json)
  string(FIND "${out}" "\"name\": \"sym_arm32\"" POS_INFO32)
  if(POS_INFO32 EQUAL -1)
    message(FATAL_ERROR "donkey-cli info did not parse sym_arm32 from exported ELF32: ${out}")
  endif()
endif()

# Refuse big-endian images cleanly instead of writing a wrong-endianness little-endian ELF.
if(DEFINED BINARY_BE AND EXISTS "${BINARY_BE}")
  set(DB_BE "${DIR}/syms_be.db")
  run_ok("project save BE" "${DONKEY_CLI}" project save "${DB_BE}" "${BINARY_BE}" --json)
  string(REGEX MATCH "\"image_id\": ([0-9]+)" _mbe "${out}")
  set(IMG_BE_ID "${CMAKE_MATCH_1}")
  if("${IMG_BE_ID}" STREQUAL "")
    message(FATAL_ERROR "missing image_id for big-endian binary")
  endif()
  run_ok("project rename BE" "${DONKEY_CLI}" project rename "${DB_BE}" "${IMG_BE_ID}" "0x1000" "sym_be")
  set(OUT_ELF_BE "${DIR}/symbols_be.elf")
  execute_process(
    COMMAND "${DONKEY_CLI}" project export-symbols "${DB_BE}" "${IMG_BE_ID}" "${OUT_ELF_BE}" --base 0x1000
    RESULT_VARIABLE be_rc
    OUTPUT_VARIABLE be_out
    ERROR_VARIABLE be_err)
  if(be_rc EQUAL 0)
    message(FATAL_ERROR "export-symbols unexpectedly succeeded on big-endian MIPS32 image")
  endif()
  string(FIND "${be_err}" "symbol_export.unsupported_endianness" POS_BE_ERR)
  if(POS_BE_ERR EQUAL -1)
    message(FATAL_ERROR "expected symbol_export.unsupported_endianness, got: ${be_err}")
  endif()
  if(EXISTS "${OUT_ELF_BE}")
    message(FATAL_ERROR "refused big-endian export-symbols unexpectedly created output file")
  endif()
endif()

# Raw big-endian MIPS32 saved with --endian big persists endian="big" in ProjectImage and is
# refused with symbol_export.unsupported_endianness.
set(RAW_BIN "${DIR}/raw_mips32be.bin")
file(WRITE "${RAW_BIN}" "0123456789abcdef")
set(DB_RAW "${DIR}/syms_raw.db")
run_ok("project save raw BE" "${DONKEY_CLI}" project save "${DB_RAW}" "${RAW_BIN}"
       --arch mips32 --endian big --base 0x1000 --entry 0x1000 --json)
string(REGEX MATCH "\"image_id\": ([0-9]+)" _mraw "${out}")
set(IMG_RAW_ID "${CMAKE_MATCH_1}")
if("${IMG_RAW_ID}" STREQUAL "")
  message(FATAL_ERROR "missing image_id for raw bi-endian binary")
endif()
run_ok("project rename raw BE" "${DONKEY_CLI}" project rename "${DB_RAW}" "${IMG_RAW_ID}" "0x1000" "sym_raw")
set(OUT_ELF_RAW "${DIR}/symbols_raw.elf")
execute_process(
  COMMAND "${DONKEY_CLI}" project export-symbols "${DB_RAW}" "${IMG_RAW_ID}" "${OUT_ELF_RAW}" --base 0x1000
  RESULT_VARIABLE raw_rc
  OUTPUT_VARIABLE raw_out
  ERROR_VARIABLE raw_err)
if(raw_rc EQUAL 0)
  message(FATAL_ERROR "export-symbols unexpectedly succeeded on raw big-endian MIPS32 image")
endif()
string(FIND "${raw_err}" "symbol_export.unsupported_endianness" POS_RAW_ERR)
if(POS_RAW_ERR EQUAL -1)
  message(FATAL_ERROR "expected symbol_export.unsupported_endianness, got: ${raw_err}")
endif()
if(EXISTS "${OUT_ELF_RAW}")
  message(FATAL_ERROR "refused raw big-endian export-symbols unexpectedly created output file")
endif()

# Saved little-endian bi-endian image (e.g. aarch64/arm, raw, or dyld-cache slice) exports cleanly
# using the persisted ProjectImage endianness even when the original file is no longer on disk.
set(RAW_LE_BIN "${DIR}/raw_arm_le.bin")
file(WRITE "${RAW_LE_BIN}" "0123456789abcdef")
set(DB_RAW_LE "${DIR}/syms_raw_le.db")
run_ok("project save raw LE" "${DONKEY_CLI}" project save "${DB_RAW_LE}" "${RAW_LE_BIN}"
       --arch aarch64 --endian little --base 0x2000 --entry 0x2000 --json)
string(REGEX MATCH "\"image_id\": ([0-9]+)" _mrawle "${out}")
set(IMG_RAW_LE_ID "${CMAKE_MATCH_1}")
if("${IMG_RAW_LE_ID}" STREQUAL "")
  message(FATAL_ERROR "missing image_id for raw little-endian binary")
endif()
run_ok("project rename raw LE" "${DONKEY_CLI}" project rename "${DB_RAW_LE}" "${IMG_RAW_LE_ID}" "0x2000" "sym_aarch64_le")
file(REMOVE "${RAW_LE_BIN}")
set(OUT_ELF_RAW_LE "${DIR}/symbols_raw_le.elf")
run_ok("export-symbols persisted LE without source file" "${DONKEY_CLI}" project export-symbols
       "${DB_RAW_LE}" "${IMG_RAW_LE_ID}" "${OUT_ELF_RAW_LE}" --base 0x2000 --json)
string(FIND "${out}" "\"elf_class\": 64" POS_RAW_LE_CLASS)
if(POS_RAW_LE_CLASS EQUAL -1)
  message(FATAL_ERROR "expected elf_class 64 for persisted AArch64 image: ${out}")
endif()
run_ok("info exported AArch64 LE" "${DONKEY_CLI}" info "${OUT_ELF_RAW_LE}" --json)
string(FIND "${out}" "\"name\": \"sym_aarch64_le\"" POS_INFO_RAW_LE)
if(POS_INFO_RAW_LE EQUAL -1)
  message(FATAL_ERROR "donkey-cli info did not parse sym_aarch64_le: ${out}")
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
