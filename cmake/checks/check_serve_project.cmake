# Checks `donkey-cli serve --project` end to end (G11-T1, G11-T2, G31-T1): decompile and
# annotations.list with a project, the write methods only with --allow-write, writes that persist
# to the database (read back with `donkey-cli project annotations`), the refusals without a
# project, and the G31-T1 coverage methods (make code/data/string, undefine, function edits,
# local renames, bookmarks, bytes, patches, searches, type read-backs and analyze) with their
# in-session effect on later reads.
# Inputs: DONKEY_CLI (the binary), FIXTURE (tiny-elf-x86_64), LOCAL_FIXTURE (names/add_three),
# UTF16_FIXTURE (utf16/utf16), WORK_DIR.

if(NOT DONKEY_CLI OR NOT FIXTURE OR NOT LOCAL_FIXTURE OR NOT UTF16_FIXTURE OR NOT WORK_DIR)
  message(FATAL_ERROR "check_serve_project: DONKEY_CLI, FIXTURE, LOCAL_FIXTURE, UTF16_FIXTURE and WORK_DIR are required")
endif()

# Passes when one response line contains every fragment (literal text, not a pattern).
function(expect_response output)
  string(REPLACE ";" " " cleaned "${output}")
  string(REPLACE "\n" ";" response_lines "${cleaned}")
  foreach(response IN LISTS response_lines)
    set(every TRUE)
    foreach(fragment IN LISTS ARGN)
      string(FIND "${response}" "${fragment}" position)
      if(position EQUAL -1)
        set(every FALSE)
      endif()
    endforeach()
    if(every)
      return()
    endif()
  endforeach()
  message(FATAL_ERROR "no response line contains all of: ${ARGN}\n${output}")
endfunction()

string(REPLACE "\\" "/" fixture_path "${FIXTURE}")
set(database "${WORK_DIR}/serve-project.db")
file(REMOVE "${database}" "${database}-wal" "${database}-shm")

execute_process(COMMAND "${DONKEY_CLI}" project save "${database}" "${fixture_path}" --json
                OUTPUT_QUIET RESULT_VARIABLE save_status)
if(NOT save_status EQUAL 0)
  message(FATAL_ERROR "project save exited with ${save_status}")
endif()

