// The goto structurer (G04-T5): the last stage of structure_function.
//
// It prints every block of a valid graph once, as structured C, and uses `goto` only for an edge
// that no structured form expresses. Each block is printed where control first reaches it along a
// path that the rules below can express; every other edge into a printed block is a goto to a label
// on that block. The rules, tried in this order for an edge from the code being printed to a block
// T
// (`decide`):
//   1. T is where the enclosing region falls out (its stop, when the caller prints it next):
//   nothing.
//   2. T is the header of the innermost loop: `continue;`.
//   3. T is the end (follow) of the innermost loop or switch: `break;`.
//   4. T is not printed yet, is dominated by the region's root and is not the end of an enclosing
//      construct: T is printed here, right after the code before it (sequence).
//   5. Otherwise `goto T;`, with a label on T.
// A conditional branch is printed as if/else with both arms walked up to its immediate
// post-dominator (its join): an arm that reaches the join falls out of the `if` when the join is
// printed after it, and jumps otherwise. A natural loop is printed as `while (test)` when its
// header is a pure test that leaves through one arm, and as `while (1)` otherwise; its follow is
// its exit that most of its body reaches. A switch prints each arm from its target, with `break;`
// where an arm reaches the join.
//
// The region stops are what make the output correct without a second pass over the text: an arm
// falls out only by reaching its stop, so the code after the `if` is the join's code exactly when
// the arm reached it. The control-flow check (check_structured_control_flow) verifies the result
// anyway.
//
// The emitter runs twice. The first run finds the blocks that a goto names; the second prints the
// labels. Both runs take the same decisions, because labels do not change the structure.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "ir_internal.h"

namespace donkey::detail {
namespace {

constexpr std::size_t kMaxJoinSearchBlocks = 256;
constexpr std::size_t kMaxSwitchJoinTargets = 64;

enum class Outcome : std::uint8_t { Falls, Jumps };

/// What to do after a block: walk on to `block` (not printed yet), or stop with an outcome.
struct Next {
  bool walk = false;
  BlockId block = kNoBlock;
  Outcome outcome = Outcome::Jumps;
};

/// The region being printed: the block its code is dominated by, and where it ends. `stop` is a
/// block that the region ends at: when `stop_falls`, reaching it falls out (the caller prints it
/// next), and otherwise reaching it is an ordinary edge (a goto, break or continue).
struct Ctx {
  BlockId root = kNoBlock;
  BlockId stop = kNoBlock;
  bool stop_falls = false;
};

/// An enclosing loop or switch: `follow` is its end (kNoBlock when there is none), and `header` is
/// where a continue goes (loops only). A break goes to `follow` only when `breaks` is set. For a
/// loop, its follow is always printed (or jumped to) right after it; for a switch with a valid
/// join, `breaks` is set and any `break;` targeting `follow` sets `broke`, so `switch_block`
/// continues to `join` after closing the switch (a switch where no arm falls out or breaks emits
/// nothing after `}`).
struct Frame {
  bool loop = false;
  BlockId header = kNoBlock;
  BlockId follow = kNoBlock;
  bool breaks = false;
  bool broke = false;
};

/// A natural loop: the blocks of its body, its follow, and whether its header is a pure test that
/// leaves through one arm (then `stay` is the arm that stays in the loop).
struct LoopInfo {
  BlockId header = kNoBlock;
  std::vector<bool> body;
  BlockId follow = kNoBlock;
  bool pure = false;
  bool stay_taken = false;  ///< the taken arm stays in the loop (else the fall-through does)
  BlockId stay = kNoBlock;
};

bool is_flag_setter(const IrStatement& statement) {
  return statement.op == IrOp::Compare || statement.op == IrOp::Test ||
         statement.op == IrOp::FCompare ||
         ((statement.op == IrOp::CondCompare || statement.op == IrOp::CondCompareAdd) &&
          statement.condition == IrCondition::None);
}

class Emitter {
 public:
  Emitter(const IrFunction& function, const std::map<std::uint64_t, std::string>* literals,
          std::uint32_t rules, std::vector<bool> labelled)
      : function_(function), literals_(literals), rules_(rules), labelled_(std::move(labelled)) {}

  /// False when the graph is not valid (the caller then keeps the labelled form).
  bool prepare() {
    const std::size_t count = function_.blocks.size();
    if (count == 0) {
      return false;
    }
    graph_ = build_graph(function_);
    if (!graph_.valid) {
      return false;
    }
    dominators_ = compute_dominators(graph_);
    ipdom_ = immediate_post_dominators(function_);
    if (ipdom_.size() != count) {
      return false;
    }
    names_.resize(count);
    // Blocks that share an address get the block index in their label too.
    std::unordered_map<std::uint64_t, std::size_t> per_address;
    for (BlockId block = 0; block < count; ++block) {
      ++per_address[function_.blocks[block].address];
    }
    for (BlockId block = 0; block < count; ++block) {
      const std::uint64_t address = function_.blocks[block].address;
      char buffer[64];
      if (per_address[address] > 1) {
        std::snprintf(buffer, sizeof buffer, "loc_%llx_%zu",
                      static_cast<unsigned long long>(address), static_cast<std::size_t>(block));
      } else {
        std::snprintf(buffer, sizeof buffer, "loc_%llx", static_cast<unsigned long long>(address));
      }
      names_[block] = buffer;
    }
    labelled_.resize(count, false);
    emitted_.assign(count, false);
    loop_of_.assign(count, -1);
    find_loops();
    order_ = reverse_postorder();
    rank_.assign(count, count);
    for (std::size_t index = 0; index < order_.size(); ++index) {
      rank_[order_[index]] = index;
    }
    dom_children_.assign(count, {});
    for (BlockId block = 0; block < count; ++block) {
      const BlockId parent = dominators_.immediate(block);
      if (parent != kNoBlock && parent < count && parent != block) {
        dom_children_[parent].push_back(block);
      }
    }
    mark_a_.assign(count, false);
    mark_b_.assign(count, false);
    reach_count_.assign(count, 0);
    std::vector<bool> in_order(count, false);
    for (const BlockId block : order_) {
      in_order[block] = true;
    }
    for (BlockId block = 0; block < count; ++block) {
      if (!in_order[block]) {
        order_.push_back(block);  // unreachable: printed after the reachable code
      }
    }
    return true;
  }

