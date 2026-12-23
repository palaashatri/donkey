cmake_minimum_required(VERSION 3.25)

# `donkey-cli sig match` (G09-T1), exercised against the shipped musl 1.2.4 set
# and its ground-truth stripped fixture (tests/fixtures/sig/musl/). Run as a script:
#   cmake -DDONKEY_CLI=<path> -DWORK_DIR=<dir> -DMUSL_BIN=<path> -DMUSL_SIG=<path>
#         -DMUSL_SYMBOLS=<path> -DMODE=<musl|refusals> -P <this file>

if(NOT DEFINED DONKEY_CLI OR NOT DEFINED WORK_DIR OR NOT DEFINED MUSL_BIN
   OR NOT DEFINED MUSL_SIG OR NOT DEFINED MUSL_SYMBOLS OR NOT DEFINED MODE)
  message(FATAL_ERROR "DONKEY_CLI, WORK_DIR, MUSL_BIN, MUSL_SIG, MUSL_SYMBOLS and MODE must be set")
endif()

set(DIR "${WORK_DIR}/sig-match-${MODE}")
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")

macro(expect_refused description expected_rc expected_re)
  execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err
                  TIMEOUT 300)
  set(all "${out}${err}")
  if(NOT rc MATCHES "^[0-9]+$")
    message(FATAL_ERROR "${description}: did not exit normally (${rc}):\n${all}")
  endif()
  if(NOT rc EQUAL "${expected_rc}")
    message(FATAL_ERROR "${description}: expected exit ${expected_rc}, got ${rc}:\n${all}")
  endif()
  if(NOT all MATCHES "${expected_re}")
    message(FATAL_ERROR "${description}: expected '${expected_re}' (exit ${rc}):\n${all}")
  endif()
endmacro()

if(MODE STREQUAL "refusals")
  set(BAD_JSON "${DIR}/bad.json")
  file(WRITE "${BAD_JSON}" "{not valid json")
  expect_refused("malformed json" 1 "json\\.syntax"
                 "${DONKEY_CLI}" sig match "${MUSL_BIN}" "${BAD_JSON}")

  set(TRUNCATED_JSON "${DIR}/truncated.json")
  file(WRITE "${TRUNCATED_JSON}" "{\"format\": \"donkey.signatures.v1\", \"signatures\": [")
  expect_refused("truncated json" 1 "json\\.syntax"
                 "${DONKEY_CLI}" sig match "${MUSL_BIN}" "${TRUNCATED_JSON}")

  set(WRONG_FORMAT "${DIR}/wrong_format.json")
  file(WRITE "${WRONG_FORMAT}" "{\"format\": \"donkey.signatures.v0\", \"signatures\": []}")
  expect_refused("wrong format" 1 "sig\\.format"
                 "${DONKEY_CLI}" sig match "${MUSL_BIN}" "${WRONG_FORMAT}")

  set(MISSING_FIELD "${DIR}/missing_field.json")
  file(WRITE "${MISSING_FIELD}"
       "{\"format\": \"donkey.signatures.v1\", \"version\": \"1\", \"license\": \"MIT\", \"architecture\": \"x86_64\", \"signatures\": []}")
  expect_refused("missing library field" 1 "sig\\.field"
                 "${DONKEY_CLI}" sig match "${MUSL_BIN}" "${MISSING_FIELD}")

  # Larger than the 16 MiB signature file cap (16 * 1024 * 1024 + 1 bytes).
  set(OVERSIZED "${DIR}/oversized.json")
  file(WRITE "${OVERSIZED}" "")
  string(REPEAT " " 1048576 SPACES_1M)
  foreach(_i RANGE 1 16)
    file(APPEND "${OVERSIZED}" "${SPACES_1M}")
  endforeach()
  file(APPEND "${OVERSIZED}" "x")
  expect_refused("oversized signature file" 1 "sig\\.file_too_large"
                 "${DONKEY_CLI}" sig match "${MUSL_BIN}" "${OVERSIZED}")
  file(REMOVE "${OVERSIZED}")

  expect_refused("directory as sigfile" 1 "sig\\.read"
                 "${DONKEY_CLI}" sig match "${MUSL_BIN}" "${DIR}")

  expect_refused("missing sigfile" 1 "sig\\.read"
                 "${DONKEY_CLI}" sig match "${MUSL_BIN}" "${DIR}/does-not-exist.json")

  expect_refused("missing binary" 1 "."
                 "${DONKEY_CLI}" sig match "${DIR}/missing-bin" "${MUSL_SIG}")

  expect_refused("too few arguments" 2 "sig match needs a binary and a signature file"
                 "${DONKEY_CLI}" sig match "${MUSL_BIN}")

  expect_refused("too many arguments" 2 "sig match needs a binary and a signature file"
                 "${DONKEY_CLI}" sig match "${MUSL_BIN}" "${MUSL_SIG}" extra)

  expect_refused("unknown flag" 2 "unknown option for sig match"
                 "${DONKEY_CLI}" sig match "${MUSL_BIN}" "${MUSL_SIG}" --nope)

  message(STATUS "sig match refusals: ok")
  return()
