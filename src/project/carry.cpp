#include "donkey/project/carry.h"

#include <algorithm>
#include <map>
#include <tuple>
#include <utility>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

const DiffPair* pair_at_start(const std::map<std::uint64_t, const DiffPair*>& by_start,
                              std::uint64_t address) {
  const auto found = by_start.find(address);
  return found == by_start.end() ? nullptr : found->second;
}

const DiffPair* pair_containing(const DiffResult& diff, std::uint64_t address) {
  for (const DiffPair& pair : diff.matches) {
    if (pair.old_size != 0 && address >= pair.old_address &&
        address - pair.old_address < pair.old_size) {
      return &pair;
    }
  }
  return nullptr;
}

void set_match(CarryItem& item, const DiffPair* pair) {
  if (pair == nullptr) {
    return;
  }
  item.match_status = pair->status;
  item.match_evidence = pair->evidence;
}

/// Why an item at `address` carries nothing when no pair was found for it.
std::string no_pair_reason(std::uint64_t address, const DiffResult& diff,
                           const AnalysisResult& old_analysis) {
  const Function* function = nullptr;
  for (const Function& candidate : old_analysis.functions) {
    if (candidate.address == address) {
      function = &candidate;
      break;
    }
    if (candidate.has_extent && address > candidate.address && address < candidate.end_address) {
      function = &candidate;
      break;
    }
  }
  if (function == nullptr) {
    return "no_paired_function";
  }
  for (const DiffAmbiguous& group : diff.ambiguous) {
    if (std::find(group.old_candidates.begin(), group.old_candidates.end(), function->address) !=
        group.old_candidates.end()) {
      return "ambiguous_function";
    }
  }
  for (const DiffFunctionRef& ref : diff.removed) {
    if (ref.address == function->address) {
      return "removed_function";
    }
  }
  return "no_paired_function";
}

void finish(CarryItem& item, CarryOutcome outcome, const std::string& reason) {
  item.outcome = outcome;
  item.reason = reason;
}