  bool run() {
    const std::size_t count = function_.blocks.size();
    // The entry region: its root is the entry, and it has no stop.
    region(0, Ctx{0, kNoBlock, false});
    // Blocks the entry region did not reach (behind gotos only), in reverse postorder.
    for (const BlockId block : order_) {
      if (!emitted_[block]) {
        region(block, Ctx{block, kNoBlock, false});
      }
    }
    if (too_deep_) {
      refusal_ =
          "control flow nests deeper than " + std::to_string(kMaxStructureNesting) + " levels";
      return false;
    }
    for (BlockId block = 0; block < count; ++block) {
      if (!emitted_[block]) {
        // A block with no printed code: an internal error, never printed silently.
        refusal_ = "block #" + std::to_string(block) + " has no printed code (an internal error)";
        return false;
      }
    }
    return true;
  }

  [[nodiscard]] const std::string& refusal() const { return refusal_; }

  [[nodiscard]] const std::vector<StructuredLine>& lines() const { return lines_; }
  [[nodiscard]] std::size_t gotos() const { return gotos_; }

  /// The blocks named by a goto in the printed lines.
  [[nodiscard]] std::vector<bool> goto_targets() const {
    std::vector<bool> targets(function_.blocks.size(), false);
    for (const StructuredLine& line : lines_) {
      if (line.tag.kind == LineKind::Goto && line.tag.block != kNoBlock) {
        targets[line.tag.block] = true;
      }
      if (line.tag.kind == LineKind::IfJump && line.tag.jump == LineKind::Goto &&
          line.tag.follow != kNoBlock) {
        targets[line.tag.follow] = true;
      }
    }
    return targets;
  }

 private:
  const IrFunction& function_;
  const std::map<std::uint64_t, std::string>* literals_;
  std::uint32_t rules_;
  std::vector<bool> labelled_;
  Graph graph_;
  Dominators dominators_;
  std::vector<BlockId> ipdom_;
  std::vector<std::string> names_;
  std::vector<bool> emitted_;
  std::vector<int> loop_of_;
  std::vector<LoopInfo> loops_;
  bool too_deep_ = false;
  std::string refusal_;
  std::vector<BlockId> order_;
  std::vector<std::size_t> rank_;
  std::vector<std::vector<BlockId>> dom_children_;
  mutable std::vector<bool> mark_a_;
  mutable std::vector<bool> mark_b_;
  mutable std::vector<std::uint32_t> reach_count_;
  mutable std::vector<BlockId> touched_a_;
  mutable std::vector<BlockId> touched_b_;
  mutable std::vector<BlockId> candidates_;
  mutable std::vector<BlockId> dirty_;
  mutable std::vector<BlockId> copy_check_seen_;
  std::vector<Frame> frames_;
  std::vector<StructuredLine> lines_;
  int depth_ = 1;
  std::size_t gotos_ = 0;
  std::size_t copies_ = 0;            ///< blocks printed as a copy in place of a goto (W1b)
  int copy_depth_ = 0;                ///< copies being printed inside a copy
  std::size_t copy_chain_stmts_ = 0;  ///< printed statements copied in the active chain (#105)
  std::vector<BlockId> copy_seen_;    ///< blocks in the active copy chain (prevents cycles)

  // ---- analysis -----------------------------------------------------------------------------

  std::vector<BlockId> reverse_postorder() const {
    const std::size_t count = function_.blocks.size();
    std::vector<BlockId> postorder;
    std::vector<bool> seen(count, false);
    std::vector<std::pair<BlockId, std::size_t>> path{{0, 0}};
    seen[0] = true;
    while (!path.empty()) {
      const BlockId block = path.back().first;
      const std::size_t next = path.back().second;
      if (next == graph_.successors[block].size()) {
        postorder.push_back(block);
        path.pop_back();
        continue;
      }
      path.back().second = next + 1;
      const BlockId successor = graph_.successors[block][next];
      if (!seen[successor]) {
        seen[successor] = true;
        path.emplace_back(successor, 0);
      }
    }
    std::reverse(postorder.begin(), postorder.end());
    return postorder;
  }

  void find_loops() {
    const std::size_t count = function_.blocks.size();
    std::vector<std::vector<BlockId>> latches(count);
    for (BlockId from = 0; from < count; ++from) {
      for (const BlockId to : graph_.successors[from]) {
        if (dominators_[from].test(to)) {
          latches[to].push_back(from);  // a back edge: its target dominates its source
        }
      }
    }
    const std::vector<BlockId> rpo = reverse_postorder();
    std::vector<std::size_t> rank(count, count);
    for (std::size_t index = 0; index < rpo.size(); ++index) {
      rank[rpo[index]] = index;
    }
    for (BlockId header = 0; header < count; ++header) {
      if (latches[header].empty()) {
        continue;
      }
      LoopInfo loop;
      loop.header = header;
      loop.body.assign(count, false);
      loop.body[header] = true;
      std::vector<BlockId> stack;
      for (const BlockId latch : latches[header]) {
        if (!loop.body[latch]) {
          loop.body[latch] = true;
          stack.push_back(latch);
        }
      }
      while (!stack.empty()) {
        const BlockId block = stack.back();
        stack.pop_back();
        for (const BlockId predecessor : graph_.predecessors[block]) {
          if (!loop.body[predecessor]) {
            loop.body[predecessor] = true;
            stack.push_back(predecessor);
          }
        }
      }
      // The follow: the exit most of the body reaches (ties: the earlier one in reverse postorder).
      loop.follow = choose_loop_follow(graph_, loop.body, rank);
      // A pure test: the header's only statements are a flag setter and its branch, and one arm
      // stays in the body while the other is the follow.
      const IrBlock& header_block = function_.blocks[header];
      const IrStatement& branch = header_block.statements.back();
      if (branch.op == IrOp::CondBranch && loop.follow != kNoBlock && header + 1 < count) {
        const std::size_t size = header_block.statements.size();
        const bool only_test =
            size == 1 || (size == 2 && is_flag_setter(header_block.statements[0]));
        const BlockId taken = branch.b.block;
        const BlockId fall = header + 1;
        const bool taken_in = loop.body[taken];
        const bool fall_in = loop.body[fall];
        if (only_test && taken_in != fall_in) {
          const BlockId leaves = taken_in ? fall : taken;
          if (leaves == loop.follow) {
            loop.pure = true;
            loop.stay_taken = taken_in;
            loop.stay = taken_in ? taken : fall;
          }
        }
      }
      loop_of_[header] = static_cast<int>(loops_.size());
      loops_.push_back(std::move(loop));
    }
  }

  // ---- emission helpers ----------------------------------------------------------------------

