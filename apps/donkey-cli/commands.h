#pragma once

#include <cstdio>
#include <string_view>
#include <vector>

namespace donkey::cli {

void print_usage(std::FILE* out);

int command_info(const std::vector<std::string_view>& arguments);
int command_typelib(const std::vector<std::string_view>& arguments);
int command_disasm(const std::vector<std::string_view>& arguments);
int command_strings(const std::vector<std::string_view>& arguments);
int command_functions(const std::vector<std::string_view>& arguments);
int command_callgraph(const std::vector<std::string_view>& arguments);
int command_core(const std::vector<std::string_view>& arguments);
int command_debuginfo(const std::vector<std::string_view>& arguments);
int command_lines(const std::vector<std::string_view>& arguments);
int command_cfg(const std::vector<std::string_view>& arguments);
int command_decompile(const std::vector<std::string_view>& arguments);
int command_export(const std::vector<std::string_view>& arguments);
int command_emulate(const std::vector<std::string_view>& arguments);
int command_xrefs(const std::vector<std::string_view>& arguments);
int command_analyze(const std::vector<std::string_view>& arguments);
int command_coverage(const std::vector<std::string_view>& arguments);
int command_project(const std::vector<std::string_view>& arguments);
int command_archive(const std::vector<std::string_view>& arguments);
int command_dyld(const std::vector<std::string_view>& arguments);
int command_sig(const std::vector<std::string_view>& arguments);
int command_link(const std::vector<std::string_view>& arguments);
int command_diff(const std::vector<std::string_view>& arguments);
int command_debug(const std::vector<std::string_view>& arguments);
int command_patch(const std::vector<std::string_view>& arguments);
int command_plugin(const std::vector<std::string_view>& arguments);
int command_serve(const std::vector<std::string_view>& arguments);
int command_batch(const std::vector<std::string_view>& arguments);

}  // namespace donkey::cli
