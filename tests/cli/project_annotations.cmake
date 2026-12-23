# `donkey-cli project export-annotations` / `import-annotations` (#257 Slice 1).
# Run as a script:
#   cmake -DDONKEY_CLI=<path> -DWORK_DIR=<dir> -DBIN_A=<path> -DBIN_B=<path>
#         -DTYPES_HDR=<path> -P <this file>

if(NOT DEFINED DONKEY_CLI OR NOT DEFINED WORK_DIR OR NOT DEFINED BIN_A OR NOT DEFINED BIN_B
   OR NOT DEFINED TYPES_HDR)
  message(FATAL_ERROR "DONKEY_CLI, WORK_DIR, BIN_A, BIN_B and TYPES_HDR must be set")
endif()

set(DIR "${WORK_DIR}/project-annotations")
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
set(SRC_DB "${DIR}/src.db")
set(DST_DB "${DIR}/dst.db")
set(OTHER_DB "${DIR}/other.db")
set(OUT1 "${DIR}/export1.json")
set(OUT2 "${DIR}/export2.json")
set(OUT_DST "${DIR}/export_dst.json")
set(BAD_JSON "${DIR}/bad.json")

macro(run_ok description)
  execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "${description} failed (${rc}): ${out}${err}")
  endif()
endmacro()

macro(save_image db binary id_var)
  execute_process(COMMAND "${DONKEY_CLI}" project save "${db}" "${binary}" --json
                  RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "saving ${binary} into ${db} failed: ${out}${err}")
  endif()
  string(REGEX MATCH "\"image_id\": ([0-9]+)" _m "${out}")
  set(${id_var} "${CMAKE_MATCH_1}")
  if("${${id_var}}" STREQUAL "")
    message(FATAL_ERROR "could not extract image_id from: ${out}")
  endif()
endmacro()

save_image("${SRC_DB}" "${BIN_A}" SRC_ID)
save_image("${DST_DB}" "${BIN_A}" DST_ID)
save_image("${OTHER_DB}" "${BIN_B}" OTHER_ID)