  /// The address of a block's terminating branch instruction, falling back to the block address.
  [[nodiscard]] std::optional<std::uint64_t> branch_address_of(BlockId block) const {
    if (block >= function_.blocks.size()) {
      return std::nullopt;
    }
    const IrBlock& ir_block = function_.blocks[block];
    if (!ir_block.statements.empty()) {
      const IrStatement& term = ir_block.statements.back();
      if (term.source_address != 0 || ir_block.address == 0) {
        return term.source_address;
      }
    }
    if (ir_block.address != 0) {
      return ir_block.address;
    }
    return std::nullopt;
  }

  /// Folded flag-producing comparison address(es) rendered inside `block`'s branch condition.
  [[nodiscard]] std::vector<std::uint64_t> condition_addresses_of(BlockId block) const {
    std::vector<std::uint64_t> out;
    if (block >= function_.blocks.size() || function_.blocks[block].statements.size() < 2) {
      return out;
    }
    const IrBlock& ir_block = function_.blocks[block];
    const IrStatement* producer = flags_producer(ir_block, ir_block.statements.size() - 1);
    if (producer != nullptr && (producer->source_address != 0 || ir_block.address == 0)) {
      out.push_back(producer->source_address);
    }
    return out;
  }

  /// Appends a line at the current depth. An empty text is an empty line (a marker that prints
  /// nothing): it gets no indentation, so no printed line is only spaces.
  std::size_t push(const std::string& text, std::uint64_t address, LineTag tag,
                   std::optional<bool> explicit_has_address = std::nullopt,
                   std::vector<std::uint64_t> condition_addresses = {}) {
    if (depth_ > static_cast<int>(kMaxStructureNesting)) {
      too_deep_ = true;
    }
    const bool has_addr = explicit_has_address.value_or(address != 0);
    lines_.push_back(
        StructuredLine{text.empty() ? std::string()
                                    : std::string(static_cast<std::size_t>(depth_) * 2, ' ') + text,
                       address,
                       tag,
                       {},
                       has_addr,
                       std::move(condition_addresses)});
    return lines_.size() - 1;
  }

  /// Inserts a line before `position`, indented for `depth`.
  void insert_line(std::size_t position, const std::string& text, std::uint64_t address,
                   LineTag tag, int depth, std::vector<std::uint64_t> folded = {},
                   std::optional<bool> explicit_has_address = std::nullopt,
                   std::vector<std::uint64_t> condition_addresses = {}) {
    const bool has_addr = explicit_has_address.value_or(address != 0);
    StructuredLine line{
        text.empty() ? std::string() : std::string(static_cast<std::size_t>(depth) * 2, ' ') + text,
        address,
        tag,
        std::move(folded),
        has_addr,
        std::move(condition_addresses)};
    lines_.insert(lines_.begin() + static_cast<std::ptrdiff_t>(position), std::move(line));
  }

  /// Takes two columns of indentation off every line from `first` on.
  void dedent_from(std::size_t first) {
    for (std::size_t index = first; index < lines_.size(); ++index) {
      std::string& text = lines_[index].text;
      if (text.compare(0, 2, "  ") == 0) {
        text.erase(0, 2);
      }
    }
  }

  void emit_goto(BlockId target) {
    push("goto " + names_[target] + ";", function_.blocks[target].address,
         make_tag(LineKind::Goto, target));
    ++gotos_;
  }

  [[nodiscard]] std::string condition_of(BlockId block_index, bool negate) const {
    const IrBlock& block = function_.blocks[block_index];
    const IrStatement& branch = block.statements.back();
    const IrStatement* previous = flags_producer(block, block.statements.size() - 1);
    return render_condition(function_, branch, previous, negate, literals_, &block,
                            block.statements.size() - 1);
  }

  void emit_statements(BlockId block_index, bool include_terminator, bool fold_flags) {
    const IrBlock& block = function_.blocks[block_index];
    const std::size_t size = block.statements.size();
    const std::size_t limit = include_terminator ? size : size - 1;
    // With fold_flags the flag setter before a branch is not printed: the condition says it.
    const IrStatement* folded = nullptr;
    if (fold_flags && size >= 2 && is_flag_setter(block.statements[size - 2])) {
      folded = &block.statements[size - 2];
    }
    for (std::size_t index = 0; index < limit; ++index) {
      const IrStatement& statement = block.statements[index];
      if (&statement == folded) {
        continue;
      }
      const IrStatement* previous = flags_producer(block, index);
      const std::string text =
          render_statement(function_, statement, previous, literals_, &block, index);
      if (statement.op == IrOp::Return && statement.unreachable) {
        // After a call that does not return (G24-T3): nothing is printed, but the line still
        // tells the control-flow check that the block ends here.
        push(std::string(), statement.source_address, make_tag(LineKind::Return, block_index),
             statement.source_address != 0 || block.address == 0);
        continue;
      }
      if (text.empty()) {
        continue;
      }
      const LineKind kind = statement.op == IrOp::Return ? LineKind::Return : LineKind::Plain;
      push(text, statement.source_address, make_tag(kind, block_index),
           statement.source_address != 0 || block.address == 0);
    }
  }

  [[nodiscard]] bool loop_active(BlockId header) const {
    for (const Frame& frame : frames_) {
      if (frame.loop && frame.header == header) {
        return true;
      }
    }
    return false;
  }

  [[nodiscard]] const Frame* innermost_loop() const {
    for (auto frame = frames_.rbegin(); frame != frames_.rend(); ++frame) {
      if (frame->loop) {
        return &*frame;
      }
    }
    return nullptr;
  }

  /// Whether `target` can be printed next, inside the region: not printed, dominated by the root,
  /// not the end of an enclosing construct, and not the stop.
  [[nodiscard]] bool walkable(BlockId target, const Ctx& ctx) const {
    if ((rules_ & kGotoRuleSequence) == 0 || target >= function_.blocks.size() ||
        emitted_[target]) {
      return false;
    }
    if (ctx.stop != kNoBlock && target == ctx.stop) {
      return false;
    }
    if (!dominators_[target].test(ctx.root)) {
      return false;
    }
    for (const Frame& frame : frames_) {
      if (frame.follow == target) {
        return false;
      }
    }
    return true;
  }

  Next done(Outcome outcome) const {
    Next next;
    next.outcome = outcome;
    return next;
  }

  Next walk(BlockId block) const {
    Next next;
    next.walk = true;
    next.block = block;
    return next;
  }

