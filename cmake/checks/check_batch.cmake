# Checks `donkey-cli batch` (G11-T3): a JSON array of requests runs in order in one session and
# prints one JSON array of responses. Notifications have no response; a malformed element gets its
# own error in place. A file that is not an array, or does not exist, fails with exit 1.
# The directory form (G31-T4) runs --before/--after around each file's analysis in sorted order
# and prints one object per file; a bad file or a failing script element is recorded per file and
# the batch continues, exiting 1. Writes need --project --allow-write.
# Inputs: DONKEY_CLI (the binary), FIXTURE (tiny-elf-x86_64), WORK_DIR.

if(NOT DONKEY_CLI OR NOT FIXTURE OR NOT WORK_DIR)
  message(FATAL_ERROR "check_batch: DONKEY_CLI, FIXTURE and WORK_DIR are required")
endif()

string(REPLACE "\\" "/" fixture_path "${FIXTURE}")
set(script "${WORK_DIR}/batch-script.json")
file(WRITE "${script}"
"[{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":{\"path\":\"${fixture_path}\"}},
{\"jsonrpc\":\"2.0\",\"method\":\"hello\"},
{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"callgraph\"},
\"not a request\",
{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"xrefs\",\"params\":{\"address\":\"0x400109\"}}]
")

execute_process(COMMAND "${DONKEY_CLI}" batch "${script}"
                OUTPUT_VARIABLE output
                ERROR_VARIABLE error
                RESULT_VARIABLE status)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "batch exited with ${status}: ${error}")
endif()

# string(JSON) fails the script when the output is not valid JSON.
string(JSON response_count LENGTH "${output}")
if(NOT response_count EQUAL 4)
  message(FATAL_ERROR "expected 4 responses (the notification has none), got ${response_count}:\n${output}")
endif()
string(JSON first_id GET "${output}" 0 "id")
string(JSON second_id GET "${output}" 1 "id")
string(JSON third_id_type TYPE "${output}" 2 "id")
string(JSON fourth_id GET "${output}" 3 "id")
if(NOT first_id EQUAL 1 OR NOT second_id EQUAL 2 OR NOT fourth_id EQUAL 3)
  message(FATAL_ERROR "responses are out of order: ${first_id}, ${second_id}, ${fourth_id}")
endif()
if(NOT third_id_type STREQUAL "NULL")
  message(FATAL_ERROR "the malformed element should answer with id null, got ${third_id_type}")
endif()
string(JSON bad_code GET "${output}" 2 "error" "code")
if(NOT bad_code EQUAL -32600)
  message(FATAL_ERROR "the malformed element should be invalid_request (-32600), got ${bad_code}")
endif()
string(JSON edge_count GET "${output}" 1 "result" "edge_count")
if(NOT edge_count EQUAL 1)
  message(FATAL_ERROR "callgraph after open found ${edge_count} edges, expected 1")
endif()

# A file that is not an array, and a file that does not exist, both fail with exit 1.
set(object_script "${WORK_DIR}/batch-object.json")
file(WRITE "${object_script}" "{}")
execute_process(COMMAND "${DONKEY_CLI}" batch "${object_script}"
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE object_status)
if(NOT object_status EQUAL 1)
  message(FATAL_ERROR "a script that is not an array should exit 1, got ${object_status}")
endif()
execute_process(COMMAND "${DONKEY_CLI}" batch "${WORK_DIR}/does-not-exist.json"
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE missing_status)
if(NOT missing_status EQUAL 1)
  message(FATAL_ERROR "a missing script should exit 1, got ${missing_status}")
endif()

# Directory form: three copies of the fixture (one nested), visited in sorted path order.
# Before runs after `open` but before the forced analysis (`hello`, `info`, and a silent
# notification); after runs `functions` and `decompile` against the analysed image.
set(batch_dir "${WORK_DIR}/batch-dir")
file(REMOVE_RECURSE "${batch_dir}")
file(MAKE_DIRECTORY "${batch_dir}/sub")
configure_file("${FIXTURE}" "${batch_dir}/a-first" COPYONLY)
configure_file("${FIXTURE}" "${batch_dir}/b-second" COPYONLY)
configure_file("${FIXTURE}" "${batch_dir}/sub/c-third" COPYONLY)
set(before_script "${WORK_DIR}/batch-before.json")
file(WRITE "${before_script}"
"[{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"hello\"},
 {\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"info\"},
 {\"jsonrpc\":\"2.0\",\"method\":\"hello\"}]
")
set(after_script "${WORK_DIR}/batch-after.json")
file(WRITE "${after_script}"
"[{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"functions\"},
 {\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"decompile\",\"params\":{\"address\":\"0x400100\"}}]
")
execute_process(COMMAND "${DONKEY_CLI}" batch "${batch_dir}"
                --before "${before_script}" --after "${after_script}"
                OUTPUT_VARIABLE output ERROR_VARIABLE error RESULT_VARIABLE status)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "directory batch exited with ${status}: ${error}")
endif()
string(JSON entry_count LENGTH "${output}")
if(NOT entry_count EQUAL 3)
  message(FATAL_ERROR "expected 3 per-file objects, got ${entry_count}:\n${output}")
endif()
foreach(index RANGE 0 2)
  string(JSON entry_path GET "${output}" ${index} "path")
  string(REPLACE "\\" "/" entry_path "${entry_path}")
  string(JSON entry_error_type TYPE "${output}" ${index} "error")
  string(JSON entry_sha GET "${output}" ${index} "sha256")
  string(LENGTH "${entry_sha}" sha_length)
  string(JSON before_count LENGTH "${output}" ${index} "before")
  string(JSON after_count LENGTH "${output}" ${index} "after")
  string(JSON hello_protocol GET "${output}" ${index} "before" 0 "result" "protocol")
  string(JSON info_format GET "${output}" ${index} "before" 1 "result" "format")
  string(JSON function_count GET "${output}" ${index} "after" 0 "result" "count")
  string(JSON decompiled_name GET "${output}" ${index} "after" 1 "result" "name")
  string(JSON pseudocode_type TYPE "${output}" ${index} "after" 1 "result" "pseudocode")
  if(NOT entry_error_type STREQUAL "NULL" OR NOT sha_length EQUAL 64
     OR NOT before_count EQUAL 2 OR NOT after_count EQUAL 2
     OR NOT hello_protocol STREQUAL "donkey.rpc.v1" OR NOT info_format STREQUAL "ELF"
     OR NOT function_count EQUAL 2 OR NOT decompiled_name STREQUAL "_start"
     OR NOT pseudocode_type STREQUAL "STRING")
    message(FATAL_ERROR
      "entry ${index} (${entry_path}) is wrong (sha length ${sha_length}, before ${before_count}, "
      "after ${after_count}, protocol ${hello_protocol}, format ${info_format}, functions "
      "${function_count}, name ${decompiled_name}, pseudocode ${pseudocode_type}):\n${output}")
  endif()
endforeach()
string(JSON path0 GET "${output}" 0 "path")
string(JSON path1 GET "${output}" 1 "path")
string(JSON path2 GET "${output}" 2 "path")
string(REPLACE "\\" "/" path0 "${path0}")
string(REPLACE "\\" "/" path1 "${path1}")
string(REPLACE "\\" "/" path2 "${path2}")
string(FIND "${path0}" "a-first" pos0)
string(FIND "${path1}" "b-second" pos1)
string(FIND "${path2}" "sub/c-third" pos2)
if(pos0 EQUAL -1 OR pos1 EQUAL -1 OR pos2 EQUAL -1)
  message(FATAL_ERROR "directory batch is not in sorted path order: ${path0}, ${path1}, ${path2}")
endif()

# A bad file (an empty one, which the loader refuses) is recorded and the batch continues:
# the third file is still analysed, the batch exits 1, and only the bad entry carries an error.
set(bad_dir "${WORK_DIR}/batch-bad-dir")
file(REMOVE_RECURSE "${bad_dir}")
file(MAKE_DIRECTORY "${bad_dir}")
configure_file("${FIXTURE}" "${bad_dir}/a-good" COPYONLY)
file(WRITE "${bad_dir}/b-empty" "")
configure_file("${FIXTURE}" "${bad_dir}/c-good" COPYONLY)
execute_process(COMMAND "${DONKEY_CLI}" batch "${bad_dir}"
                --before "${before_script}" --after "${after_script}"
                OUTPUT_VARIABLE output ERROR_VARIABLE error RESULT_VARIABLE status)
if(NOT status EQUAL 1)
  message(FATAL_ERROR "batch with a bad file should exit 1, got ${status}: ${error}")
endif()
string(JSON entry_count LENGTH "${output}")
if(NOT entry_count EQUAL 3)
  message(FATAL_ERROR "expected 3 per-file objects despite the bad file, got ${entry_count}:\n${output}")
endif()
string(JSON bad_code GET "${output}" 1 "error" "code")
string(JSON bad_message GET "${output}" 1 "error" "message")
string(JSON bad_before LENGTH "${output}" 1 "before")
string(JSON bad_after LENGTH "${output}" 1 "after")
string(JSON bad_sha GET "${output}" 1 "sha256")
string(JSON good_error_type TYPE "${output}" 2 "error")
string(JSON good_functions GET "${output}" 2 "after" 0 "result" "count")
string(FIND "${bad_message}" "image.empty_file" bad_pos)
if(NOT bad_code STREQUAL "rpc.open_failed" OR bad_pos EQUAL -1
   OR NOT bad_before EQUAL 0 OR NOT bad_after EQUAL 0 OR NOT bad_sha STREQUAL ""
   OR NOT good_error_type STREQUAL "NULL" OR NOT good_functions EQUAL 2)
  message(FATAL_ERROR
    "the bad file was not recorded-and-continued (code ${bad_code}, message ${bad_message}, "
    "before ${bad_before}, after ${bad_after}, sha '${bad_sha}', next-file functions "
    "${good_functions}):\n${output}")
endif()

# A script error does not abort anything either: a rename without --project --allow-write is
# refused per file (recorded as the entry error and in the after response), the request after it
# still runs, the next file still runs, and the batch exits 1.
set(after_write_script "${WORK_DIR}/batch-after-write.json")
file(WRITE "${after_write_script}"
"[{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"rename\",\"params\":{\"address\":\"0x400109\",\"text\":\"batch_nope\"}},
 {\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"functions\"}]
")
execute_process(COMMAND "${DONKEY_CLI}" batch "${batch_dir}"
                --before "${before_script}" --after "${after_write_script}"
                OUTPUT_VARIABLE output ERROR_VARIABLE error RESULT_VARIABLE status)
if(NOT status EQUAL 1)
  message(FATAL_ERROR "batch with a refused write should exit 1, got ${status}: ${error}")
endif()
foreach(index RANGE 0 2)
  string(JSON entry_code GET "${output}" ${index} "error" "code")
  string(JSON write_code GET "${output}" ${index} "after" 0 "error" "data" "donkey_code")
  string(JSON later_functions GET "${output}" ${index} "after" 1 "result" "count")
  if(NOT entry_code STREQUAL "rpc.write_disabled"
     OR NOT write_code STREQUAL "rpc.write_disabled" OR NOT later_functions EQUAL 2)
    message(FATAL_ERROR
      "entry ${index} should record rpc.write_disabled and continue (entry code ${entry_code}, "
      "write code ${write_code}, later functions ${later_functions}):\n${output}")
  endif()
endforeach()

# With --project --allow-write the same rename persists: it is the functions result of every
# (identical) file, and it reads back from the project database afterwards.
set(batch_db "${WORK_DIR}/batch-project.db")
file(REMOVE "${batch_db}" "${batch_db}-wal" "${batch_db}-shm")
execute_process(COMMAND "${DONKEY_CLI}" project save "${batch_db}" "${batch_dir}/a-first" --json
                OUTPUT_QUIET RESULT_VARIABLE save_status)
if(NOT save_status EQUAL 0)
  message(FATAL_ERROR "batch project save exited with ${save_status}")
endif()
set(after_rename_script "${WORK_DIR}/batch-after-rename.json")
file(WRITE "${after_rename_script}"
"[{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"rename\",\"params\":{\"address\":\"0x400109\",\"text\":\"batch_renamed\"}},
 {\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"functions\"}]
")
execute_process(COMMAND "${DONKEY_CLI}" batch "${batch_dir}"
                --before "${before_script}" --after "${after_rename_script}"
                --project "${batch_db}" --allow-write
                OUTPUT_VARIABLE output ERROR_VARIABLE error RESULT_VARIABLE status)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "directory batch with writes exited with ${status}: ${error}")
endif()
string(JSON entry_error_type TYPE "${output}" 0 "error")
string(JSON rename_text GET "${output}" 0 "after" 0 "result" "text")
string(JSON renamed_name GET "${output}" 0 "after" 1 "result" "functions" 1 "name")
string(JSON last_error_type TYPE "${output}" 2 "error")
if(NOT entry_error_type STREQUAL "NULL" OR NOT last_error_type STREQUAL "NULL"
   OR NOT rename_text STREQUAL "batch_renamed" OR NOT renamed_name STREQUAL "batch_renamed")
  message(FATAL_ERROR
    "the persisted rename should run clean and show in functions (errors ${entry_error_type}/"
    "${last_error_type}, rename text ${rename_text}, function name ${renamed_name}):\n${output}")
endif()
execute_process(COMMAND "${DONKEY_CLI}" project annotations "${batch_db}" 1 --json
                OUTPUT_VARIABLE stored RESULT_VARIABLE stored_status)
if(NOT stored_status EQUAL 0)
  message(FATAL_ERROR "project annotations (batch) exited with ${stored_status}")
endif()
string(FIND "${stored}" "batch_renamed" stored_pos)
if(stored_pos EQUAL -1)
  message(FATAL_ERROR "the batch rename did not persist:\n${stored}")
endif()

# Usage and shape: a directory needs both scripts and --allow-write needs --project (exit 2);
# a missing directory and an empty one are operational (exit 1, and a clean empty array).
execute_process(COMMAND "${DONKEY_CLI}" batch "${batch_dir}" --before "${before_script}"
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE missing_after_status)
if(NOT missing_after_status EQUAL 2)
  message(FATAL_ERROR "a directory batch without --after should exit 2, got ${missing_after_status}")
endif()
execute_process(COMMAND "${DONKEY_CLI}" batch "${batch_dir}"
                --before "${before_script}" --after "${after_script}" --allow-write
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE no_project_status)
if(NOT no_project_status EQUAL 2)
  message(FATAL_ERROR "--allow-write without --project should exit 2, got ${no_project_status}")
endif()
execute_process(COMMAND "${DONKEY_CLI}" batch "${WORK_DIR}/no-such-batch-dir"
                --before "${before_script}" --after "${after_script}"
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE missing_dir_status)
if(NOT missing_dir_status EQUAL 1)
  message(FATAL_ERROR "a missing batch directory should exit 1, got ${missing_dir_status}")
endif()
set(empty_dir "${WORK_DIR}/batch-empty-dir")
file(REMOVE_RECURSE "${empty_dir}")
file(MAKE_DIRECTORY "${empty_dir}")
execute_process(COMMAND "${DONKEY_CLI}" batch "${empty_dir}"
                --before "${before_script}" --after "${after_script}"
                OUTPUT_VARIABLE output ERROR_VARIABLE error RESULT_VARIABLE status)
string(JSON empty_count LENGTH "${output}")
if(NOT status EQUAL 0 OR NOT empty_count EQUAL 0)
  message(FATAL_ERROR "an empty directory batch should exit 0 with an empty array, got ${status} "
    "and ${empty_count} entries: ${error}")
endif()

message(STATUS "batch: 4 ordered responses, notification silent, bad inputs exit 1; directory "
  "form: sorted before/after per file, bad file and refused write recorded and continued, "
  "persisted write reads back")
