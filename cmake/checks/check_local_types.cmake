# Checks the local types of a project end to end (G12-T3): a parameter and a frame slot are
# typed with `donkey-cli project local-type` (a snippet and a type-store name), listed with
# `project local-types`, and shown by `decompile --project`; an unknown type is refused, a
# stale key leaves a note, and a cleared type goes away.
# Inputs: DONKEY_CLI (the binary), FIXTURE (tests/fixtures/names/add_three), WORK_DIR.

if(NOT DONKEY_CLI OR NOT FIXTURE OR NOT WORK_DIR)
  message(FATAL_ERROR "check_local_types: DONKEY_CLI, FIXTURE and WORK_DIR are required")
endif()

set(DATABASE "${WORK_DIR}/local_types_check.db")
file(REMOVE "${DATABASE}")
# The address of add_three in the fixture (tests/fixtures/names/PROVENANCE.md).
set(ADDRESS "0x401120")

# Runs donkey-cli. Sets last_result and last_output for the caller.
function(run_cli)
  execute_process(COMMAND "${DONKEY_CLI}" ${ARGN}
                  RESULT_VARIABLE result
                  OUTPUT_VARIABLE output
                  ERROR_VARIABLE error
                  TIMEOUT 120)
  set(last_result "${result}" PARENT_SCOPE)
  set(last_output "${output}${error}" PARENT_SCOPE)
endfunction()

function(require_success what)
  if(NOT last_result EQUAL 0)
    message(FATAL_ERROR "${what} failed (exit ${last_result}):\n${last_output}")
  endif()
endfunction()

function(require_output text)
  string(FIND "${last_output}" "${text}" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "expected '${text}' in the output:\n${last_output}")
  endif()
endfunction()

function(require_no_output text)
  string(FIND "${last_output}" "${text}" position)
  if(NOT position EQUAL -1)
    message(FATAL_ERROR "'${text}' must not appear in the output:\n${last_output}")
  endif()
endfunction()

function(require_failure what)
  if(last_result EQUAL 0)
    message(FATAL_ERROR "${what} must fail:\n${last_output}")
  endif()
endfunction()

run_cli(project save "${DATABASE}" "${FIXTURE}")
require_success("project save")

# Names first, so the typed declarations carry them.
run_cli(project local-name "${DATABASE}" 1 ${ADDRESS} arg:0 value)
require_success("project local-name arg:0")
run_cli(project local-name "${DATABASE}" 1 ${ADDRESS} frame:rbp:-8 scratch)
require_success("project local-name frame:rbp:-8")

# The parameter takes a snippet type, the frame slot a type-store name.
run_cli(project local-type "${DATABASE}" 1 ${ADDRESS} arg:0 "char *")
require_success("project local-type arg:0 snippet")
file(WRITE "${WORK_DIR}/point.h" "struct point { int x; int y; };\ntypedef struct point point_t;\n")
run_cli(project type add "${DATABASE}" "${WORK_DIR}/point.h")
require_success("project type add")
run_cli(project local-type "${DATABASE}" 1 ${ADDRESS} frame:rbp:-8 point_t)
require_success("project local-type frame:rbp:-8 store name")

run_cli(project local-types "${DATABASE}" 1)
require_success("project local-types")
require_output("arg:0")
require_output("char *__donkey_local_type__")
require_output("frame:rbp:-8")
require_output("point_t __donkey_local_type__")

run_cli(decompile "${FIXTURE}" --function ${ADDRESS} --project "${DATABASE}")
require_success("decompile with types")
require_output("u32 add_three(char *value)")
require_output("point_t scratch;")
require_output("scratch = (u32)rax;")

# An unknown type is refused and changes nothing.
run_cli(project local-type "${DATABASE}" 1 ${ADDRESS} arg:0 "nosuchtype *")
require_failure("project local-type with an unknown type")
require_output("cdecl.unknown_type")
run_cli(decompile "${FIXTURE}" --function ${ADDRESS} --project "${DATABASE}")
require_success("decompile after a refused type")
require_output("u32 add_three(char *value)")

# A key that names nothing is kept, and the decompiler says so in a note.
run_cli(project local-type "${DATABASE}" 1 ${ADDRESS} frame:rsp:16 int)
require_success("project local-type frame:rsp:16")
run_cli(decompile "${FIXTURE}" --function ${ADDRESS} --project "${DATABASE}")
require_success("decompile with a stale type key")
require_output("local key 'frame:rsp:16' names no local of this function")

# Clearing the parameter's type restores the width-derived declaration.
run_cli(project local-type "${DATABASE}" 1 ${ADDRESS} arg:0 --clear)
require_success("project local-type --clear")
run_cli(project local-types "${DATABASE}" 1 --json)
require_success("project local-types --json")
require_no_output("\"arg:0\"")
run_cli(decompile "${FIXTURE}" --function ${ADDRESS} --project "${DATABASE}")
require_success("decompile after clear")
require_output("u32 add_three(u32 value)")
require_no_output("char *value")