  /// The decision for an edge from the code being printed to `target` (rules 1 to 5 above).
  Next decide(BlockId target, const Ctx& ctx) {
    if (too_deep_) {
      return done(Outcome::Jumps);  // refused: print nothing more
    }
    if (ctx.stop != kNoBlock && target == ctx.stop && ctx.stop_falls) {
      return done(Outcome::Falls);
    }
    if ((rules_ & kGotoRuleContinue) != 0) {
      const Frame* loop = innermost_loop();
      if (loop != nullptr && target == loop->header) {
        push("continue;", 0, make_tag(LineKind::Continue, target));
        return done(Outcome::Jumps);
      }
    }
    if ((rules_ & kGotoRuleBreak) != 0 && !frames_.empty() && frames_.back().breaks &&
        frames_.back().follow != kNoBlock && target == frames_.back().follow) {
      push("break;", 0, make_tag(LineKind::Break, target));
      frames_.back().broke = true;
      return done(Outcome::Jumps);
    }
    if (walkable(target, ctx)) {
      return walk(target);
    }
    if (copyable(target, ctx)) {
      return emit_copy(target, ctx);
    }
    emit_goto(target);
    return done(Outcome::Jumps);
  }

  /// The statements a block prints, its terminator left out, counted up to `limit` + 1: past the
  /// limit the exact count does not matter, so a large block is not rendered in full each time a
  /// copy of it is considered.
  [[nodiscard]] std::size_t printed_statements(BlockId block, std::size_t limit) const {
    const IrBlock& ir = function_.blocks[block];
    std::size_t printed = 0;
    for (std::size_t index = 0; index + 1 < ir.statements.size() && printed <= limit; ++index) {
      const IrStatement* previous = flags_producer(ir, index);
      if (!render_statement(function_, ir.statements[index], previous, literals_, &ir, index)
               .empty()) {
        ++printed;
      }
    }
    return printed;
  }

  /// Whether an edge to `target` leaves without a goto: it falls out, continues or breaks.
  [[nodiscard]] bool exits_without_goto(BlockId target, const Ctx& ctx) const {
    if (ctx.stop != kNoBlock && target == ctx.stop && ctx.stop_falls) {
      return true;
    }
    if ((rules_ & kGotoRuleContinue) != 0) {
      const Frame* loop = innermost_loop();
      if (loop != nullptr && target == loop->header) {
        return true;
      }
    }
    return (rules_ & kGotoRuleBreak) != 0 && !frames_.empty() && frames_.back().breaks &&
           frames_.back().follow != kNoBlock && target == frames_.back().follow;
  }

  /// W1b: a goto to `target` may print a copy of it instead. The target is small (at most
  /// kMaxCopiedStatements printed statements before its terminator; the `return` or branch exit it
  /// ends with is not counted), is not a loop header, and either returns or ends in
  /// a plain branch whose own edge leaves without a goto (falls out, breaks, continues) or goes to
  /// a block that may be copied in turn (one level). A copy changes no edge: the control-flow check
  /// verifies it like any printed block.
  [[nodiscard]] bool copyable(BlockId target, const Ctx& ctx) const {
    if ((rules_ & kGotoRuleCopy) == 0 || target >= function_.blocks.size() ||
        copies_ >= kMaxBlockCopies) {
      return false;
    }
    if ((rules_ & kGotoRuleCopyChain) != 0) {
      std::size_t chain_len = 0;
      std::size_t total_stmts = copy_chain_stmts_;
      copy_check_seen_ = copy_seen_;
      BlockId cur = target;
      for (;;) {
        if (cur >= function_.blocks.size() || loop_of_[cur] >= 0 ||
            function_.blocks[cur].statements.empty()) {
          return false;
        }
        if (std::find(copy_check_seen_.begin(), copy_check_seen_.end(), cur) !=
            copy_check_seen_.end()) {
          return false;
        }
        const std::size_t stmts = printed_statements(cur, kMaxCopiedStatements);
        if (stmts > kMaxCopiedStatements) {
          return false;
        }
        ++chain_len;
        total_stmts += stmts;
        if (static_cast<std::size_t>(copy_depth_) + chain_len > kMaxCopyChain ||
            copies_ + chain_len > kMaxBlockCopies || total_stmts > kMaxCopiedChainStatements) {
          return false;
        }
        copy_check_seen_.push_back(cur);
        const IrStatement& term = function_.blocks[cur].statements.back();
        if (term.op == IrOp::Return) {
          return true;
        }
        if (term.op != IrOp::Branch) {
          return false;
        }
        const BlockId next = term.a.block;
        if (std::find(copy_check_seen_.begin(), copy_check_seen_.end(), next) !=
            copy_check_seen_.end()) {
          return false;
        }
        if (exits_without_goto(next, ctx) || walkable(next, ctx)) {
          return true;
        }
        cur = next;
      }
    }
    if (copy_depth_ > 1 || loop_of_[target] >= 0 || function_.blocks[target].statements.empty()) {
      return false;
    }
    const IrStatement& terminator = function_.blocks[target].statements.back();
    if (terminator.op != IrOp::Return && terminator.op != IrOp::Branch) {
      return false;
    }
    if (printed_statements(target, kMaxCopiedStatements) > kMaxCopiedStatements) {
      return false;
    }
    if (terminator.op == IrOp::Return) {
      return true;
    }
    const BlockId next = terminator.a.block;
    if (next == target) {
      return false;
    }
    if (exits_without_goto(next, ctx) || walkable(next, ctx)) {
      return true;
    }
    if (copy_depth_ > 0 || next >= function_.blocks.size() || loop_of_[next] >= 0 ||
        function_.blocks[next].statements.empty()) {
      return false;
    }
    // One more level: the next block returns and is small. Both copies need a slot, or the branch
    // block would be copied and still end in a goto to the return block.
    return copies_ + 2 <= kMaxBlockCopies &&
           function_.blocks[next].statements.back().op == IrOp::Return &&
           printed_statements(next, kMaxCopiedStatements) <= kMaxCopiedStatements;
  }

  /// Prints a copy of `target` where a goto to it would be: its statements, then its exit.
  Next emit_copy(BlockId target, const Ctx& ctx) {
    ++copies_;
    ++copy_depth_;
    const std::size_t stmts =
        (rules_ & kGotoRuleCopyChain) != 0 ? printed_statements(target, kMaxCopiedStatements) : 0;
    copy_chain_stmts_ += stmts;
    copy_seen_.push_back(target);
    // A copy carries no label: the label, if any, stays on the block's first printing.
    push(std::string(), function_.blocks[target].address, make_tag(LineKind::Marker, target));
    const IrStatement& terminator = function_.blocks[target].statements.back();
    Next result = done(Outcome::Jumps);
    if (terminator.op == IrOp::Return) {
      emit_statements(target, true, false);
    } else {
      emit_statements(target, false, false);
      result = decide(terminator.a.block, ctx);
    }
    copy_seen_.pop_back();
    copy_chain_stmts_ -= stmts;
    --copy_depth_;
    return result;
  }