Result<CarryReport> compute_plan(Project& project, std::int64_t old_image_id,
                                 std::int64_t new_image_id, const DiffResult& diff,
                                 const AnalysisResult& old_analysis) {
  auto old_annotations = project.annotations(old_image_id);
  if (!old_annotations) {
    return make_error<CarryReport>(old_annotations.diagnostic().status,
                                   old_annotations.diagnostic().code,
                                   old_annotations.diagnostic().message);
  }
  auto new_annotations = project.annotations(new_image_id);
  if (!new_annotations) {
    return make_error<CarryReport>(new_annotations.diagnostic().status,
                                   new_annotations.diagnostic().code,
                                   new_annotations.diagnostic().message);
  }
  auto old_locals = project.local_names(old_image_id);
  if (!old_locals) {
    return make_error<CarryReport>(old_locals.diagnostic().status, old_locals.diagnostic().code,
                                   old_locals.diagnostic().message);
  }
  auto new_locals = project.local_names(new_image_id);
  if (!new_locals) {
    return make_error<CarryReport>(new_locals.diagnostic().status, new_locals.diagnostic().code,
                                   new_locals.diagnostic().message);
  }
  auto old_types = project.type_applications(old_image_id);
  if (!old_types) {
    return make_error<CarryReport>(old_types.diagnostic().status, old_types.diagnostic().code,
                                   old_types.diagnostic().message);
  }
  auto new_types = project.type_applications(new_image_id);
  if (!new_types) {
    return make_error<CarryReport>(new_types.diagnostic().status, new_types.diagnostic().code,
                                   new_types.diagnostic().message);
  }

  std::map<std::uint64_t, const DiffPair*> by_start;
  for (const DiffPair& pair : diff.matches) {
    by_start.emplace(pair.old_address, &pair);
  }
  std::map<std::pair<AnnotationKind, std::uint64_t>, std::string> new_annotation_text;
  for (const Annotation& annotation : new_annotations.value()) {
    new_annotation_text.emplace(std::make_pair(annotation.kind, annotation.address),
                                annotation.text);
  }
  std::map<std::pair<std::uint64_t, std::string>, std::string> new_local_text;
  for (const LocalName& local : new_locals.value()) {
    new_local_text.emplace(std::make_pair(local.function_address, local.variable), local.name);
  }
  std::map<std::pair<TypeApplicationKind, std::uint64_t>, TypeApplication> new_type_by_key;
  for (const TypeApplication& application : new_types.value()) {
    new_type_by_key.emplace(std::make_pair(application.kind, application.address), application);
  }

  std::vector<CarryItem> items;

  for (const Annotation& annotation : old_annotations.value()) {
    CarryItem item;
    item.kind = annotation_kind_name(annotation.kind);
    item.annotation_kind = annotation.kind;
    item.old_address = annotation.address;
    item.text = annotation.text;
    const DiffPair* at_start = pair_at_start(by_start, annotation.address);
    const DiffPair* containing =
        at_start != nullptr ? at_start : pair_containing(diff, annotation.address);
    set_match(item, containing);
    if (annotation.kind == AnnotationKind::FunctionStart ||
        annotation.kind == AnnotationKind::CodeStart ||
        annotation.kind == AnnotationKind::DataRange) {
      // These assert analysis facts about the old build; they never carry.
      finish(item, CarryOutcome::Skipped, "never_carried_by_rule");
      items.push_back(std::move(item));
      continue;
    }
    std::optional<std::uint64_t> target;
    if (at_start != nullptr) {
      target = at_start->new_address;
    } else if (containing != nullptr) {
      if (annotation.kind == AnnotationKind::Rename) {
        finish(item, CarryOutcome::Skipped, "rename_not_at_function_start");
        items.push_back(std::move(item));
        continue;
      }
      if (containing->status != DiffStatus::Identical) {
        finish(item, CarryOutcome::Skipped, "interior_of_non_identical_pair");
        items.push_back(std::move(item));
        continue;
      }
      const std::uint64_t offset = annotation.address - containing->old_address;
      std::uint64_t computed_target = 0;
      if (containing->new_size == 0 || offset >= containing->new_size ||
          checked::add_overflow(containing->new_address, offset, computed_target)) {
        finish(item, CarryOutcome::Skipped, "interior_outside_new_function");
        items.push_back(std::move(item));
        continue;
      }
      target = computed_target;
    } else {
      finish(item, CarryOutcome::Skipped, no_pair_reason(annotation.address, diff, old_analysis));
      items.push_back(std::move(item));
      continue;
    }
    item.new_address = target;
    const auto existing = new_annotation_text.find(std::make_pair(annotation.kind, target.value()));
    if (existing == new_annotation_text.end()) {
      finish(item, CarryOutcome::Carried, "");
    } else if (existing->second == annotation.text) {
      finish(item, CarryOutcome::Skipped, "already_present");
    } else {
      finish(item, CarryOutcome::Conflict, "existing_user_annotation");
    }
    items.push_back(std::move(item));
  }

  for (const LocalName& local : old_locals.value()) {
    CarryItem item;
    item.kind = "local_name";
    item.old_address = local.function_address;
    item.text = local.name;
    item.variable = local.variable;
    const DiffPair* at_start = pair_at_start(by_start, local.function_address);
    if (at_start == nullptr) {
      const DiffPair* containing = pair_containing(diff, local.function_address);
      set_match(item, containing);
      finish(item, CarryOutcome::Skipped,
             containing != nullptr ? "local_name_not_at_function_start"
                                   : no_pair_reason(local.function_address, diff, old_analysis));
      items.push_back(std::move(item));
      continue;
    }
    set_match(item, at_start);
    if (at_start->status != DiffStatus::Identical) {
      finish(item, CarryOutcome::Skipped, "local_name_not_identical_pair");
      items.push_back(std::move(item));
      continue;
    }
    item.new_address = at_start->new_address;
    const auto existing =
        new_local_text.find(std::make_pair(at_start->new_address, local.variable));
    if (existing == new_local_text.end()) {
      finish(item, CarryOutcome::Carried, "");
    } else if (existing->second == local.name) {
      finish(item, CarryOutcome::Skipped, "already_present");
    } else {
      finish(item, CarryOutcome::Conflict, "existing_user_annotation");
    }
    items.push_back(std::move(item));
  }

  for (const TypeApplication& application : old_types.value()) {
    CarryItem item;
    item.kind = "type_application";
    item.old_address = application.address;
    item.type_kind = application.kind;
    item.type_id = application.type_id;
    std::optional<std::uint64_t> target;
    if (application.kind == TypeApplicationKind::FunctionPrototype) {
      const DiffPair* at_start = pair_at_start(by_start, application.address);
      if (at_start == nullptr) {
        const DiffPair* containing = pair_containing(diff, application.address);
        set_match(item, containing);
        finish(item, CarryOutcome::Skipped,
               containing != nullptr ? "prototype_not_at_function_start"
                                     : no_pair_reason(application.address, diff, old_analysis));
        items.push_back(std::move(item));
        continue;
      }
      set_match(item, at_start);
      target = at_start->new_address;
    } else {
      const DiffPair* containing = pair_containing(diff, application.address);
      if (containing == nullptr) {
        finish(item, CarryOutcome::Skipped,
               no_pair_reason(application.address, diff, old_analysis));
        items.push_back(std::move(item));
        continue;
      }
      set_match(item, containing);
      if (containing->status != DiffStatus::Identical) {
        finish(item, CarryOutcome::Skipped, "data_slot_not_identical_pair");
        items.push_back(std::move(item));
        continue;
      }
      const std::uint64_t offset = application.address - containing->old_address;
      std::uint64_t computed_target = 0;
      if (containing->new_size == 0 || offset >= containing->new_size ||
          checked::add_overflow(containing->new_address, offset, computed_target)) {
        finish(item, CarryOutcome::Skipped, "interior_outside_new_function");
        items.push_back(std::move(item));
        continue;
      }
      target = computed_target;
    }
    item.new_address = target;
    const auto existing = new_type_by_key.find(std::make_pair(application.kind, target.value()));
    if (existing == new_type_by_key.end() || existing->second.source == TypeProvenance::Library) {
      // A library application is replaced by the carried one (the precedence
      // set_type_application encodes); anything else's is kept.
      finish(item, CarryOutcome::Carried, "");
    } else if (existing->second.type_id == application.type_id) {
      finish(item, CarryOutcome::Skipped, "already_present");
    } else {
      finish(item, CarryOutcome::Conflict, "existing_type_application");
    }
    items.push_back(std::move(item));
  }

  std::sort(items.begin(), items.end(), [](const CarryItem& left, const CarryItem& right) {
    const auto key = [](const CarryItem& item) {
      return std::make_tuple(item.old_address, item.kind, item.variable,
                             item.type_kind.has_value() ? static_cast<int>(*item.type_kind) : 9,
                             item.text);
    };
    return key(left) < key(right);
  });

  CarryReport report;
  report.old_image_id = old_image_id;
  report.new_image_id = new_image_id;
  report.partial = diff.partial;
  for (CarryItem& item : items) {
    switch (item.outcome) {
      case CarryOutcome::Carried:
        report.carried.push_back(std::move(item));
        break;
      case CarryOutcome::Skipped:
        report.skipped.push_back(std::move(item));
        break;
      case CarryOutcome::Conflict:
        report.conflicts.push_back(std::move(item));
        break;
    }
  }
  return report;
}