endif()

# MODE=musl
# Help works at both `sig` and `sig match` levels.
execute_process(COMMAND "${DONKEY_CLI}" sig --help
                RESULT_VARIABLE rc OUTPUT_VARIABLE sig_help ERROR_VARIABLE err)
if(NOT rc EQUAL 0 OR NOT sig_help MATCHES "sig match" OR NOT sig_help MATCHES "sig make")
  message(FATAL_ERROR "sig --help failed (${rc}): ${sig_help}${err}")
endif()
execute_process(COMMAND "${DONKEY_CLI}" sig match --help
                RESULT_VARIABLE rc OUTPUT_VARIABLE match_help ERROR_VARIABLE err)
if(NOT rc EQUAL 0 OR NOT match_help MATCHES "donkey-cli sig match")
  message(FATAL_ERROR "sig match --help failed (${rc}): ${match_help}${err}")
endif()

# Run --json twice to verify determinism.
execute_process(COMMAND "${DONKEY_CLI}" sig match "${MUSL_BIN}" "${MUSL_SIG}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE json_out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "sig match --json failed (${rc}): ${json_out}${err}")
endif()
execute_process(COMMAND "${DONKEY_CLI}" sig match "${MUSL_BIN}" "${MUSL_SIG}" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE json_out2 ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "second sig match --json failed (${rc}): ${json_out2}${err}")
endif()
if(NOT json_out STREQUAL json_out2)
  message(FATAL_ERROR "sig match --json output was not deterministic")
endif()

# Validate envelope and metadata.
string(JSON schema_version GET "${json_out}" schema_version)
string(JSON tool GET "${json_out}" tool)
string(JSON sig_format GET "${json_out}" signatures format)
string(JSON sig_lib GET "${json_out}" signatures library)
string(JSON sig_ver GET "${json_out}" signatures version)
string(JSON sig_lic GET "${json_out}" signatures license)
string(JSON sig_arch GET "${json_out}" signatures architecture)
string(JSON sig_count GET "${json_out}" signatures count)
string(JSON mode_val GET "${json_out}" mode)
string(JSON sum_functions GET "${json_out}" summary functions)
string(JSON sum_named GET "${json_out}" summary named)
string(JSON sum_ambiguous GET "${json_out}" summary ambiguous)
string(JSON sum_matched_fns GET "${json_out}" summary matched_functions)
string(JSON sum_unmatched GET "${json_out}" summary unmatched)
string(JSON sum_matches GET "${json_out}" summary matches)
string(JSON match_len LENGTH "${json_out}" matches)

if(NOT schema_version EQUAL 1 OR NOT tool STREQUAL "donkey-cli")
  message(FATAL_ERROR "unexpected envelope: schema_version=${schema_version} tool=${tool}")
endif()
if(NOT sig_format STREQUAL "donkey.signatures.v1" OR NOT sig_lib STREQUAL "musl"
   OR NOT sig_ver STREQUAL "1.2.4" OR NOT sig_lic STREQUAL "MIT"
   OR NOT sig_arch STREQUAL "x86_64" OR NOT sig_count EQUAL 2096)
  message(FATAL_ERROR "unexpected signature metadata in output: ${json_out}")
endif()
if(NOT mode_val STREQUAL "starts")
  message(FATAL_ERROR "expected mode=starts, got ${mode_val}")
endif()
math(EXPR expected_total_matches "${sum_named} + ${sum_ambiguous}")
if(NOT expected_total_matches EQUAL sum_matches OR NOT sum_matches EQUAL match_len)
  message(FATAL_ERROR "match summary inconsistent: named=${sum_named} ambiguous=${sum_ambiguous} matches=${sum_matches} array=${match_len}")
endif()
math(EXPR expected_fns "${sum_matched_fns} + ${sum_unmatched}")
if(NOT expected_fns EQUAL sum_functions)
  message(FATAL_ERROR "function summary inconsistent: matched=${sum_matched_fns} unmatched=${sum_unmatched} functions=${sum_functions}")
endif()

# Load signature names from canonical musl-1.2.4.json (one signature per line).
file(READ "${MUSL_SIG}" sig_file_text)
string(REGEX MATCHALL "\"name\": \"[^\"]+\"" sig_name_entries "${sig_file_text}")
set(sig_names_list "")
foreach(entry IN LISTS sig_name_entries)
  string(REGEX REPLACE "^\"name\": \"([^\"]+)\"$" "\\1" sname "${entry}")
  set("IN_SIG_${sname}" TRUE)
endforeach()

# Load ground truth from symbols.txt ("0x<address> <size> <name>").
file(STRINGS "${MUSL_SYMBOLS}" symbol_lines)
set(known_addrs "")
foreach(line IN LISTS symbol_lines)
  if(line MATCHES "^(0x[0-9a-fA-F]+)[ \t]+([0-9]+)[ \t]+([^ \t]+)$")
    set(addr "${CMAKE_MATCH_1}")
    set(name "${CMAKE_MATCH_3}")
    string(TOLOWER "${addr}" addr_lc)
    if(DEFINED "TRUTH_${addr_lc}")
      list(APPEND "TRUTH_${addr_lc}" "${name}")
    else()
      set("TRUTH_${addr_lc}" "${name}")
    endif()
    if(DEFINED "IN_SIG_${name}")
      list(APPEND known_addrs "${addr_lc}")
    endif()
  endif()
endforeach()
list(REMOVE_DUPLICATES known_addrs)
list(LENGTH known_addrs known_count)
if(NOT known_count EQUAL 67)
  message(FATAL_ERROR "expected 67 known musl functions from symbols.txt, got ${known_count}")
endif()

# Compare every CLI match against ground truth and schema invariants.
set(all_named 0)
set(all_ambiguous 0)
set(known_named 0)
set(known_ambiguous 0)
set(wrong 0)
set(identified_addrs "")
if(match_len GREATER 0)
  math(EXPR last_idx "${match_len} - 1")
  foreach(i RANGE 0 ${last_idx})
    string(JSON m_addr GET "${json_out}" matches ${i} address)
    string(JSON m_len GET "${json_out}" matches ${i} length)
    string(JSON m_status GET "${json_out}" matches ${i} status)
    string(JSON m_name GET "${json_out}" matches ${i} name)
    string(JSON m_prov GET "${json_out}" matches ${i} provenance)
    string(JSON m_cand GET "${json_out}" matches ${i} candidates)
    string(TOLOWER "${m_addr}" addr_lc)
    if(m_len LESS 1)
      message(FATAL_ERROR "match ${i} at ${m_addr} has non-positive length ${m_len}")
    endif()
    set(is_known FALSE)
    if(addr_lc IN_LIST known_addrs)
      set(is_known TRUE)
      list(APPEND identified_addrs "${addr_lc}")
    endif()
    if(m_status STREQUAL "ambiguous")
      math(EXPR all_ambiguous "${all_ambiguous} + 1")
      if(NOT m_name STREQUAL "" OR NOT m_prov STREQUAL "" OR m_cand LESS 2)
        message(FATAL_ERROR "invalid ambiguous match ${i} at ${m_addr}: name='${m_name}' prov='${m_prov}' candidates=${m_cand}")
      endif()
      if(is_known)
        math(EXPR known_ambiguous "${known_ambiguous} + 1")
      endif()
    elseif(m_status STREQUAL "named")
      math(EXPR all_named "${all_named} + 1")
      if(m_name STREQUAL "" OR NOT m_prov STREQUAL "signature musl 1.2.4" OR m_cand LESS 1)
        message(FATAL_ERROR "invalid named match ${i} at ${m_addr}: name='${m_name}' prov='${m_prov}' candidates=${m_cand}")
      endif()
      if(NOT DEFINED "TRUTH_${addr_lc}" OR NOT "${m_name}" IN_LIST "TRUTH_${addr_lc}")
        math(EXPR wrong "${wrong} + 1")
        message(STATUS "WRONG match at ${m_addr}: got '${m_name}'")
      endif()
      if(is_known)
        math(EXPR known_named "${known_named} + 1")
      endif()
    else()
      message(FATAL_ERROR "unexpected match status '${m_status}' at ${m_addr}")
    endif()
  endforeach()
endif()
if(NOT all_named EQUAL sum_named OR NOT all_ambiguous EQUAL sum_ambiguous)
  message(FATAL_ERROR "summary named/ambiguous mismatch: summary=${sum_named}/${sum_ambiguous} array=${all_named}/${all_ambiguous}")
endif()
list(REMOVE_DUPLICATES identified_addrs)
list(LENGTH identified_addrs identified_count)
math(EXPR known_unmatched "${known_count} - ${identified_count}")
if(sum_matched_fns GREATER match_len)
  message(FATAL_ERROR "summary matched_functions (${sum_matched_fns}) exceeds total matches (${match_len})")
endif()

if(NOT wrong EQUAL 0)
  message(FATAL_ERROR "expected 0 wrong matches, got ${wrong}")
endif()
if(NOT known_named EQUAL 34 OR NOT known_ambiguous EQUAL 28 OR NOT known_unmatched EQUAL 5)
  message(FATAL_ERROR "musl fixture mismatch: named=${known_named} ambiguous=${known_ambiguous} unmatched=${known_unmatched} (expected 34/28/5)")
endif()

# Check human-readable output mode.
execute_process(COMMAND "${DONKEY_CLI}" sig match "${MUSL_BIN}" "${MUSL_SIG}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE text_out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "sig match text mode failed (${rc}): ${text_out}${err}")
endif()
if(NOT text_out MATCHES "matched musl 1\\.2\\.4 \\(MIT, x86_64\\)"
   OR NOT text_out MATCHES "named"
   OR NOT text_out MATCHES "ambiguous"
   OR NOT text_out MATCHES "unmatched"
   OR NOT text_out MATCHES "signature musl 1\\.2\\.4")
  message(FATAL_ERROR "unexpected human-readable sig match output:\n${text_out}")
endif()

message(STATUS "sig match musl: ok (known: ${known_named} named, ${known_ambiguous} ambiguous, ${known_unmatched} unmatched, ${wrong} wrong; total matches=${sum_matches}, analyzed=${sum_functions}, unmatched_analyzed=${sum_unmatched})")
