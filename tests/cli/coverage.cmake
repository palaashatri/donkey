# `donkey-cli coverage` (#279 slice 2). Run as a script:
#   cmake -DDONKEY_CLI=<path> -DWORK_DIR=<dir> -DBINARY=<path> -P <this file>

if(NOT DEFINED DONKEY_CLI OR NOT DEFINED WORK_DIR OR NOT DEFINED BINARY)
  message(FATAL_ERROR "DONKEY_CLI, WORK_DIR and BINARY must be set")
endif()

set(DIR "${WORK_DIR}/coverage-cli-test")
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")

set(TRACE1 "${DIR}/run1.drcov")
set(TRACE2 "${DIR}/run2.drcov")
set(BAD "${DIR}/bad.drcov")

file(WRITE "${TRACE1}"
"DRCOV VERSION: 2\n\
DRCOV FLAVOR: drcov\n\
Module Table: version 2, count 1\n\
Columns: id, base, end, entry, checksum, timestamp, path\n\
0, 0x000055aa00000000, 0x000055aa00010000, 0x000055aa00001000, 0x00000000, 0x00000000, /tmp/tiny-elf-x86_64\n\
BB Table: 1 bbs\n\
module id, start, size:\n\
module[  0]: 0x00000100,   4\n")

file(WRITE "${TRACE2}"
"DRCOV VERSION: 2\n\
DRCOV FLAVOR: drcov\n\
Module Table: version 2, count 1\n\
Columns: id, base, end, entry, checksum, timestamp, path\n\
0, 0x000055bb00000000, 0x000055bb00010000, 0x000055bb00001000, 0x00000000, 0x00000000, /tmp/tiny-elf-x86_64\n\
BB Table: 1 bbs\n\
module id, start, size:\n\
module[  0]: 0x00000109,   4\n")

file(WRITE "${BAD}" "NOT A DRCOV FILE\n")

execute_process(COMMAND "${DONKEY_CLI}" coverage "${BINARY}" "${TRACE1}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "coverage single failed (${rc}): ${out}${err}")
endif()
string(FIND "${out}" "\"matched\": true" MATCH_POS)
string(FIND "${out}" "\"rebased_from\": \"0x55aa00000000\"" BASE_POS)
if(MATCH_POS EQUAL -1 OR BASE_POS EQUAL -1)
  message(FATAL_ERROR "unexpected coverage JSON output:\n${out}")
endif()

execute_process(COMMAND "${DONKEY_CLI}" coverage "${BINARY}" "${TRACE1}" --diff "${TRACE2}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "coverage diff failed (${rc}): ${out}${err}")
endif()
string(FIND "${out}" "\"diff\":" DIFF_POS)
if(DIFF_POS EQUAL -1)
  message(FATAL_ERROR "expected diff object in coverage JSON output:\n${out}")
endif()
string(JSON hit GET "${out}" hit_blocks)
string(JSON only_a LENGTH "${out}" diff blocks_only_in_a)
string(JSON only_b LENGTH "${out}" diff blocks_only_in_b)
string(JSON in_both LENGTH "${out}" diff blocks_in_both)
string(JSON second GET "${out}" diff matched)
if(NOT hit EQUAL 1 OR NOT only_a EQUAL 0 OR NOT only_b EQUAL 1 OR NOT in_both EQUAL 1 OR NOT second)
  message(FATAL_ERROR "unexpected coverage diff results:\n${out}")
endif()

execute_process(COMMAND "${DONKEY_CLI}" coverage "${BINARY}" "${BAD}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(rc EQUAL 0)
  message(FATAL_ERROR "expected non-zero exit for malformed drcov trace")
endif()
string(FIND "${err}" "drcov." DIAG_POS)
if(DIAG_POS EQUAL -1)
  message(FATAL_ERROR "expected drcov. diagnostic for malformed trace, got: ${err}")
endif()

file(REMOVE_RECURSE "${DIR}")