  /// Prints the region from `start` until it stops, and returns how it ended.
  Outcome region(BlockId start, const Ctx& ctx) {
    BlockId current = start;
    for (;;) {
      const Next next = emit_block(current, ctx);
      if (!next.walk) {
        return next.outcome;
      }
      current = next.block;
    }
  }

  /// One arm of a branch: the edge into it, then its region when it is walked.
  Outcome arm(BlockId start, const Ctx& ctx) {
    const Next first = decide(start, ctx);
    if (!first.walk) {
      return first.outcome;
    }
    return region(first.block, ctx);
  }

  // ---- blocks ----------------------------------------------------------------------------------

  /// A loop whose header is entered here is printed as a loop; its follow is then the next
  /// decision.
  Next emit_loop(const LoopInfo& loop, const Ctx& ctx) {
    const BlockId header = loop.header;
    const BlockId follow = loop.follow;
    frames_.push_back(Frame{true, header, follow, true});
    const bool test_form = (rules_ & kGotoRuleWhileTest) != 0 && loop.pure;
    if (test_form) {
      emitted_[header] = true;
      const bool negated = !loop.stay_taken;
      const std::string label = labelled_[header] ? names_[header] + ": " : std::string();
      const auto header_addr = branch_address_of(header);
      push(label + "while (" + condition_of(header, negated) + ") {", header_addr.value_or(0),
           make_tag(LineKind::WhileOpen, header, follow, negated, true), header_addr.has_value(),
           condition_addresses_of(header));
      ++depth_;
      const Ctx body{header, header, true};
      const Next first = decide(loop.stay, body);
      if (first.walk) {
        region(first.block, body);
      }
      --depth_;
    } else {
      // The header's label, if it has one, goes on its marker, the first line of the body: on the
      // `while (1)` as well it would be printed twice. Synthetic non-test loop headers do not
      // represent an instruction line, so keep `has_source_address` false (#402).
      push("while (1) {", function_.blocks[header].address,
           make_tag(LineKind::WhileOpen, header, follow, false, false), false);
      ++depth_;
      region(header, Ctx{header, header, true});
      --depth_;
    }
    push("}", 0, make_tag(LineKind::Close));
    frames_.pop_back();
    if (follow == kNoBlock) {
      return done(Outcome::Jumps);
    }
    return decide(follow, ctx);
  }

  Next emit_block(BlockId block, const Ctx& ctx) {
    if (too_deep_) {
      return done(Outcome::Jumps);
    }
    if ((rules_ & kGotoRuleLoop) != 0 && loop_of_[block] >= 0 && !emitted_[block] &&
        !loop_active(block)) {
      return emit_loop(loops_[static_cast<std::size_t>(loop_of_[block])], ctx);
    }
    emitted_[block] = true;
    const std::size_t marker =
        push(labelled_[block] ? names_[block] + ":" : std::string(),
             function_.blocks[block].address, make_tag(LineKind::Marker, block), false);
    const IrBlock& ir = function_.blocks[block];
    const IrStatement& terminator = ir.statements.back();
    Next result = done(Outcome::Jumps);
    switch (terminator.op) {
      case IrOp::Return:
        emit_statements(block, true, false);
        break;
      case IrOp::Branch:
        emit_statements(block, false, false);
        result = decide(terminator.a.block, ctx);
        break;
      case IrOp::CondBranch:
        emit_statements(block, false, true);
        result = conditional(block, ctx);
        break;
      case IrOp::Switch:
        emit_statements(block, false, false);
        result = switch_block(block, ctx);
        break;
      default:
        break;  // not reached for a valid graph (checked in prepare)
    }
    // A label needs a statement after it: an empty block gets an empty statement.
    if (labelled_[block] && lines_.size() == marker + 1) {
      lines_[marker].text += " ;";
    }
    return result;
  }

  /// The join of a branch or switch in `ctx`: Fall when the arms may fall out to it (it is the
  /// region's stop that falls, or it can be printed next), Jump when they must jump to it.
  [[nodiscard]] bool falls_to_join(BlockId join, const Ctx& ctx) const {
    if (join == kNoBlock || join >= function_.blocks.size()) {
      return false;
    }
    if (ctx.stop != kNoBlock && join == ctx.stop && ctx.stop_falls) {
      return true;
    }
    return walkable(join, ctx);
  }

  /// Whether an arm starting at `start` is short: a return, or an edge that prints as a jump (it is
  /// not walked here). Such an arm is printed first, so that the other arm, the rest of the region,
  /// continues in the caller's loop instead of nesting inside the first arm's recursion.
  [[nodiscard]] bool short_arm(BlockId start, const Ctx& ctx) const {
    const IrBlock& block = function_.blocks[start];
    if (!block.statements.empty() && block.statements.back().op == IrOp::Return) {
      return true;
    }
    return !walkable(start, ctx);
  }

  /// A compound condition found by compound_of: `test` is kNoBlock when there is none.
  struct Compound {
    BlockId test = kNoBlock;    ///< the second test, a target of the first branch
    BlockId inner = kNoBlock;   ///< the target of `test` that the first branch does not have
    BlockId shared = kNoBlock;  ///< the target both tests have
  };

  /// How the condition that enters one arm of a compound condition is written.
  struct CompoundArm {
    bool first_negated = false;   ///< the first test's condition is complemented
    bool second_negated = false;  ///< the second test's condition is complemented
    bool joined_by_or = false;    ///< `||`; otherwise `&&`
  };

  /// The compound condition that starts at the branch of `block`, if any (kGotoRuleCompound).
  [[nodiscard]] Compound compound_of(BlockId block) const {
    Compound none;
    if ((rules_ & kGotoRuleCompound) == 0) {
      return none;
    }
    const std::size_t count = function_.blocks.size();
    const IrStatement& branch = function_.blocks[block].statements.back();
    const BlockId targets[2] = {branch.b.block, block + 1};
    for (int i = 0; i < 2; ++i) {
      const BlockId test = targets[i];
      const BlockId other = targets[1 - i];
      if (test == block || test >= count || other >= count || test == other || emitted_[test] ||
          labelled_[test] || loop_of_[test] >= 0 || graph_.predecessors[test].size() != 1) {
        continue;
      }
      const IrBlock& ir = function_.blocks[test];
      const std::size_t size = ir.statements.size();
      if (size == 0 || ir.statements.back().op != IrOp::CondBranch ||
          !(size == 1 || (size == 2 && is_flag_setter(ir.statements[0])))) {
        continue;
      }
      const BlockId test_taken = ir.statements.back().b.block;
      const BlockId test_fall = test + 1;
      if (test_taken == test_fall || test_fall >= count || test_taken >= count) {
        continue;
      }
      BlockId inner = kNoBlock;
      if (test_taken == other) {
        inner = test_fall;
      } else if (test_fall == other) {
        inner = test_taken;
      }
      if (inner == kNoBlock || inner == block || inner == test) {
        continue;
      }
      return Compound{test, inner, other};
    }
    return none;
  }