# With a project and --allow-write: decompile, list, write, list again, and a refused type.
set(requests_file "${WORK_DIR}/serve-project-writes.jsonl")
file(WRITE "${requests_file}"
"{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":{\"path\":\"${fixture_path}\"}}
{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"decompile\",\"params\":{\"address\":\"0x400100\"}}
{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"decompile\",\"params\":{\"address\":\"0x400101\"}}
{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"annotations.list\"}
{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"rename\",\"params\":{\"address\":\"0x400109\",\"text\":\"helper\"}}
{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"comment\",\"params\":{\"address\":\"0x400109\",\"text\":\"a note\"}}
{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"annotations.list\"}
{\"jsonrpc\":\"2.0\",\"id\":8,\"method\":\"type.apply\",\"params\":{\"address\":\"0x400100\",\"type_id\":999}}
")
execute_process(COMMAND "${DONKEY_CLI}" serve --project "${database}" --allow-write
                INPUT_FILE "${requests_file}"
                OUTPUT_VARIABLE output
                ERROR_VARIABLE error
                RESULT_VARIABLE status)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "serve --project exited with ${status}: ${error}")
endif()
expect_response("${output}" "\"id\": 2" "\"name\": \"_start\"" "\"pseudocode\"")
expect_response("${output}" "\"id\": 3" "\"error\"" "rpc.unknown_function")
expect_response("${output}" "\"id\": 4" "\"count\": 0")
expect_response("${output}" "\"id\": 5" "\"method\": \"rename\"" "\"text\": \"helper\"")
expect_response("${output}" "\"id\": 6" "\"method\": \"comment\"" "\"text\": \"a note\"")
expect_response("${output}" "\"id\": 7" "\"kind\": \"rename\"" "\"text\": \"helper\"" "\"kind\": \"comment\"" "\"text\": \"a note\"")
expect_response("${output}" "\"id\": 8" "\"error\"" "project.type_not_found")

# The writes are in the database, not only in the server's memory.
execute_process(COMMAND "${DONKEY_CLI}" project annotations "${database}" 1 --json
                OUTPUT_VARIABLE stored RESULT_VARIABLE stored_status)
if(NOT stored_status EQUAL 0)
  message(FATAL_ERROR "project annotations exited with ${stored_status}")
endif()
string(FIND "${stored}" "helper" stored_rename)
string(FIND "${stored}" "a note" stored_comment)
if(stored_rename EQUAL -1 OR stored_comment EQUAL -1)
  message(FATAL_ERROR "the writes did not persist:\n${stored}")
endif()

# With a project but without --allow-write: reads work, writes are refused.
set(read_only "${WORK_DIR}/serve-project-readonly.jsonl")
file(WRITE "${read_only}"
"{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":{\"path\":\"${fixture_path}\"}}
{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"annotations.list\"}
{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"rename\",\"params\":{\"address\":\"0x400109\",\"text\":\"other\"}}
{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"make_code\",\"params\":{\"address\":\"0x400104\"}}
{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"patch.stage\",\"params\":{\"address\":\"0x400100\",\"replacement\":\"90\"}}
{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"local_type\",\"params\":{\"address\":\"0x400100\",\"variable\":\"arg:0\",\"type\":\"int\"}}
")
execute_process(COMMAND "${DONKEY_CLI}" serve --project "${database}"
                INPUT_FILE "${read_only}"
                OUTPUT_VARIABLE output RESULT_VARIABLE status)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "read-only serve exited with ${status}")
endif()
expect_response("${output}" "\"id\": 2" "\"text\": \"helper\"")
expect_response("${output}" "\"id\": 3" "rpc.write_disabled" "--allow-write was not given")
expect_response("${output}" "\"id\": 4" "rpc.write_disabled" "--allow-write was not given")
expect_response("${output}" "\"id\": 5" "rpc.write_disabled" "--allow-write was not given")
expect_response("${output}" "\"id\": 6" "rpc.write_disabled" "--allow-write was not given")

# Without a project: annotations.list says it needs one, and --allow-write without --project is a
# usage error.
set(no_project "${WORK_DIR}/serve-no-project.jsonl")
file(WRITE "${no_project}"
"{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":{\"path\":\"${fixture_path}\"}}
{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"annotations.list\"}
")
execute_process(COMMAND "${DONKEY_CLI}" serve
                INPUT_FILE "${no_project}"
                OUTPUT_VARIABLE output RESULT_VARIABLE status)
expect_response("${output}" "\"id\": 2" "rpc.no_project")
execute_process(COMMAND "${DONKEY_CLI}" serve --allow-write
                OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE usage_status)
if(NOT usage_status EQUAL 2)
  message(FATAL_ERROR "--allow-write without --project should exit 2, got ${usage_status}")
endif()

# G31-T1 coverage, on a fresh project: every new method, each write's effect on later reads in
# the same session (the cached analysis must not serve stale answers), and the refusals.
set(coverage_db "${WORK_DIR}/serve-coverage.db")
file(REMOVE "${coverage_db}" "${coverage_db}-wal" "${coverage_db}-shm")
execute_process(COMMAND "${DONKEY_CLI}" project save "${coverage_db}" "${fixture_path}" --json
                OUTPUT_QUIET RESULT_VARIABLE save_status)
if(NOT save_status EQUAL 0)
  message(FATAL_ERROR "coverage project save exited with ${save_status}")
endif()
set(coverage_types "${WORK_DIR}/serve-coverage.h")
file(WRITE "${coverage_types}" "long long point_sum(int value);\n")
execute_process(COMMAND "${DONKEY_CLI}" project type add "${coverage_db}" "${coverage_types}"
                OUTPUT_QUIET RESULT_VARIABLE type_status)
if(NOT type_status EQUAL 0)
  message(FATAL_ERROR "project type add exited with ${type_status}")
endif()
execute_process(COMMAND "${DONKEY_CLI}" project type apply "${coverage_db}" 1 0x400100 point_sum --json
                OUTPUT_QUIET RESULT_VARIABLE type_status)
if(NOT type_status EQUAL 0)
  message(FATAL_ERROR "project type apply exited with ${type_status}")
endif()
string(REPLACE "\\" "/" patched_path "${WORK_DIR}/serve-coverage-patched.bin")
file(REMOVE "${patched_path}")

set(coverage "${WORK_DIR}/serve-coverage.jsonl")
file(WRITE "${coverage}"
"{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":{\"path\":\"${fixture_path}\"}}
{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"hello\"}
{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"functions\"}
{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"analyze\"}
{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"make_code\",\"params\":{\"address\":\"0x400104\"}}
{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"functions\"}
{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"undefine\",\"params\":{\"address\":\"0x400104\"}}
{\"jsonrpc\":\"2.0\",\"id\":8,\"method\":\"functions\"}
{\"jsonrpc\":\"2.0\",\"id\":9,\"method\":\"disasm\",\"params\":{\"address\":\"0x400104\",\"count\":1}}
{\"jsonrpc\":\"2.0\",\"id\":10,\"method\":\"undefine\",\"params\":{\"address\":\"0x400104\"}}
{\"jsonrpc\":\"2.0\",\"id\":11,\"method\":\"disasm\",\"params\":{\"address\":\"0x400104\",\"count\":1}}
{\"jsonrpc\":\"2.0\",\"id\":12,\"method\":\"undefine\",\"params\":{\"address\":\"0x400104\"}}
{\"jsonrpc\":\"2.0\",\"id\":13,\"method\":\"disasm\",\"params\":{\"address\":\"0x400104\",\"count\":1}}
{\"jsonrpc\":\"2.0\",\"id\":14,\"method\":\"make_data\",\"params\":{\"address\":\"0x400180\",\"text\":\"bogus\"}}
{\"jsonrpc\":\"2.0\",\"id\":15,\"method\":\"make_data\",\"params\":{\"address\":\"0x400180\",\"text\":\"string:12\"}}
{\"jsonrpc\":\"2.0\",\"id\":16,\"method\":\"define_string\",\"params\":{\"address\":\"0x400180\"}}
{\"jsonrpc\":\"2.0\",\"id\":17,\"method\":\"bookmark\",\"params\":{\"address\":\"0x400100\",\"text\":\"entry point\"}}
{\"jsonrpc\":\"2.0\",\"id\":18,\"method\":\"bookmark\",\"params\":{\"address\":\"0x400100\",\"text\":\"\"}}
{\"jsonrpc\":\"2.0\",\"id\":19,\"method\":\"annotations.list\"}
{\"jsonrpc\":\"2.0\",\"id\":20,\"method\":\"function_edit\",\"params\":{\"address\":\"0x400104\",\"action\":\"define\"}}
{\"jsonrpc\":\"2.0\",\"id\":21,\"method\":\"functions\"}
{\"jsonrpc\":\"2.0\",\"id\":22,\"method\":\"function_edit\",\"params\":{\"address\":\"0x400104\",\"action\":\"clear\"}}
{\"jsonrpc\":\"2.0\",\"id\":23,\"method\":\"functions\"}
{\"jsonrpc\":\"2.0\",\"id\":24,\"method\":\"function_edit\",\"params\":{\"address\":\"0x400104\",\"action\":\"bogus\"}}
{\"jsonrpc\":\"2.0\",\"id\":25,\"method\":\"rename\",\"params\":{\"address\":\"0x400109\",\"text\":\"helper\"}}
{\"jsonrpc\":\"2.0\",\"id\":26,\"method\":\"functions\"}
{\"jsonrpc\":\"2.0\",\"id\":27,\"method\":\"decompile\",\"params\":{\"address\":\"0x400109\"}}
{\"jsonrpc\":\"2.0\",\"id\":28,\"method\":\"bytes\",\"params\":{\"address\":\"0x400100\",\"count\":4}}
{\"jsonrpc\":\"2.0\",\"id\":29,\"method\":\"search.bytes\",\"params\":{\"pattern\":\"68 65 6c 6c 6f\"}}
{\"jsonrpc\":\"2.0\",\"id\":30,\"method\":\"search.immediate\",\"params\":{\"value\":\"0x400109\"}}
{\"jsonrpc\":\"2.0\",\"id\":31,\"method\":\"search.text\",\"params\":{\"pattern\":\"^call\"}}
{\"jsonrpc\":\"2.0\",\"id\":32,\"method\":\"search.text\",\"params\":{\"pattern\":\"[\"}}
{\"jsonrpc\":\"2.0\",\"id\":33,\"method\":\"types.list\"}
{\"jsonrpc\":\"2.0\",\"id\":34,\"method\":\"type.applications\",\"params\":{\"address\":\"0x400100\"}}
{\"jsonrpc\":\"2.0\",\"id\":35,\"method\":\"type.apply\",\"params\":{\"address\":\"0x400100\",\"type_id\":0}}
{\"jsonrpc\":\"2.0\",\"id\":36,\"method\":\"type.applications\",\"params\":{\"address\":\"0x400100\"}}
{\"jsonrpc\":\"2.0\",\"id\":37,\"method\":\"patch.stage\",\"params\":{\"address\":\"0x400100\",\"replacement\":\"90\"}}
{\"jsonrpc\":\"2.0\",\"id\":38,\"method\":\"patch.stage\",\"params\":{\"address\":\"0x400101\",\"original\":\"00\",\"replacement\":\"90\"}}
{\"jsonrpc\":\"2.0\",\"id\":39,\"method\":\"patch.list\"}
{\"jsonrpc\":\"2.0\",\"id\":40,\"method\":\"patch.export\",\"params\":{\"path\":\"${fixture_path}\"}}
{\"jsonrpc\":\"2.0\",\"id\":41,\"method\":\"patch.export\",\"params\":{\"path\":\"${patched_path}\"}}
{\"jsonrpc\":\"2.0\",\"id\":42,\"method\":\"ui.navigate\",\"params\":{\"address\":\"0x400100\"}}
{\"jsonrpc\":\"2.0\",\"id\":43,\"method\":\"debug.launch\"}
")
execute_process(COMMAND "${DONKEY_CLI}" serve --project "${coverage_db}" --allow-write
                INPUT_FILE "${coverage}"
                OUTPUT_VARIABLE output
                ERROR_VARIABLE error
                RESULT_VARIABLE status)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "coverage serve exited with ${status}: ${error}")
endif()
expect_response("${output}" "\"id\": 2" "\"writes\": \"enabled\"" "\"make_code\"" "\"patch.stage\"" "\"analyze\"")
expect_response("${output}" "\"id\": 3" "\"count\": 2" "\"name\": \"_start\"")
expect_response("${output}" "\"id\": 4" "\"status\": \"Complete\"" "\"functions\": 2")
expect_response("${output}" "\"id\": 5" "\"method\": \"make_code\"" "\"text\": \"code\"")
expect_response("${output}" "\"id\": 6" "\"count\": 3" "\"address\": \"0x400104\"")
expect_response("${output}" "\"id\": 7" "\"method\": \"undefine\"" "\"kind\": \"code\"" "\"text\": \"\"")
expect_response("${output}" "\"id\": 8" "\"count\": 2")
expect_response("${output}" "\"id\": 9" "\"bytes\": \"e800000000\"")
expect_response("${output}" "\"id\": 10" "\"method\": \"undefine\"" "\"kind\": \"data\"" "\"text\": \"0:5\"")
expect_response("${output}" "\"id\": 11" "\"error\"" "rpc.not_found")
expect_response("${output}" "\"id\": 12" "\"method\": \"undefine\"" "\"kind\": \"data\"" "\"text\": \"\"")
expect_response("${output}" "\"id\": 13" "\"bytes\": \"e800000000\"")
expect_response("${output}" "\"id\": 14" "\"error\"" "rpc.invalid_params")
expect_response("${output}" "\"id\": 15" "\"method\": \"make_data\"" "\"text\": \"string:12\"")
expect_response("${output}" "\"id\": 16" "\"method\": \"define_string\"" "\"text\": \"string:12\"")
expect_response("${output}" "\"id\": 19" "\"count\": 1" "\"kind\": \"data\"" "\"text\": \"string:12\"")
expect_response("${output}" "\"id\": 20" "\"method\": \"function_edit\"" "\"action\": \"define\"")
expect_response("${output}" "\"id\": 21" "\"count\": 3" "\"address\": \"0x400104\"")
expect_response("${output}" "\"id\": 23" "\"count\": 2")
expect_response("${output}" "\"id\": 24" "\"error\"" "rpc.invalid_params")
expect_response("${output}" "\"id\": 26" "\"name\": \"helper\"" "\"address\": \"0x400109\"")
expect_response("${output}" "\"id\": 27" "\"name\": \"helper\"" "\"pseudocode\"")
expect_response("${output}" "\"id\": 28" "\"file_offset\": 256" "\"hex\": \"554889e5\"")
expect_response("${output}" "\"id\": 29" "\"addresses\": [\"0x400180\"]")
expect_response("${output}" "\"id\": 30" "\"addresses\": [\"0x400104\"]")
expect_response("${output}" "\"id\": 31" "\"addresses\": [\"0x400104\"]")
expect_response("${output}" "\"id\": 32" "\"error\"" "search.regex")
expect_response("${output}" "\"id\": 33" "\"count\": 3" "\"name\": \"point_sum\"" "\"kind\": \"function\"")
expect_response("${output}" "\"id\": 34" "\"count\": 1" "\"kind\": \"prototype\"")
expect_response("${output}" "\"id\": 35" "\"type_id\": 0")
expect_response("${output}" "\"id\": 36" "\"count\": 0" "\"applications\": []")
expect_response("${output}" "\"id\": 37" "\"method\": \"patch.stage\"" "\"applied\": true")
expect_response("${output}" "\"id\": 38" "\"error\"" "rpc.patch_failed" "patch.original_bytes_mismatch")
expect_response("${output}" "\"id\": 39" "\"count\": 1" "\"applied\": true")
expect_response("${output}" "\"id\": 40" "\"error\"" "rpc.patch_failed" "patch.refuse_overwrite_source")
expect_response("${output}" "\"id\": 41" "\"method\": \"patch.export\"" "\"bytes_written\": 1152")
expect_response("${output}" "\"id\": 42" "\"error\"" "rpc.method_not_found" "ui.navigate")
expect_response("${output}" "\"id\": 43" "\"error\"" "rpc.method_not_found" "debug.launch")

# The export wrote only the new file: its first code byte is the replacement, the fixture's is not.
file(SIZE "${patched_path}" patched_size)
if(NOT patched_size EQUAL 1152)
  message(FATAL_ERROR "patched export has size ${patched_size}, expected 1152")
endif()
file(READ "${patched_path}" patched_byte OFFSET 256 LIMIT 1 HEX)
string(TOLOWER "${patched_byte}" patched_byte)
if(NOT patched_byte STREQUAL "90")
  message(FATAL_ERROR "patched export byte at 256 is '${patched_byte}', expected '90'")
endif()
file(READ "${fixture_path}" source_byte OFFSET 256 LIMIT 1 HEX)
string(TOLOWER "${source_byte}" source_byte)
if(NOT source_byte STREQUAL "55")
  message(FATAL_ERROR "the fixture changed: byte at 256 is '${source_byte}', expected '55'")
endif()

# The coverage writes persist outside the session too.
execute_process(COMMAND "${DONKEY_CLI}" project annotations "${coverage_db}" 1 --json
                OUTPUT_VARIABLE stored RESULT_VARIABLE stored_status)
if(NOT stored_status EQUAL 0)
  message(FATAL_ERROR "project annotations (coverage) exited with ${stored_status}")
endif()
string(FIND "${stored}" "helper" stored_helper)
string(FIND "${stored}" "string:12" stored_string)
if(stored_helper EQUAL -1 OR stored_string EQUAL -1)
  message(FATAL_ERROR "the coverage writes did not persist:\n${stored}")
endif()

# Local renames (G31-T1): a keyword and a bad key refuse, a good name shows in decompile.
string(REPLACE "\\" "/" local_path "${LOCAL_FIXTURE}")
set(local_db "${WORK_DIR}/serve-local.db")
file(REMOVE "${local_db}" "${local_db}-wal" "${local_db}-shm")
execute_process(COMMAND "${DONKEY_CLI}" project save "${local_db}" "${local_path}" --json
                OUTPUT_QUIET RESULT_VARIABLE save_status)
if(NOT save_status EQUAL 0)
  message(FATAL_ERROR "local-names project save exited with ${save_status}")
endif()
set(local_requests "${WORK_DIR}/serve-local.jsonl")
file(WRITE "${local_requests}"
"{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":{\"path\":\"${local_path}\"}}
{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"local_rename\",\"params\":{\"function\":\"0x401120\",\"variable\":\"arg:0\",\"name\":\"int\"}}
{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"local_rename\",\"params\":{\"function\":\"0x401120\",\"variable\":\"local:1\",\"name\":\"value\"}}
{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"local_rename\",\"params\":{\"function\":\"0x401120\",\"variable\":\"arg:0\",\"name\":\"value\"}}
{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"decompile\",\"params\":{\"address\":\"0x401120\"}}
{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"local_type\",\"params\":{\"address\":\"0x401120\",\"variable\":\"arg:0\",\"type\":\"char *\"}}
{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"local_types.list\"}
{\"jsonrpc\":\"2.0\",\"id\":8,\"method\":\"local_type\",\"params\":{\"address\":\"0x401120\",\"variable\":\"arg:0\",\"type\":\"nosuchtype *\"}}
{\"jsonrpc\":\"2.0\",\"id\":9,\"method\":\"decompile\",\"params\":{\"address\":\"0x401120\"}}
")
execute_process(COMMAND "${DONKEY_CLI}" serve --project "${local_db}" --allow-write
                INPUT_FILE "${local_requests}"
                OUTPUT_VARIABLE output
                ERROR_VARIABLE error
                RESULT_VARIABLE status)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "local-names serve exited with ${status}: ${error}")
endif()
expect_response("${output}" "\"id\": 2" "\"error\"" "rpc.invalid_params" "not a keyword")
expect_response("${output}" "\"id\": 3" "\"error\"" "rpc.invalid_params" "variable must be")
expect_response("${output}" "\"id\": 4" "\"method\": \"local_rename\"" "\"name\": \"value\"")
expect_response("${output}" "\"id\": 5" "add_three(u32 value)")
expect_response("${output}" "\"id\": 6" "\"method\": \"local_type\"" "char *__donkey_local_type__")
expect_response("${output}" "\"id\": 7" "\"variable\": \"arg:0\"" "char *__donkey_local_type__")
expect_response("${output}" "\"id\": 8" "\"error\"" "cdecl.unknown_type")
expect_response("${output}" "\"id\": 9" "add_three(char *value)")

# The local type written over RPC is in the database (G12-T3).
execute_process(COMMAND "${DONKEY_CLI}" project local-types "${local_db}" 1 --json
                OUTPUT_VARIABLE stored_types RESULT_VARIABLE stored_types_status)
if(NOT stored_types_status EQUAL 0)
  message(FATAL_ERROR "project local-types exited with ${stored_types_status}")
endif()
string(FIND "${stored_types}" "char *__donkey_local_type__" stored_local_type)
if(stored_local_type EQUAL -1)
  message(FATAL_ERROR "the local type did not persist:\n${stored_types}")
endif()

# UTF-16 strings (G31-T1): define_string16 writes the range, and refuses where there is none.
string(REPLACE "\\" "/" utf16_path "${UTF16_FIXTURE}")
set(utf16_db "${WORK_DIR}/serve-utf16.db")
file(REMOVE "${utf16_db}" "${utf16_db}-wal" "${utf16_db}-shm")
execute_process(COMMAND "${DONKEY_CLI}" project save "${utf16_db}" "${utf16_path}" --json
                OUTPUT_QUIET RESULT_VARIABLE save_status)
if(NOT save_status EQUAL 0)
  message(FATAL_ERROR "utf16 project save exited with ${save_status}")
endif()
set(utf16_requests "${WORK_DIR}/serve-utf16.jsonl")
file(WRITE "${utf16_requests}"
"{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"open\",\"params\":{\"path\":\"${utf16_path}\"}}
{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"define_string16\",\"params\":{\"address\":\"0x2001a8\"}}
{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"define_string16\",\"params\":{\"address\":\"0x123456\"}}
{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"annotations.list\"}
")
execute_process(COMMAND "${DONKEY_CLI}" serve --project "${utf16_db}" --allow-write
                INPUT_FILE "${utf16_requests}"
                OUTPUT_VARIABLE output
                ERROR_VARIABLE error
                RESULT_VARIABLE status)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "utf16 serve exited with ${status}: ${error}")
endif()
expect_response("${output}" "\"id\": 2" "\"method\": \"define_string16\"" "\"text\": \"string16:14\"")
expect_response("${output}" "\"id\": 3" "\"error\"" "rpc.not_found")
expect_response("${output}" "\"id\": 4" "\"kind\": \"data\"" "\"text\": \"string16:14\"")

message(STATUS "serve --project: decompile, annotations, writes persisted, refusals hold; G31-T1 coverage methods hold")
