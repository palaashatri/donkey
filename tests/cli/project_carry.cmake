# `donkey-cli project carry` (G28-T2), driven over the corpus pair. Run as a script:
#   cmake -DDONKEY_CLI=<path> -DWORK_DIR=<dir> -DDIFF_V1=<path> -DDIFF_V2=<path>
#         -DTYPES_HDR=<path> -DMODE=<dry|apply|changed> -P <this file>
# Each case fails the script with a message when the behaviour is not what it should be.

if(NOT DEFINED DONKEY_CLI OR NOT DEFINED WORK_DIR OR NOT DEFINED DIFF_V1 OR NOT DEFINED DIFF_V2
   OR NOT DEFINED TYPES_HDR OR NOT DEFINED MODE)
  message(FATAL_ERROR "DONKEY_CLI, WORK_DIR, DIFF_V1, DIFF_V2, TYPES_HDR and MODE must be set")
endif()

set(DIR "${WORK_DIR}/project-carry-${MODE}")
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
set(DB "${DIR}/carry.db")

macro(run_ok description)
  execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "${description} failed (${rc}): ${out}${err}")
  endif()
endmacro()

macro(save_image binary id_var)
  execute_process(COMMAND "${DONKEY_CLI}" project save "${DB}" "${binary}" --json
                  RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "saving ${binary} failed: ${out}${err}")
  endif()
  string(REGEX MATCH "\"image_id\": ([0-9]+)" _m "${out}")
  set(${id_var} "${CMAKE_MATCH_1}")
endmacro()

save_image("${DIFF_V1}" OLD_ID)
if(MODE STREQUAL "changed")
  # The new image is saved from a copy, so the copy can be mutated afterwards.
  set(NEW_BIN "${DIR}/diff_v2_copy.bin")
  configure_file("${DIFF_V2}" "${NEW_BIN}" COPYONLY)
else()
  set(NEW_BIN "${DIFF_V2}")
endif()
save_image("${NEW_BIN}" NEW_ID)
if(OLD_ID EQUAL NEW_ID)
  message(FATAL_ERROR "the two images must have different ids, both are ${OLD_ID}")
endif()

