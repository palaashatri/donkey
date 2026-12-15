# Checks `donkey-cli emulate --writable-image` end to end (G27-T2): the store
# lands in the emulation copy of the image, is reported in `memory_writes`,
# and the fixture file itself is byte-identical afterwards (SHA-256 before
# and after). Inputs: DONKEY_CLI (the binary), FIXTURE (the raw writable-store
# fixture).

if(NOT DONKEY_CLI OR NOT FIXTURE)
  message(FATAL_ERROR "check_emulate_writable: DONKEY_CLI and FIXTURE are required")
endif()

file(SHA256 "${FIXTURE}" before)
execute_process(COMMAND "${DONKEY_CLI}" emulate "${FIXTURE}"
                --raw --arch x86_64 --base 0x1000 --entry 0x1000
                --function 0x1000 --writable-image --json
                OUTPUT_VARIABLE output
                ERROR_VARIABLE error
                RESULT_VARIABLE status)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "emulate --writable-image exited with ${status}: ${error}\n${output}")
endif()
file(SHA256 "${FIXTURE}" after)
if(NOT after STREQUAL before)
  message(FATAL_ERROR "emulate --writable-image changed the fixture file (${before} -> ${after})")
endif()
foreach(fragment
    "\"outcome\": \"returned\""
    "\"return_value\": \"0x41\""
    "\"address\": \"0x1100\", \"bytes\": \"41\""
    "\"writable_image\": true"
    "\"heap_size\": 1048576")
  string(FIND "${output}" "${fragment}" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "emulate output lacks ${fragment}:\n${output}")
  endif()
endforeach()
message(STATUS "emulate --writable-image: store reported in the copy, fixture hash unchanged")
