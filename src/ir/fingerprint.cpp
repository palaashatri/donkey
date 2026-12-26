#include "donkey/ir/fingerprint.h"

#include <algorithm>
#include <cmath>

namespace donkey {

namespace {

constexpr std::uint64_t kFnvOffset = 14695981039346656037ULL;
constexpr std::uint64_t kFnvPrime = 1099511628211ULL;

void fnv_mix_byte(std::uint64_t& hash, std::uint8_t byte) noexcept {
  hash ^= static_cast<std::uint64_t>(byte);
  hash *= kFnvPrime;
}

void fnv_mix_u32(std::uint64_t& hash, std::uint32_t value) noexcept {
  for (int i = 0; i < 4; ++i) {
    fnv_mix_byte(hash, static_cast<std::uint8_t>((value >> (i * 8)) & 0xFFU));
  }
}

double count_similarity(std::uint32_t a, std::uint32_t b) noexcept {
  if (a == 0 && b == 0) {
    return 1.0;
  }
  const std::uint32_t hi = std::max(a, b);
  const std::uint32_t lo = std::min(a, b);
  return static_cast<double>(lo) / static_cast<double>(hi);
}

bool is_exact_match(const IrFunctionFingerprint& a, const IrFunctionFingerprint& b) noexcept {
  return a.exact_hash == b.exact_hash && a.statement_count == b.statement_count &&
         a.block_count == b.block_count && a.parameter_count == b.parameter_count &&
         a.op_histogram == b.op_histogram;
}

}  // namespace

IrFunctionFingerprint fingerprint_ir_function(const IrFunction& function) {
  IrFunctionFingerprint fp;
  fp.entry = function.address;
  fp.name = function.name;
  fp.block_count = static_cast<std::uint32_t>(function.blocks.size());
  fp.parameter_count = static_cast<std::uint32_t>(function.parameters.size());

  std::uint64_t hash = kFnvOffset;
  fnv_mix_u32(hash, fp.block_count);
  fnv_mix_u32(hash, fp.parameter_count);

  for (const IrBlock& block : function.blocks) {
    fnv_mix_u32(hash, static_cast<std::uint32_t>(block.statements.size()));
    for (const IrStatement& stmt : block.statements) {
      ++fp.statement_count;
      const std::size_t op_index = static_cast<std::size_t>(stmt.op);
      if (op_index < IrFunctionFingerprint::kOpBuckets) {
        ++fp.op_histogram[op_index];
      }

      switch (stmt.op) {
        case IrOp::Call:
          ++fp.call_count;
          break;
        case IrOp::Branch:
          ++fp.branch_count;
          break;
        case IrOp::CondBranch:
          ++fp.cond_branch_count;
          break;
        case IrOp::Switch:
          ++fp.switch_count;
          break;
        case IrOp::Load:
          ++fp.load_count;
          break;
        case IrOp::Store:
          ++fp.store_count;
          break;
        case IrOp::Return:
          ++fp.return_count;
          break;
        default:
          break;
      }

      fnv_mix_byte(hash, static_cast<std::uint8_t>(stmt.op));
      fnv_mix_byte(hash, static_cast<std::uint8_t>(stmt.condition));
      fnv_mix_byte(hash, stmt.width);
      fnv_mix_byte(hash, stmt.lane_width);
    }
  }

  fp.exact_hash = hash;
  return fp;
}

double ir_op_cosine_similarity(const IrFunctionFingerprint& a,
                               const IrFunctionFingerprint& b) noexcept {
  double dot = 0.0;
  double norm_a = 0.0;
  double norm_b = 0.0;
  for (std::size_t i = 0; i < IrFunctionFingerprint::kOpBuckets; ++i) {
    const double va = static_cast<double>(a.op_histogram[i]);
    const double vb = static_cast<double>(b.op_histogram[i]);
    dot += va * vb;
    norm_a += va * va;
    norm_b += vb * vb;
  }
  if (norm_a == 0.0 || norm_b == 0.0) {
    return (norm_a == 0.0 && norm_b == 0.0) ? 1.0 : 0.0;
  }
  const double denom = std::sqrt(norm_a) * std::sqrt(norm_b);
  return std::clamp(dot / denom, 0.0, 1.0);
}

double ir_fingerprint_similarity(const IrFunctionFingerprint& a,
                                 const IrFunctionFingerprint& b) noexcept {
  if (is_exact_match(a, b)) {
    return 1.0;
  }

  const double op_cos = ir_op_cosine_similarity(a, b);
  const double structural = (count_similarity(a.block_count, b.block_count) +
                             count_similarity(a.statement_count, b.statement_count) +
                             count_similarity(a.call_count, b.call_count) +
                             count_similarity(a.branch_count + a.cond_branch_count,
                                              b.branch_count + b.cond_branch_count) +
                             count_similarity(a.switch_count, b.switch_count) +
                             count_similarity(a.load_count, b.load_count) +
                             count_similarity(a.store_count, b.store_count) +
                             count_similarity(a.return_count, b.return_count) +
                             count_similarity(a.parameter_count, b.parameter_count)) /
                            9.0;

  return std::clamp(0.7 * op_cos + 0.3 * structural, 0.0, 1.0);
}

std::vector<IrSimilarityMatch> search_similar_ir_functions(
    const IrFunctionFingerprint& query, std::span<const IrFunctionFingerprint> corpus,
    double min_score, std::size_t max_results) {
  std::vector<IrSimilarityMatch> matches;
  matches.reserve(corpus.size());
  for (const IrFunctionFingerprint& candidate : corpus) {
    const double op_cos = ir_op_cosine_similarity(query, candidate);
    const double score = ir_fingerprint_similarity(query, candidate);
    if (score + 1e-12 < min_score) {
      continue;
    }
    IrSimilarityMatch m;
    m.entry = candidate.entry;
    m.name = candidate.name;
    m.op_cosine = op_cos;
    m.score = score;
    m.exact_hash_match = is_exact_match(query, candidate);
    matches.push_back(std::move(m));
  }

  std::sort(matches.begin(), matches.end(),
            [](const IrSimilarityMatch& lhs, const IrSimilarityMatch& rhs) {
              if (lhs.score != rhs.score) {
                return lhs.score > rhs.score;
              }
              if (lhs.exact_hash_match != rhs.exact_hash_match) {
                return lhs.exact_hash_match;
              }
              return lhs.entry < rhs.entry;
            });

  if (matches.size() > max_results) {
    matches.resize(max_results);
  }
  return matches;
}

bool is_exact_match(const IrFunctionFingerprint& a, const IrFunctionFingerprint& b) noexcept {
  return a.exact_hash == b.exact_hash && a.statement_count == b.statement_count &&
         a.block_count == b.block_count && a.parameter_count == b.parameter_count &&
         a.op_histogram == b.op_histogram;
}

}  // namespace donkey
