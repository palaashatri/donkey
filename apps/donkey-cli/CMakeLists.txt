add_executable(donkey-cli
  commands.cpp
  main.cpp
  serve.cpp
)
target_link_libraries(donkey-cli PRIVATE donkey::rpc donkey::project donkey::ir donkey::debug donkey::patch donkey::plugin)
donkey_apply_warnings(donkey-cli)

if(WIN32)
  set(DONKEY_RC_NAME donkey-cli)
  set(DONKEY_RC_DESCRIPTION "Donkey command-line workbench")
  set(DONKEY_ICON_ICO "${PROJECT_SOURCE_DIR}/assets/brand/icon.ico")
  file(TO_NATIVE_PATH "${DONKEY_ICON_ICO}" DONKEY_ICON_ICO)
  string(REPLACE "\\" "\\\\" DONKEY_ICON_ICO "${DONKEY_ICON_ICO}")
  configure_file(${PROJECT_SOURCE_DIR}/packaging/windows/donkey.rc.in
                 ${CMAKE_CURRENT_BINARY_DIR}/donkey-cli.rc @ONLY)
  target_sources(donkey-cli PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/donkey-cli.rc)
  if(TARGET donkey-plugin-worker)
    add_dependencies(donkey-cli donkey-plugin-worker)
    add_custom_command(TARGET donkey-cli POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
              $<TARGET_FILE:donkey-plugin-worker>
              $<TARGET_FILE_DIR:donkey-cli>/donkey-plugin-worker.exe
      VERBATIM)
  endif()
endif()
