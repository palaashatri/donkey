#include "script_runner.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <utility>

namespace donkey::ui {
namespace {

constexpr std::size_t kMaxOutputLines = 1000;
// A script file larger than this is refused whole, as batch mode refuses
// its script (docs/RPC.md): one request line is capped lower, at 16 MiB.
constexpr std::size_t kMaxScriptFileBytes = rpc::kMaxMessageBytes;

std::vector<std::string> read_script_file(const std::string& path, std::string& error) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    error = "cannot read script file " + path;
    return {};
  }
  std::string text;
  char buffer[65536];
  while (in) {
    in.read(buffer, sizeof(buffer));
    const std::streamsize got = in.gcount();
    if (got <= 0) {
      break;
    }
    if (text.size() + static_cast<std::size_t>(got) > kMaxScriptFileBytes) {
      error = "script file " + path + " is larger than the 16 MiB limit";
      return {};
    }
    text.append(buffer, static_cast<std::size_t>(got));
  }
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin <= text.size()) {
    std::size_t end = text.find('\n', begin);
    if (end == std::string::npos) {
      end = text.size();
    }
    std::string line = text.substr(begin, end - begin);
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (!line.empty()) {
      lines.push_back(std::move(line));
    }
    if (end == text.size()) {
      break;
    }
    begin = end + 1;
  }
  return lines;
}

}  // namespace

ScriptRunner::ScriptRunner(rpc::Backend& backend) : backend_(backend) {}

ScriptRunner::~ScriptRunner() {
  stop();
  scheduler_.wait_idle();
}

void ScriptRunner::submit_line(std::string line) {
  std::uint64_t generation = 0;
  CancellationToken token;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    generation = ++generation_;
    token = CancellationToken{};
    current_token_ = token;
  }
  auto handle = scheduler_.submit(JobPriority::Normal, [this, line = std::move(line), generation,
                                                        token](const CancellationToken& job_token) {
    run_lines({line}, generation, token, job_token);
  });
  std::lock_guard<std::mutex> lock(mutex_);
  current_job_id_ = handle.id;
}

void ScriptRunner::submit_file(std::string path) {
  std::uint64_t generation = 0;
  CancellationToken token;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    generation = ++generation_;
    token = CancellationToken{};
    current_token_ = token;
  }
  auto handle = scheduler_.submit(JobPriority::Normal, [this, path = std::move(path), generation,
                                                        token](const CancellationToken& job_token) {
    std::string error;
    const std::vector<std::string> lines = read_script_file(path, error);
    if (!error.empty()) {
      publish(error, generation, token, job_token);
      return;
    }
    run_lines(lines, generation, token, job_token);
  });
  std::lock_guard<std::mutex> lock(mutex_);
  current_job_id_ = handle.id;
}

void ScriptRunner::stop() {
  std::uint64_t job_id = 0;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    ++generation_;
    current_token_.cancel();
    job_id = current_job_id_;
  }
  if (job_id != 0) {
    scheduler_.cancel(job_id);
  }
  scheduler_.cancel_all();
}

void ScriptRunner::wait_idle() {
  scheduler_.wait_idle();
}

bool ScriptRunner::running() const {
  return scheduler_.queued() != 0 || scheduler_.running() != 0;
}

std::vector<std::string> ScriptRunner::output() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return output_;
}

std::uint64_t ScriptRunner::output_version() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return output_version_;
}

void ScriptRunner::clear_output() {
  std::lock_guard<std::mutex> lock(mutex_);
  output_.clear();
  ++output_version_;
}

bool ScriptRunner::superseded(std::uint64_t generation, const CancellationToken& token,
                              const CancellationToken& job_token) const {
  if (token.is_cancelled() || job_token.is_cancelled()) {
    return true;
  }
  std::lock_guard<std::mutex> lock(mutex_);
  return generation != generation_;
}

void ScriptRunner::append(std::string line) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (output_.size() >= kMaxOutputLines) {
    output_.erase(output_.begin(),
                  output_.begin() + static_cast<std::ptrdiff_t>(kMaxOutputLines / 2));
  }
  output_.push_back(std::move(line));
  ++output_version_;
}

bool ScriptRunner::publish(const std::string& line, std::uint64_t generation,
                           const CancellationToken& token, const CancellationToken& job_token) {
  if (token.is_cancelled() || job_token.is_cancelled()) {
    append("dropped: the run was stopped or cancelled before this result");
    return false;
  }
  std::lock_guard<std::mutex> lock(mutex_);
  if (generation != generation_) {
    if (output_.size() >= kMaxOutputLines) {
      output_.erase(output_.begin(),
                    output_.begin() + static_cast<std::ptrdiff_t>(kMaxOutputLines / 2));
    }
    output_.push_back("dropped: a newer run superseded this one");
    ++output_version_;
    return false;
  }
  if (output_.size() >= kMaxOutputLines) {
    output_.erase(output_.begin(),
                  output_.begin() + static_cast<std::ptrdiff_t>(kMaxOutputLines / 2));
  }
  output_.push_back(line);
  ++output_version_;
  return true;
}

void ScriptRunner::run_lines(const std::vector<std::string>& lines, std::uint64_t generation,
                             const CancellationToken& token, const CancellationToken& job_token) {
  for (const std::string& line : lines) {
    if (superseded(generation, token, job_token)) {
      publish("", generation, token, job_token);
      return;
    }
    append("> " + line);
    auto response = rpc::handle_line(line, backend_, token);
    if (!publish(response.has_value() ? *response : std::string("(notification: no response)"),
                 generation, token, job_token)) {
      return;
    }
  }
}

}  // namespace donkey::ui
