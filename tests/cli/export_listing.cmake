cmake_minimum_required(VERSION 3.25)

set(DIR "${WORK_DIR}/cli-export-listing")
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")

function(run_ok label)
  execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "${label} failed (${rc}): ${err}\n${out}")
  endif()
  set(out "${out}" PARENT_SCOPE)
endfunction()

# 1. Plain-text ASM listing export.
set(OUT_ASM "${DIR}/out.asm")
run_ok("export asm" "${DONKEY_CLI}" export asm "${BINARY}" --out "${OUT_ASM}" --json)
file(READ "${OUT_ASM}" ASM_TEXT)
string(FIND "${ASM_TEXT}" "; Source:" POS_SRC)
if(POS_SRC EQUAL -1)
  message(FATAL_ERROR "ASM listing missing header")
endif()

# 2. HTML listing export.
set(OUT_HTML "${DIR}/out.html")
run_ok("export html" "${DONKEY_CLI}" export html "${BINARY}" --out "${OUT_HTML}" --no-bytes --json)
file(READ "${OUT_HTML}" HTML_TEXT)
string(FIND "${HTML_TEXT}" "<!doctype html>" POS_HTML)
if(POS_HTML EQUAL -1)
  message(FATAL_ERROR "HTML listing missing doctype")
endif()

# 3. Refuse overwriting the input binary.
execute_process(
  COMMAND "${DONKEY_CLI}" export asm "${BINARY}" --out "${BINARY}"
  RESULT_VARIABLE bad_rc
  OUTPUT_VARIABLE bad_out
  ERROR_VARIABLE bad_err)
if(bad_rc EQUAL 0)
  message(FATAL_ERROR "export asm unexpectedly allowed overwriting input binary")
endif()