  /// The condition that enters `arm_block` (the compound's inner or shared end). Control enters
  /// `inner` when the first test goes to the second and the second goes to `inner`: `a && b`.
  /// It enters `shared` when either goes there: `a || b`.
  [[nodiscard]] CompoundArm compound_arm(BlockId block, const Compound& compound,
                                         BlockId arm_block) const {
    const BlockId first_fall = block + 1;
    const BlockId second_fall = compound.test + 1;
    CompoundArm form;
    if (arm_block == compound.inner) {
      form.first_negated = compound.test == first_fall;
      form.second_negated = compound.inner == second_fall;
      form.joined_by_or = false;
    } else {
      form.first_negated = compound.shared == first_fall;
      form.second_negated = compound.shared == second_fall;
      form.joined_by_or = true;
    }
    return form;
  }

  /// One side of `&&` or `||`, in parentheses when it holds an operator that binds no tighter.
  [[nodiscard]] static std::string compound_part(const std::string& condition) {
    if (condition.find("&&") != std::string::npos || condition.find("||") != std::string::npos ||
        condition.find('?') != std::string::npos) {
      return "(" + condition + ")";
    }
    return condition;
  }

  /// An if on the condition of `block`. Its two arms are printed one level deeper. When an arm
  /// jumps (it never falls out), the `if` closes after that arm and the other arm continues at the
  /// level of the `if`, as the rest of the region: `if (c) { jump }` and then the rest. So a chain
  /// of checks does not nest deeper with each check, and it is walked by the caller's loop, not by
  /// recursion. Only when both arms fall out to the join is there an `else`.
  [[nodiscard]] bool is_frame_boundary(BlockId block) const {
    for (const Frame& frame : frames_) {
      if ((frame.header != kNoBlock && block == frame.header) ||
          (frame.follow != kNoBlock && block == frame.follow)) {
        return true;
      }
    }
    return false;
  }

  void collect_reachable(BlockId start, BlockId avoid, const Ctx& ctx, std::vector<bool>& mark,
                         std::vector<BlockId>& touched) const {
    touched.clear();
    if (start >= function_.blocks.size() || start == avoid || emitted_[start] ||
        (ctx.stop != kNoBlock && start == ctx.stop) || !dominators_[start].test(ctx.root) ||
        is_frame_boundary(start)) {
      return;
    }
    mark[start] = true;
    touched.push_back(start);
    std::size_t head = 0;
    while (head < touched.size() && touched.size() < kMaxJoinSearchBlocks) {
      const BlockId current = touched[head++];
      for (const BlockId succ : graph_.successors[current]) {
        if (succ >= function_.blocks.size() || succ == avoid || mark[succ] || emitted_[succ] ||
            (ctx.stop != kNoBlock && succ == ctx.stop) || !dominators_[succ].test(ctx.root) ||
            is_frame_boundary(succ)) {
          continue;
        }
        mark[succ] = true;
        touched.push_back(succ);
        if (touched.size() >= kMaxJoinSearchBlocks) {
          break;
        }
      }
    }
  }

  [[nodiscard]] BlockId choose_conditional_join(BlockId block, BlockId compound_test, BlockId arm_a,
                                                BlockId arm_b, const Ctx& ctx) const {
    const std::size_t count = function_.blocks.size();
    const BlockId pdom = ipdom_[block];
    if (pdom != kNoBlock && pdom < count && pdom != block) {
      return pdom;
    }
    if ((rules_ & kGotoRuleFallbackJoin) == 0) {
      return kNoBlock;
    }
    bool any_candidate = false;
    for (const BlockId candidate : dom_children_[block]) {
      if (candidate != block && candidate != compound_test && walkable(candidate, ctx)) {
        any_candidate = true;
        break;
      }
    }
    BlockId best = kNoBlock;
    if (any_candidate) {
      collect_reachable(arm_a, block, ctx, mark_a_, touched_a_);
      collect_reachable(arm_b, block, ctx, mark_b_, touched_b_);
      for (const BlockId candidate : dom_children_[block]) {
        if (candidate == block || candidate == compound_test || !walkable(candidate, ctx)) {
          continue;
        }
        const bool valid = candidate == arm_a   ? mark_b_[candidate]
                           : candidate == arm_b ? mark_a_[candidate]
                                                : (mark_a_[candidate] && mark_b_[candidate]);
        if (valid && (best == kNoBlock || rank_[candidate] < rank_[best])) {
          best = candidate;
        }
      }
      for (const BlockId b : touched_a_) {
        mark_a_[b] = false;
      }
      for (const BlockId b : touched_b_) {
        mark_b_[b] = false;
      }
    }
    if (best != kNoBlock) {
      return best;
    }
    if (ctx.stop != kNoBlock && ctx.stop_falls && ctx.stop != block) {
      return ctx.stop;
    }
    return kNoBlock;
  }

  [[nodiscard]] BlockId choose_switch_join(BlockId block, const std::vector<BlockId>& targets,
                                           const Ctx& ctx) const {
    const std::size_t count = function_.blocks.size();
    const BlockId pdom = ipdom_[block];
    if (pdom != kNoBlock && pdom < count && pdom != block) {
      return pdom;
    }
    if ((rules_ & kGotoRuleFallbackJoin) == 0) {
      return kNoBlock;
    }
    candidates_.clear();
    for (const BlockId candidate : dom_children_[block]) {
      if (candidate != block && walkable(candidate, ctx)) {
        candidates_.push_back(candidate);
      }
    }
    BlockId best = kNoBlock;
    if (!candidates_.empty() && targets.size() <= kMaxSwitchJoinTargets) {
      dirty_.clear();
      for (const BlockId target : targets) {
        collect_reachable(target, block, ctx, mark_a_, touched_a_);
        for (const BlockId b : touched_a_) {
          if (reach_count_[b] == 0) {
            dirty_.push_back(b);
          }
          ++reach_count_[b];
          mark_a_[b] = false;
        }
      }
      std::uint32_t best_count = 1;
      for (const BlockId candidate : candidates_) {
        const std::uint32_t c = reach_count_[candidate];
        if (c > best_count ||
            (c == best_count && c >= 2 && best != kNoBlock && rank_[candidate] < rank_[best])) {
          best_count = c;
          best = candidate;
        }
      }
      for (const BlockId b : dirty_) {
        reach_count_[b] = 0;
      }
    }
    if (best != kNoBlock) {
      return best;
    }
    if (ctx.stop != kNoBlock && ctx.stop_falls && ctx.stop != block) {
      return ctx.stop;
    }
    return kNoBlock;
  }