# The designed pairs, read from the T1 diff of the same two files.
execute_process(COMMAND "${DONKEY_CLI}" diff "${DIFF_V1}" "${DIFF_V2}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE diff_json ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "diffing the corpus pair failed: ${err}")
endif()
macro(extract_pair name old_var new_var)
  string(REGEX MATCH "\"old_address\": \"(0x[0-9a-f]+)\", \"new_address\": \"(0x[0-9a-f]+)\"[^}]*\"old_name\": \"_?${name}\"" _m "${diff_json}")
  if("${CMAKE_MATCH_1}" STREQUAL "")
    message(FATAL_ERROR "no pair for ${name} in the diff output")
  endif()
  set(${old_var} "${CMAKE_MATCH_1}")
  set(${new_var} "${CMAKE_MATCH_2}")
endmacro()
extract_pair("diff_helper" HELPER_OLD HELPER_NEW)
extract_pair("diff_changed" CHANGED_OLD CHANGED_NEW)
string(REGEX MATCH "\"address\": \"(0x[0-9a-f]+)\", \"name\": \"_?diff_removed\"" _m "${diff_json}")
set(REMOVED_OLD "${CMAKE_MATCH_1}")
if("${REMOVED_OLD}" STREQUAL "")
  message(FATAL_ERROR "no removed diff_removed in the diff output")
endif()
math(EXPR HELPER_OLD_PLUS2 "${HELPER_OLD} + 2")
math(EXPR CHANGED_OLD_PLUS2 "${CHANGED_OLD} + 2")

# Seed the old image: a rename/comment/bookmark and an interior comment on the
# unchanged helper, a rename and an interior comment on the changed function,
# a rename on the removed function, a local name, and a prototype type.
run_ok("seed helper rename" "${DONKEY_CLI}" project rename "${DB}" "${OLD_ID}" "${HELPER_OLD}"
       "carried_helper")
run_ok("seed helper comment" "${DONKEY_CLI}" project comment "${DB}" "${OLD_ID}" "${HELPER_OLD}"
       "helper comment")
run_ok("seed helper bookmark" "${DONKEY_CLI}" project bookmark "${DB}" "${OLD_ID}" "${HELPER_OLD}"
       "helper mark")
run_ok("seed helper interior" "${DONKEY_CLI}" project comment "${DB}" "${OLD_ID}"
       "${HELPER_OLD_PLUS2}" "helper interior")
run_ok("seed changed rename" "${DONKEY_CLI}" project rename "${DB}" "${OLD_ID}" "${CHANGED_OLD}"
       "changed_renamed")
run_ok("seed changed interior" "${DONKEY_CLI}" project comment "${DB}" "${OLD_ID}"
       "${CHANGED_OLD_PLUS2}" "changed interior should not carry")
run_ok("seed removed rename" "${DONKEY_CLI}" project rename "${DB}" "${OLD_ID}" "${REMOVED_OLD}"
       "removed_name")
run_ok("seed local name" "${DONKEY_CLI}" project local-name "${DB}" "${OLD_ID}" "${HELPER_OLD}"
       "arg:0" "value")
run_ok("add types" "${DONKEY_CLI}" project type add "${DB}" "${TYPES_HDR}")
run_ok("seed prototype" "${DONKEY_CLI}" project type apply "${DB}" "${OLD_ID}" "${HELPER_OLD}"
       "point_sum")

if(MODE STREQUAL "changed")
  # Carrying an image onto itself is refused before anything is read or written.
  execute_process(COMMAND "${DONKEY_CLI}" project carry "${DB}" "${OLD_ID}" "${OLD_ID}" --json
                  RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT rc EQUAL 1 OR NOT err MATCHES "diff.same_image")
    message(FATAL_ERROR "carrying an image onto itself must fail with diff.same_image, got ${rc}: ${out}${err}")
  endif()
  # A file that changed after it was saved is refused, naming the file.
  file(APPEND "${NEW_BIN}" "x")
  execute_process(COMMAND "${DONKEY_CLI}" project carry "${DB}" "${OLD_ID}" "${NEW_ID}" --json
                  RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT rc EQUAL 1)
    message(FATAL_ERROR "a changed image must fail the carry with exit 1, got ${rc}: ${out}${err}")
  endif()
  if(NOT err MATCHES "project.image_changed")
    message(FATAL_ERROR "the refusal must be project.image_changed: ${err}")
  endif()
  message(STATUS "project carry refusals: ok")
  return()
endif()

# Existing user work on the new image's helper, to conflict with its rename.
if(MODE STREQUAL "apply")
  run_ok("seed new rename" "${DONKEY_CLI}" project rename "${DB}" "${NEW_ID}" "${HELPER_NEW}"
         "new helper name")
endif()

execute_process(COMMAND "${DONKEY_CLI}" project annotations "${DB}" "${NEW_ID}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE before_new ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "listing the new annotations failed: ${err}")
endif()

set(APPLY_FLAG "")
if(MODE STREQUAL "apply")
  set(APPLY_FLAG "--apply")
endif()
execute_process(COMMAND "${DONKEY_CLI}" project carry "${DB}" "${OLD_ID}" "${NEW_ID}"
                ${APPLY_FLAG} --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE carry_json ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "project carry (${MODE}) failed: ${out}${err}")
endif()

if(MODE STREQUAL "dry")
  if(NOT carry_json MATCHES "\"applied\": false")
    message(FATAL_ERROR "a dry run must report applied:false: ${carry_json}")
  endif()
  if(NOT carry_json MATCHES "\"rename\": \\{\"carried\": [1-9]")
    message(FATAL_ERROR "a dry run must report carried renames per kind: ${carry_json}")
  endif()
  if(NOT carry_json MATCHES "carried_helper" OR NOT carry_json MATCHES "removed_name")
    message(FATAL_ERROR "a dry run must list carried and skipped items: ${carry_json}")
  endif()
  if(NOT carry_json MATCHES "\"reason\": \"removed_function\"")
    message(FATAL_ERROR "the removed function's rename must be skipped as removed: ${carry_json}")
  endif()
  execute_process(COMMAND "${DONKEY_CLI}" project annotations "${DB}" "${NEW_ID}" --json
                  RESULT_VARIABLE rc OUTPUT_VARIABLE after_new ERROR_VARIABLE err)
  if(NOT after_new STREQUAL before_new)
    message(FATAL_ERROR "a dry run changed the new image's annotations:\nbefore: ${before_new}\nafter: ${after_new}")
  endif()
  message(STATUS "project carry dry run: ok")
  return()
endif()

# MODE=apply
if(NOT carry_json MATCHES "\"applied\": true")
  message(FATAL_ERROR "an apply must report applied:true: ${carry_json}")
endif()
if(NOT carry_json MATCHES "\"old_address\": \"${HELPER_OLD}\", \"new_address\": \"${HELPER_NEW}\", \"match_status\": \"identical\"")
  message(FATAL_ERROR "the helper rename must be carried as an identical pair: ${carry_json}")
endif()
if(NOT carry_json MATCHES "\"reason\": \"existing_user_annotation\"")
  message(FATAL_ERROR "the conflicting rename must be listed as a conflict: ${carry_json}")
endif()
if(NOT carry_json MATCHES "\"reason\": \"interior_of_non_identical_pair\"")
  message(FATAL_ERROR "the changed interior comment must be skipped: ${carry_json}")
endif()
if(NOT carry_json MATCHES "\"reason\": \"removed_function\"")
  message(FATAL_ERROR "the removed rename must be skipped: ${carry_json}")
endif()

execute_process(COMMAND "${DONKEY_CLI}" project annotations "${DB}" "${NEW_ID}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE ann_new ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "listing the new annotations failed: ${err}")
endif()
if(NOT ann_new MATCHES "new helper name")
  message(FATAL_ERROR "the new image's own rename was overwritten: ${ann_new}")
endif()
if(NOT ann_new MATCHES "helper comment" OR NOT ann_new MATCHES "helper mark"
   OR NOT ann_new MATCHES "helper interior" OR NOT ann_new MATCHES "changed_renamed")
  message(FATAL_ERROR "carried annotations are missing on the new image: ${ann_new}")
endif()
if(ann_new MATCHES "changed interior should not carry" OR ann_new MATCHES "removed_name")
  message(FATAL_ERROR "an annotation that must not carry is on the new image: ${ann_new}")
endif()

execute_process(COMMAND "${DONKEY_CLI}" project local-names "${DB}" "${NEW_ID}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE locals_new ERROR_VARIABLE err)
if(NOT locals_new MATCHES "\"function\": \"${HELPER_NEW}\", \"variable\": \"arg:0\", \"name\": \"value\"")
  message(FATAL_ERROR "the helper local name did not carry: ${locals_new}")
endif()

execute_process(COMMAND "${DONKEY_CLI}" project type applications "${DB}" "${NEW_ID}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE types_new ERROR_VARIABLE err)
if(NOT types_new MATCHES "\"address\": \"${HELPER_NEW}\", \"kind\": \"prototype\"")
  message(FATAL_ERROR "the helper prototype did not carry: ${types_new}")
endif()

# A re-apply leaves the project unchanged and keeps the conflict a conflict.
execute_process(COMMAND "${DONKEY_CLI}" project carry "${DB}" "${OLD_ID}" "${NEW_ID}" --apply
                --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE carry2_json ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "re-applying the carry failed: ${err}")
endif()
if(NOT carry2_json MATCHES "\"carried\": \\[\\]")
  message(FATAL_ERROR "a re-apply must carry nothing (already present): ${carry2_json}")
endif()
if(NOT carry2_json MATCHES "\"reason\": \"existing_user_annotation\"")
  message(FATAL_ERROR "the conflict must still be a conflict on re-apply: ${carry2_json}")
endif()
execute_process(COMMAND "${DONKEY_CLI}" project annotations "${DB}" "${NEW_ID}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE ann_new2 ERROR_VARIABLE err)
if(NOT ann_new2 STREQUAL ann_new)
  message(FATAL_ERROR "a re-apply changed the new image's annotations:\nbefore: ${ann_new}\nafter: ${ann_new2}")
endif()
message(STATUS "project carry apply: ok")