execute_process(COMMAND "${DONKEY_CLI}" functions "${BIN_A}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE fn_json ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "listing functions failed: ${err}")
endif()
string(REGEX MATCH "\"address\": \"(0x[0-9a-f]+)\"" _m "${fn_json}")
set(FN_ADDR "${CMAKE_MATCH_1}")
if("${FN_ADDR}" STREQUAL "")
  message(FATAL_ERROR "no function address in: ${fn_json}")
endif()

run_ok("seed rename" "${DONKEY_CLI}" project rename "${SRC_DB}" "${SRC_ID}" "${FN_ADDR}" "portable_fn")
run_ok("seed comment" "${DONKEY_CLI}" project comment "${SRC_DB}" "${SRC_ID}" "${FN_ADDR}" "hello export")
run_ok("seed bookmark" "${DONKEY_CLI}" project bookmark "${SRC_DB}" "${SRC_ID}" "${FN_ADDR}" "mark")
run_ok("seed local name" "${DONKEY_CLI}" project local-name "${SRC_DB}" "${SRC_ID}" "${FN_ADDR}" "arg:0" "param0")
run_ok("seed types" "${DONKEY_CLI}" project type add "${SRC_DB}" "${TYPES_HDR}")
run_ok("seed prototype" "${DONKEY_CLI}" project type apply "${SRC_DB}" "${SRC_ID}" "${FN_ADDR}" "point_sum")

# Export twice and require byte-identical canonical JSON.
run_ok("export 1" "${DONKEY_CLI}" project export-annotations "${SRC_DB}" "${SRC_ID}" "${OUT1}" --json)
run_ok("export 2" "${DONKEY_CLI}" project export-annotations "${SRC_DB}" "${SRC_ID}" "${OUT2}")
file(READ "${OUT1}" JSON1)
file(READ "${OUT2}" JSON2)
if(NOT JSON1 STREQUAL JSON2)
  message(FATAL_ERROR "repeated export-annotations outputs differ")
endif()
if(NOT JSON1 MATCHES "\"schema\": \"donkey.annotations.v1\"")
  message(FATAL_ERROR "export missing donkey.annotations.v1 schema: ${JSON1}")
endif()

# Dry run writes nothing.
execute_process(COMMAND "${DONKEY_CLI}" project import-annotations "${DST_DB}" "${DST_ID}" "${OUT1}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE dry_json ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "dry-run import failed (${rc}): ${dry_json}${err}")
endif()
if(NOT dry_json MATCHES "\"applied\": false")
  message(FATAL_ERROR "dry-run must report applied:false: ${dry_json}")
endif()
execute_process(COMMAND "${DONKEY_CLI}" project annotations "${DST_DB}" "${DST_ID}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE before_ann ERROR_VARIABLE err)
if(NOT before_ann MATCHES "\"annotations\": \\[\\]")
  message(FATAL_ERROR "dry-run modified destination annotations: ${before_ann}")
endif()

# Apply imports everything losslessly.
execute_process(COMMAND "${DONKEY_CLI}" project import-annotations "${DST_DB}" "${DST_ID}" "${OUT1}" --apply --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE apply_json ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "apply import failed (${rc}): ${apply_json}${err}")
endif()
if(NOT apply_json MATCHES "\"applied\": true")
  message(FATAL_ERROR "apply must report applied:true: ${apply_json}")
endif()
run_ok("export dst" "${DONKEY_CLI}" project export-annotations "${DST_DB}" "${DST_ID}" "${OUT_DST}")
file(READ "${OUT_DST}" JSON_DST)
if(NOT JSON_DST STREQUAL JSON1)
  message(FATAL_ERROR "round-trip export differs:\nSRC:\n${JSON1}\nDST:\n${JSON_DST}")
endif()

# Re-import is idempotent (0 added, 0 conflicts).
execute_process(COMMAND "${DONKEY_CLI}" project import-annotations "${DST_DB}" "${DST_ID}" "${OUT1}" --apply --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE rerun_json ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "re-import failed (${rc}): ${rerun_json}${err}")
endif()
if(NOT rerun_json MATCHES "\"added\": 0, \"conflicts\": 0, \"rejected\": 0")
  message(FATAL_ERROR "re-import must be idempotent: ${rerun_json}")
endif()

# Conflicting rename is preserved and reported under conflicts.
run_ok("conflict rename" "${DONKEY_CLI}" project rename "${DST_DB}" "${DST_ID}" "${FN_ADDR}" "keep_dst")
execute_process(COMMAND "${DONKEY_CLI}" project import-annotations "${DST_DB}" "${DST_ID}" "${OUT1}" --apply --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE conflict_json ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "conflict import failed (${rc}): ${conflict_json}${err}")
endif()
if(NOT conflict_json MATCHES "\"conflicts\": 1")
  message(FATAL_ERROR "expected 1 conflict: ${conflict_json}")
endif()
execute_process(COMMAND "${DONKEY_CLI}" project annotations "${DST_DB}" "${DST_ID}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE after_ann ERROR_VARIABLE err)
if(NOT after_ann MATCHES "keep_dst")
  message(FATAL_ERROR "conflict overwrote existing rename: ${after_ann}")
endif()

# Wrong SHA-256 image is refused.
execute_process(COMMAND "${DONKEY_CLI}" project import-annotations "${OTHER_DB}" "${OTHER_ID}" "${OUT1}" --apply --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 1 OR NOT err MATCHES "interchange.sha256_mismatch")
  message(FATAL_ERROR "expected interchange.sha256_mismatch, got ${rc}: ${out}${err}")
endif()

# Empty (0-byte) input is refused cleanly without UB.
set(EMPTY_JSON "${DIR}/empty.json")
file(WRITE "${EMPTY_JSON}" "")
execute_process(COMMAND "${DONKEY_CLI}" project import-annotations "${DST_DB}" "${DST_ID}" "${EMPTY_JSON}" --apply
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 1)
  message(FATAL_ERROR "expected empty JSON refusal, got ${rc}: ${out}${err}")
endif()

# Malformed JSON is refused.
file(WRITE "${BAD_JSON}" "{not valid json")
execute_process(COMMAND "${DONKEY_CLI}" project import-annotations "${DST_DB}" "${DST_ID}" "${BAD_JSON}" --apply
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 1)
  message(FATAL_ERROR "expected malformed JSON refusal, got ${rc}: ${out}${err}")
endif()

message(STATUS "project annotations interchange CLI: ok")