  Next emit_if_goto(BlockId block, BlockId taken, BlockId fall, const Ctx& ctx) {
    // Without the rule, the taken side is a goto and the fall-through goes on.
    LineTag jump = make_tag(LineKind::IfJump, block, taken);
    jump.jump = LineKind::Goto;
    const auto branch_addr = branch_address_of(block);
    push("if (" + condition_of(block, false) + ") goto " + names_[taken] + ";",
         branch_addr.value_or(0), jump, branch_addr.has_value(), condition_addresses_of(block));
    ++gotos_;
    return decide(fall, ctx);
  }

  [[nodiscard]] std::string format_arm_open(BlockId block, const Compound& compound, BlockId fall,
                                            BlockId arm_block) const {
    if (compound.test == kNoBlock) {
      // Whether the arm is the fall-through (its condition is the complement of the branch's).
      return "if (" + condition_of(block, arm_block == fall) + ") {";
    }
    const CompoundArm form = compound_arm(block, compound, arm_block);
    return "if (" + compound_part(condition_of(block, form.first_negated)) +
           (form.joined_by_or ? " || " : " && ") +
           compound_part(condition_of(compound.test, form.second_negated)) + ") {";
  }

  [[nodiscard]] LineTag make_arm_tag(BlockId block, const Compound& compound, BlockId fall,
                                     BlockId arm_block) const {
    if (compound.test == kNoBlock) {
      return make_tag(LineKind::IfOpen, block, kNoBlock, arm_block == fall);
    }
    const CompoundArm form = compound_arm(block, compound, arm_block);
    LineTag tag = make_tag(LineKind::IfOpen, block, kNoBlock, form.first_negated);
    tag.second = compound.test;
    tag.second_negated = form.second_negated;
    tag.second_or = form.joined_by_or;
    return tag;
  }

  // A test block printed inside the condition, never on its own: its instructions map to the
  // `if` line that says it.
  [[nodiscard]] std::vector<std::uint64_t> collect_folded(BlockId compound_test,
                                                          std::uint64_t address) const {
    std::vector<std::uint64_t> folded;
    if (compound_test == kNoBlock) {
      return folded;
    }
    const std::uint64_t entry = function_.blocks[compound_test].address;
    if ((entry != 0 || function_.address == 0) && entry != address) {
      folded.push_back(entry);
    }
    for (const IrStatement& statement : function_.blocks[compound_test].statements) {
      if ((statement.source_address != 0 || entry == 0) && statement.source_address != address &&
          std::find(folded.begin(), folded.end(), statement.source_address) == folded.end()) {
        folded.push_back(statement.source_address);
      }
    }
    return folded;
  }

  void finish_conditional_first_jumps(BlockId block, const Compound& compound, BlockId fall,
                                      BlockId first, std::optional<std::uint64_t> address,
                                      int depth, std::size_t first_begin) {
    // The first arm never falls out: `if (cond) { first }`, then the second arm is the rest here.
    const std::uint64_t addr = address.value_or(0);
    insert_line(first_begin, format_arm_open(block, compound, fall, first), addr,
                make_arm_tag(block, compound, fall, first), depth,
                collect_folded(compound.test, addr), address.has_value(),
                condition_addresses_of(block));
    push("}", 0, make_tag(LineKind::Close));
  }

  void finish_conditional_second(BlockId block, const Compound& compound, BlockId fall,
                                 BlockId first, BlockId second,
                                 std::optional<std::uint64_t> address, int depth,
                                 std::size_t first_begin, std::size_t first_end,
                                 std::size_t second_end, Outcome second_outcome) {
    const std::size_t second_length = second_end - first_end;
    const bool first_empty = first_end == first_begin;
    const bool second_empty = second_length == 0;
    const std::uint64_t addr = address.value_or(0);
    std::vector<std::uint64_t> folded = collect_folded(compound.test, addr);
    std::vector<std::uint64_t> cond_addrs = condition_addresses_of(block);

    if (second_outcome == Outcome::Jumps) {
      // The second arm jumps: `if (cond) { second }`, and the first arm, which falls out, follows
      // at the level of the `if`. The second arm is moved in front of the first.
      if (!first_empty) {
        std::rotate(lines_.begin() + static_cast<std::ptrdiff_t>(first_begin),
                    lines_.begin() + static_cast<std::ptrdiff_t>(first_end),
                    lines_.begin() + static_cast<std::ptrdiff_t>(second_end));
      }
      insert_line(first_begin, format_arm_open(block, compound, fall, second), addr,
                  make_arm_tag(block, compound, fall, second), depth, std::move(folded),
                  address.has_value(), std::move(cond_addrs));
      insert_line(first_begin + 1 + second_length, "}", 0, make_tag(LineKind::Close), depth);
      dedent_from(first_begin + 2 + second_length);
    } else if (first_empty && second_empty) {
      // Both arms are empty: the branch's two targets are the same block, the join. The test is
      // still printed, as an empty `if`, so that the printed code has the block's branch.
      insert_line(first_begin, format_arm_open(block, compound, fall, first), addr,
                  make_arm_tag(block, compound, fall, first), depth, std::move(folded),
                  address.has_value(), std::move(cond_addrs));
      push("}", 0, make_tag(LineKind::Close));
    } else if (first_empty) {
      insert_line(first_begin, format_arm_open(block, compound, fall, second), addr,
                  make_arm_tag(block, compound, fall, second), depth, std::move(folded),
                  address.has_value(), std::move(cond_addrs));
      push("}", 0, make_tag(LineKind::Close));
    } else if (second_empty) {
      insert_line(first_begin, format_arm_open(block, compound, fall, first), addr,
                  make_arm_tag(block, compound, fall, first), depth, std::move(folded),
                  address.has_value(), std::move(cond_addrs));
      push("}", 0, make_tag(LineKind::Close));
    } else {
      // Both arms fall out: `if (cond) { first } else { second }`, with the first printed first.
      insert_line(first_begin, format_arm_open(block, compound, fall, first), addr,
                  make_arm_tag(block, compound, fall, first), depth, std::move(folded),
                  address.has_value(), std::move(cond_addrs));
      insert_line(first_end + 1, "} else {", 0, make_tag(LineKind::Else), depth);
      push("}", 0, make_tag(LineKind::Close));
    }
  }