Result<void> write_carried(Project& project, std::int64_t new_image_id,
                           const std::vector<CarryItem>& carried) {
  for (const CarryItem& item : carried) {
    Result<void> written;
    if (item.annotation_kind.has_value()) {
      written = project.set_annotation(new_image_id, *item.annotation_kind,
                                       item.new_address.value(), item.text);
    } else if (item.kind == "local_name") {
      written =
          project.set_local_name(new_image_id, item.new_address.value(), item.variable, item.text);
    } else if (item.type_kind.has_value()) {
      std::optional<TypeProvenance> kept;
      written =
          project.set_type_application(new_image_id, *item.type_kind, item.new_address.value(),
                                       item.type_id, TypeProvenance::User, &kept);
      if (written && kept.has_value()) {
        // The plan saw no non-library application at this target; one
        // appearing now means the plan is stale, so roll everything back
        // rather than overwrite work that was not in the report.
        return make_void_error(Status::InternalError, "project.carry_conflict",
                               "a type application appeared at a carry target during the "
                               "carry; nothing was written");
      }
    } else {
      return make_void_error(Status::InternalError, "project.carry_conflict",
                             "a carried item has no write rule");
    }
    if (!written) {
      return written;
    }
  }
  return Result<void>();
}

}  // namespace

Result<CarryReport> carry_annotations(Project& project, std::int64_t old_image_id,
                                      std::int64_t new_image_id, const DiffResult& diff,
                                      const AnalysisResult& old_analysis, bool apply) {
  if (old_image_id == new_image_id) {
    return make_error<CarryReport>(Status::InvalidInput, "diff.same_image",
                                   "the old and new image ids are the same");
  }
  auto images = project.images();
  if (!images) {
    return make_error<CarryReport>(images.diagnostic().status, images.diagnostic().code,
                                   images.diagnostic().message);
  }
  const auto present = [&images](std::int64_t id) {
    return std::any_of(images.value().begin(), images.value().end(),
                       [id](const ProjectImage& image) { return image.id == id; });
  };
  if (!present(old_image_id) || !present(new_image_id)) {
    return make_error<CarryReport>(Status::InvalidInput, "project.image_missing",
                                   "no image with that id in the project");
  }

  if (!apply) {
    return compute_plan(project, old_image_id, new_image_id, diff, old_analysis);
  }

  std::optional<CarryReport> planned;
  auto committed = project.write_transaction([&]() -> Result<void> {
    auto plan = compute_plan(project, old_image_id, new_image_id, diff, old_analysis);
    if (!plan) {
      return make_void_error(plan.diagnostic().status, plan.diagnostic().code,
                             plan.diagnostic().message);
    }
    planned = plan.value();
    return write_carried(project, new_image_id, planned->carried);
  });
  if (!committed) {
    return make_error<CarryReport>(committed.diagnostic().status, committed.diagnostic().code,
                                   committed.diagnostic().message);
  }
  CarryReport report = std::move(planned.value());
  report.applied = true;
  return report;
}

}  // namespace donkey