  Next conditional(BlockId block, const Ctx& ctx) {
    const IrStatement& branch = function_.blocks[block].statements.back();
    const BlockId taken = branch.b.block;
    const BlockId fall = block + 1;
    if ((rules_ & kGotoRuleIfElse) == 0) {
      return emit_if_goto(block, taken, fall, ctx);
    }
    // A compound condition: one target of the branch is a block that holds only its test, is
    // reached only from here, and shares its other target with this branch. Its two arms are then
    // `inner` (the test block's own target) and `shared`.
    const Compound compound = compound_of(block);
    // The two arms: the branch's targets, or for a compound condition its two ends.
    const BlockId arm_a = compound.test != kNoBlock ? compound.inner : taken;
    const BlockId arm_b = compound.test != kNoBlock ? compound.shared : fall;
    const BlockId join = choose_conditional_join(block, compound.test, arm_a, arm_b, ctx);
    const bool has_join = join != kNoBlock && join < function_.blocks.size();
    const bool falls = falls_to_join(join, ctx);
    const BlockId arm_stop = has_join ? join : kNoBlock;
    const auto address = branch_address_of(block);
    const int depth = depth_;
    const Ctx a_ctx{arm_a, arm_stop, falls};
    const Ctx b_ctx{arm_b, arm_stop, falls};

    // The arm printed first: a short one, when the other one is not short.
    const bool b_first = short_arm(arm_b, b_ctx) && !short_arm(arm_a, a_ctx);
    const BlockId first = b_first ? arm_b : arm_a;
    const BlockId second = b_first ? arm_a : arm_b;
    const Ctx& first_ctx = b_first ? b_ctx : a_ctx;
    const Ctx& second_ctx = b_first ? a_ctx : b_ctx;
    if (compound.test != kNoBlock) {
      emitted_[compound.test] = true;
    }

    const std::size_t first_begin = lines_.size();
    depth_ = depth + 1;
    const Outcome first_outcome = arm(first, first_ctx);
    depth_ = depth;
    const std::size_t first_end = lines_.size();

    if (first_outcome == Outcome::Jumps) {
      finish_conditional_first_jumps(block, compound, fall, first, address, depth, first_begin);
      return decide(second, ctx);
    }

    // The first arm falls out. The second arm is emitted too, one level deeper.
    depth_ = depth + 1;
    const Outcome second_outcome = arm(second, second_ctx);
    depth_ = depth;
    const std::size_t second_end = lines_.size();
    finish_conditional_second(block, compound, fall, first, second, address, depth, first_begin,
                              first_end, second_end, second_outcome);
    // The first arm fell out, so the join is next.
    if (!has_join) {
      return done(Outcome::Jumps);
    }
    return decide(join, ctx);
  }

  Next switch_block(BlockId block, const Ctx& ctx) {
    const IrStatement& terminator = function_.blocks[block].statements.back();
    const BlockId def = terminator.a.block;

    // Arms: one per distinct target, in the order the cases name them; the default is an arm too.
    std::vector<BlockId> targets;
    for (const IrSwitchCase& switch_case : terminator.switch_cases) {
      if (std::find(targets.begin(), targets.end(), switch_case.target_block) == targets.end()) {
        targets.push_back(switch_case.target_block);
      }
    }
    if (std::find(targets.begin(), targets.end(), def) == targets.end()) {
      targets.push_back(def);
    }

    const BlockId join = choose_switch_join(block, targets, ctx);
    const bool has_join = join != kNoBlock && join < function_.blocks.size() && join != block;
    const bool falls = falls_to_join(join, ctx);
    const BlockId arm_stop = has_join ? join : kNoBlock;

    frames_.push_back(
        Frame{false, kNoBlock, arm_stop,
              has_join && (rules_ & kGotoRuleSwitch) != 0 && (rules_ & kGotoRuleSwitchBreak) != 0,
              false});
    std::string operand = render_operand(function_, terminator.dest, literals_);
    push("switch (" + operand + ") {", function_.blocks[block].address,
         make_tag(LineKind::SwitchOpen, block, arm_stop));
    ++depth_;
    bool any_falls = false;
    for (const BlockId target : targets) {
      for (const IrSwitchCase& switch_case : terminator.switch_cases) {
        if (switch_case.target_block == target) {
          char value[32];
          std::snprintf(value, sizeof value, "0x%llx",
                        static_cast<unsigned long long>(switch_case.value));
          LineTag tag = make_tag(LineKind::Case);
          tag.value = switch_case.value;
          push(std::string("case ") + value + ":", 0, tag);
        }
      }
      if (target == def) {
        push("default:", 0, make_tag(LineKind::Default));
      }
      ++depth_;
      Outcome outcome = Outcome::Jumps;
      if ((rules_ & kGotoRuleSwitch) != 0) {
        outcome = arm(target, Ctx{target, arm_stop, falls});
      } else {
        emit_goto(target);  // without the rule, every arm is a goto to its target
      }
      if (outcome == Outcome::Falls) {
        push("break;", 0, make_tag(LineKind::Break, arm_stop));
        any_falls = true;
      }
      --depth_;
    }
    --depth_;
    push("}", 0, make_tag(LineKind::Close));
    const bool any_breaks = frames_.back().broke;
    frames_.pop_back();
    if ((!any_falls && !any_breaks) || !has_join) {
      return done(Outcome::Jumps);
    }
    return decide(join, ctx);
  }
};

}  // namespace

std::optional<GotoStructure> structure_with_gotos(
    const IrFunction& function, const std::map<std::uint64_t, std::string>* string_literals,
    std::uint32_t rules, std::string* refusal) {
  // The first run finds the labels; the second prints them. The structure is the same in both.
  std::vector<bool> targets;
  {
    Emitter first(function, string_literals, rules, {});
    if (!first.prepare() || !first.run()) {
      if (refusal != nullptr) {
        *refusal =
            first.refusal().empty() ? std::string("the graph is not valid") : first.refusal();
      }
      return std::nullopt;
    }
    targets = first.goto_targets();
  }
  Emitter second(function, string_literals, rules, std::move(targets));
  if (!second.prepare() || !second.run()) {
    if (refusal != nullptr) {
      *refusal =
          second.refusal().empty() ? std::string("the graph is not valid") : second.refusal();
    }
    return std::nullopt;
  }
  GotoStructure result;
  result.lines = second.lines();
  result.gotos = second.gotos();
  return result;
}

}  // namespace donkey::detail
