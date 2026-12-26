#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "donkey/analysis/analysis.h"
#include "donkey/analysis/diff.h"
#include "donkey/binary/image.h"
#include "donkey/project/carry.h"
#include "donkey/project/project.h"
#include "donkey/project/types.h"

#ifdef DONKEY_DIFF_V1_PATH

namespace {

using donkey::Project;

std::uint64_t current_process_id() {
#if defined(_WIN32)
  return static_cast<std::uint64_t>(GetCurrentProcessId());
#else
  return static_cast<std::uint64_t>(getpid());
#endif
}

class TempPath {
 public:
  explicit TempPath(const std::string& name) {
    static std::uint64_t counter = 0;
    const auto unique = std::to_string(current_process_id()) + "-" + std::to_string(++counter);
    path_ = std::filesystem::temp_directory_path() / ("donkey-" + name + "-" + unique + ".db");
  }
  ~TempPath() { remove(); }
  TempPath(const TempPath&) = delete;
  TempPath& operator=(const TempPath&) = delete;

  [[nodiscard]] std::string str() const { return path_.string(); }

  void remove() {
    std::error_code ignored;
    std::filesystem::remove(path_, ignored);
    std::filesystem::remove(path_.string() + "-wal", ignored);
    std::filesystem::remove(path_.string() + "-shm", ignored);
  }

 private:
  std::filesystem::path path_;
};

std::string normalized(std::string name) {
  if (name.size() > 1 && name.front() == '_') {
    name.erase(name.begin());
  }
  return name;
}

donkey::TypeDefinition scalar(donkey::TypeId id, donkey::TypeKind kind, const char* name,
                              std::uint64_t size, bool is_signed = false) {
  donkey::TypeDefinition definition;
  definition.id = id;
  definition.kind = kind;
  definition.name = name;
  definition.size = size;
  definition.is_signed = is_signed;
  return definition;
}

std::optional<std::uint64_t> function_address(const donkey::AnalysisResult& analysis,
                                              const std::string& name) {
  for (const donkey::Function& function : analysis.functions) {
    if (normalized(function.name) == name) {
      return function.address;
    }
  }
  return std::nullopt;
}

const donkey::DiffPair* pair_of(const donkey::DiffResult& diff, const std::string& old_name) {
  for (const donkey::DiffPair& pair : diff.matches) {
    if (normalized(pair.old_name) == old_name) {
      return &pair;
    }
  }
  return nullptr;
}

std::optional<std::string> annotation_text(const std::vector<donkey::Annotation>& annotations,
                                           donkey::AnnotationKind kind, std::uint64_t address) {
  for (const donkey::Annotation& annotation : annotations) {
    if (annotation.kind == kind && annotation.address == address) {
      return annotation.text;
    }
  }
  return std::nullopt;
}

bool has_reason(const std::vector<donkey::CarryItem>& items, const std::string& kind,
                std::uint64_t old_address, const std::string& reason) {
  return std::any_of(items.begin(), items.end(), [&](const donkey::CarryItem& item) {
    return item.kind == kind && item.old_address == old_address && item.reason == reason;
  });
}

/// A two-image project built from the G28 corpus pair, with a small type store
/// (int = 1, a function type returning int = 2, another function type = 3).
struct Fixture {
  TempPath db{"diff-carry"};
  std::unique_ptr<Project> project_holder;

  Project& project_ref() { return *project_holder; }
  donkey::LoadedBinary old_loaded;
  donkey::LoadedBinary new_loaded;
  donkey::AnalysisResult old_analysis;
  donkey::AnalysisResult new_analysis;
  donkey::DiffResult diff;
  std::int64_t old_id = 0;
  std::int64_t new_id = 0;

  bool setup() {
    auto old_result = donkey::load_binary(DONKEY_DIFF_V1_PATH);
    auto new_result = donkey::load_binary(DONKEY_DIFF_V2_PATH);
    EXPECT_TRUE(old_result.has_value()) << old_result.diagnostic().message;
    EXPECT_TRUE(new_result.has_value()) << new_result.diagnostic().message;
    if (!old_result || !new_result) {
      return false;
    }
    old_loaded = std::move(old_result.value());
    new_loaded = std::move(new_result.value());
    auto old_a = donkey::analyze(old_loaded.image, old_loaded.data);
    auto new_a = donkey::analyze(new_loaded.image, new_loaded.data);
    EXPECT_TRUE(old_a.has_value()) << old_a.diagnostic().message;
    EXPECT_TRUE(new_a.has_value()) << new_a.diagnostic().message;
    if (!old_a || !new_a) {
      return false;
    }
    old_analysis = std::move(old_a.value());
    new_analysis = std::move(new_a.value());
    auto matched = donkey::diff_images(old_loaded.image, old_loaded.data, old_analysis,
                                       new_loaded.image, new_loaded.data, new_analysis);
    EXPECT_TRUE(matched.has_value()) << matched.diagnostic().message;
    if (!matched) {
      return false;
    }
    diff = matched.value();
    auto opened = Project::create(db.str());
    EXPECT_TRUE(opened.has_value()) << opened.diagnostic().message;
    if (!opened) {
      return false;
    }
    project_holder = std::make_unique<Project>(std::move(opened.value()));
    auto old_import = project_ref().import(old_loaded, old_analysis);
    auto new_import = project_ref().import(new_loaded, new_analysis);
    EXPECT_TRUE(old_import.has_value()) << old_import.diagnostic().message;
    EXPECT_TRUE(new_import.has_value()) << new_import.diagnostic().message;
    if (!old_import || !new_import) {
      return false;
    }
    old_id = old_import.value();
    new_id = new_import.value();

    donkey::TypeTable table;
    table.put(scalar(donkey::TypeId(1), donkey::TypeKind::Integer, "int", 4, true));
    donkey::TypeDefinition function = scalar(donkey::TypeId(2), donkey::TypeKind::Function, "", 0);
    function.target = donkey::TypeId(1);
    table.put(function);
    donkey::TypeDefinition other = scalar(donkey::TypeId(3), donkey::TypeKind::Function, "", 0);
    other.target = donkey::TypeId(1);
    table.put(other);
    // A second distinct data type, for a library application that gets replaced.
    table.put(scalar(donkey::TypeId(4), donkey::TypeKind::Integer, "long", 8, true));
    EXPECT_TRUE(project_ref().replace_types(table).has_value());
    return true;
  }

  std::uint64_t old_function(const std::string& name) {
    const auto address = function_address(old_analysis, name);
    EXPECT_TRUE(address.has_value()) << name;
    return address.value_or(0);
  }

  std::uint64_t new_function(const std::string& name) {
    const donkey::DiffPair* pair = pair_of(diff, name);
    EXPECT_NE(pair, nullptr) << name;
    return pair != nullptr ? pair->new_address : 0;
  }

  void seed_annotation(std::int64_t image_id, donkey::AnnotationKind kind, std::uint64_t address,
                       const std::string& text) {
    auto written = project_ref().set_annotation(image_id, kind, address, text);
    EXPECT_TRUE(written.has_value()) << written.diagnostic().message;
  }

  std::vector<donkey::Annotation> new_annotations() {
    auto found = project_ref().annotations(new_id);
    EXPECT_TRUE(found.has_value()) << found.diagnostic().message;
    return found.has_value() ? found.value() : std::vector<donkey::Annotation>{};
  }

  donkey::Result<donkey::CarryReport> carry(bool apply) {
    return donkey::carry_annotations(*project_holder, old_id, new_id, diff, old_analysis, apply);
  }
};

}  // namespace

TEST(DiffCarry, RenamesCommentsTypesAndLocalNamesReachTheNewImage) {
  Fixture fixture;
  ASSERT_TRUE(fixture.setup());
  const std::uint64_t helper_old = fixture.old_function("diff_helper");
  const std::uint64_t changed_old = fixture.old_function("diff_changed");
  const std::uint64_t helper_new = fixture.new_function("diff_helper");
  const std::uint64_t changed_new = fixture.new_function("diff_changed");
  const donkey::DiffPair* helper_pair = pair_of(fixture.diff, "diff_helper");
  ASSERT_NE(helper_pair, nullptr);
  ASSERT_EQ(helper_pair->status, donkey::DiffStatus::Identical)
      << "the identical-only rules below need the unchanged helper to pair identical";
  const donkey::DiffPair* changed_pair = pair_of(fixture.diff, "diff_changed");
  ASSERT_NE(changed_pair, nullptr);
  ASSERT_EQ(changed_pair->status, donkey::DiffStatus::Changed);

  using donkey::AnnotationKind;
  fixture.seed_annotation(fixture.old_id, AnnotationKind::Rename, helper_old, "helper_renamed");
  fixture.seed_annotation(fixture.old_id, AnnotationKind::Comment, helper_old, "helper comment");
  fixture.seed_annotation(fixture.old_id, AnnotationKind::Bookmark, helper_old, "helper mark");
  fixture.seed_annotation(fixture.old_id, AnnotationKind::Comment, helper_old + 2,
                          "helper interior");
  fixture.seed_annotation(fixture.old_id, AnnotationKind::Rename, helper_old + 2,
                          "helper_interior_label");
  fixture.seed_annotation(fixture.old_id, AnnotationKind::FunctionStart, helper_old, "define");
  fixture.seed_annotation(fixture.old_id, AnnotationKind::CodeStart, helper_old, "code");
  fixture.seed_annotation(fixture.old_id, AnnotationKind::DataRange, helper_old, "1:1");
  fixture.seed_annotation(fixture.old_id, AnnotationKind::Rename, changed_old, "changed_renamed");
  fixture.seed_annotation(fixture.old_id, AnnotationKind::Comment, changed_old, "changed comment");
  fixture.seed_annotation(fixture.old_id, AnnotationKind::Comment, changed_old + 2,
                          "changed interior");
  ASSERT_TRUE(fixture.project_ref()
                  .set_local_name(fixture.old_id, helper_old, "arg:0", "value")
                  .has_value());
  ASSERT_TRUE(fixture.project_ref()
                  .set_local_name(fixture.old_id, changed_old, "arg:0", "changed_arg")
                  .has_value());
  ASSERT_TRUE(fixture.project_ref()
                  .set_type_application(fixture.old_id,
                                        donkey::TypeApplicationKind::FunctionPrototype, helper_old,
                                        donkey::TypeId(2))
                  .has_value());
  ASSERT_TRUE(fixture.project_ref()
                  .set_type_application(fixture.old_id,
                                        donkey::TypeApplicationKind::FunctionPrototype, changed_old,
                                        donkey::TypeId(2))
                  .has_value());
  ASSERT_TRUE(fixture.project_ref()
                  .set_type_application(fixture.old_id, donkey::TypeApplicationKind::DataSlot,
                                        helper_old + 4, donkey::TypeId(1))
                  .has_value());
  ASSERT_TRUE(fixture.project_ref()
                  .set_type_application(fixture.old_id, donkey::TypeApplicationKind::DataSlot,
                                        changed_old + 4, donkey::TypeId(1))
                  .has_value());

  auto dry = fixture.carry(false);
  ASSERT_TRUE(dry.has_value()) << dry.diagnostic().message;
  EXPECT_FALSE(dry.value().applied);
  EXPECT_TRUE(fixture.new_annotations().empty()) << "a dry run wrote annotations";

  auto applied = fixture.carry(true);
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().message;
  const donkey::CarryReport& report = applied.value();
  EXPECT_TRUE(report.applied);
  EXPECT_TRUE(report.conflicts.empty());

  const auto annotations = fixture.new_annotations();
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::Rename, helper_new),
            std::optional<std::string>("helper_renamed"));
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::Comment, helper_new),
            std::optional<std::string>("helper comment"));
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::Bookmark, helper_new),
            std::optional<std::string>("helper mark"));
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::Comment, helper_new + 2),
            std::optional<std::string>("helper interior"));
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::Rename, helper_new + 2), std::nullopt)
      << "an interior rename does not carry, even for an identical pair";
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::Rename, changed_new),
            std::optional<std::string>("changed_renamed"));
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::Comment, changed_new),
            std::optional<std::string>("changed comment"));
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::Comment, changed_new + 2), std::nullopt)
      << "an interior comment of a changed pair does not carry";
  // Function/code/data annotations never carry (pinned by rule).
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::FunctionStart, helper_new), std::nullopt);
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::CodeStart, helper_new), std::nullopt);
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::DataRange, helper_new), std::nullopt);
  EXPECT_TRUE(has_reason(report.skipped, "function", helper_old, "never_carried_by_rule"));
  EXPECT_TRUE(has_reason(report.skipped, "code", helper_old, "never_carried_by_rule"));
  EXPECT_TRUE(has_reason(report.skipped, "data", helper_old, "never_carried_by_rule"));
  EXPECT_TRUE(
      has_reason(report.skipped, "comment", changed_old + 2, "interior_of_non_identical_pair"));
  EXPECT_TRUE(
      has_reason(report.skipped, "local_name", changed_old, "local_name_not_identical_pair"));

  auto locals = fixture.project_ref().local_names(fixture.new_id);
  ASSERT_TRUE(locals.has_value());
  ASSERT_EQ(locals.value().size(), 1U);
  EXPECT_EQ(locals.value()[0].function_address, helper_new);
  EXPECT_EQ(locals.value()[0].variable, "arg:0");
  EXPECT_EQ(locals.value()[0].name, "value");

  auto types = fixture.project_ref().type_applications(fixture.new_id);
  ASSERT_TRUE(types.has_value());
  ASSERT_EQ(types.value().size(), 3U)
      << "helper prototype, changed prototype and the helper data slot carry";
  const auto find_type = [&types](donkey::TypeApplicationKind kind, std::uint64_t address) {
    for (const donkey::TypeApplication& application : types.value()) {
      if (application.kind == kind && application.address == address) {
        return std::optional<donkey::TypeApplication>(application);
      }
    }
    return std::optional<donkey::TypeApplication>{};
  };
  const auto helper_prototype =
      find_type(donkey::TypeApplicationKind::FunctionPrototype, helper_new);
  ASSERT_TRUE(helper_prototype.has_value());
  EXPECT_EQ(helper_prototype->type_id, donkey::TypeId(2));
  EXPECT_EQ(helper_prototype->source, donkey::TypeProvenance::User);
  EXPECT_TRUE(find_type(donkey::TypeApplicationKind::FunctionPrototype, changed_new).has_value());
  const auto helper_slot = find_type(donkey::TypeApplicationKind::DataSlot, helper_new + 4);
  ASSERT_TRUE(helper_slot.has_value());
  EXPECT_EQ(helper_slot->type_id, donkey::TypeId(1));
  EXPECT_EQ(find_type(donkey::TypeApplicationKind::DataSlot, changed_new + 4), std::nullopt);
}

TEST(DiffCarry, DryRunWritesNothing) {
  Fixture fixture;
  ASSERT_TRUE(fixture.setup());
  const std::uint64_t helper_old = fixture.old_function("diff_helper");
  fixture.seed_annotation(fixture.old_id, donkey::AnnotationKind::Rename, helper_old,
                          "helper_renamed");
  ASSERT_TRUE(fixture.project_ref()
                  .set_local_name(fixture.old_id, helper_old, "arg:0", "value")
                  .has_value());
  ASSERT_TRUE(fixture.project_ref()
                  .set_type_application(fixture.old_id,
                                        donkey::TypeApplicationKind::FunctionPrototype, helper_old,
                                        donkey::TypeId(2))
                  .has_value());

  const auto before_annotations = fixture.new_annotations();
  auto report = fixture.carry(false);
  ASSERT_TRUE(report.has_value()) << report.diagnostic().message;
  EXPECT_FALSE(report.value().applied);
  EXPECT_EQ(report.value().carried.size(), 3U);
  const auto after_annotations = fixture.new_annotations();
  ASSERT_EQ(after_annotations.size(), before_annotations.size());
  EXPECT_TRUE(after_annotations.empty());
  auto locals = fixture.project_ref().local_names(fixture.new_id);
  ASSERT_TRUE(locals.has_value());
  EXPECT_TRUE(locals.value().empty());
  auto types = fixture.project_ref().type_applications(fixture.new_id);
  ASSERT_TRUE(types.has_value());
  EXPECT_TRUE(types.value().empty());
}

TEST(DiffCarry, ExistingUserWorkOnTheNewImageIsKept) {
  Fixture fixture;
  ASSERT_TRUE(fixture.setup());
  const std::uint64_t helper_old = fixture.old_function("diff_helper");
  const std::uint64_t helper_new = fixture.new_function("diff_helper");
  using donkey::AnnotationKind;
  fixture.seed_annotation(fixture.old_id, AnnotationKind::Rename, helper_old, "old helper name");
  fixture.seed_annotation(fixture.old_id, AnnotationKind::Comment, helper_old, "old comment");
  fixture.seed_annotation(fixture.new_id, AnnotationKind::Rename, helper_new, "new helper name");
  ASSERT_TRUE(fixture.project_ref()
                  .set_local_name(fixture.old_id, helper_old, "arg:0", "old_value")
                  .has_value());
  ASSERT_TRUE(fixture.project_ref()
                  .set_local_name(fixture.new_id, helper_new, "arg:0", "new_value")
                  .has_value());
  ASSERT_TRUE(fixture.project_ref()
                  .set_type_application(fixture.old_id,
                                        donkey::TypeApplicationKind::FunctionPrototype, helper_old,
                                        donkey::TypeId(2))
                  .has_value());
  ASSERT_TRUE(fixture.project_ref()
                  .set_type_application(fixture.new_id,
                                        donkey::TypeApplicationKind::FunctionPrototype, helper_new,
                                        donkey::TypeId(3))
                  .has_value());
  // A library application on the new image is not a conflict: the carried
  // user application replaces it.
  ASSERT_TRUE(fixture.project_ref()
                  .set_type_application(fixture.old_id, donkey::TypeApplicationKind::DataSlot,
                                        helper_old + 4, donkey::TypeId(1))
                  .has_value());
  ASSERT_TRUE(fixture.project_ref()
                  .set_type_application(fixture.new_id, donkey::TypeApplicationKind::DataSlot,
                                        helper_new + 4, donkey::TypeId(4),
                                        donkey::TypeProvenance::Library)
                  .has_value());

  auto applied = fixture.carry(true);
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().message;
  const donkey::CarryReport& report = applied.value();
  EXPECT_TRUE(has_reason(report.conflicts, "rename", helper_old, "existing_user_annotation"));
  EXPECT_TRUE(has_reason(report.conflicts, "local_name", helper_old, "existing_user_annotation"));
  EXPECT_TRUE(
      has_reason(report.conflicts, "type_application", helper_old, "existing_type_application"));

  const auto annotations = fixture.new_annotations();
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::Rename, helper_new),
            std::optional<std::string>("new helper name"))
      << "existing work was overwritten";
  EXPECT_EQ(annotation_text(annotations, AnnotationKind::Comment, helper_new),
            std::optional<std::string>("old comment"));

  auto locals = fixture.project_ref().local_names(fixture.new_id);
  ASSERT_TRUE(locals.has_value());
  ASSERT_EQ(locals.value().size(), 1U);
  EXPECT_EQ(locals.value()[0].name, "new_value");

  auto types = fixture.project_ref().type_applications(fixture.new_id);
  ASSERT_TRUE(types.has_value());
  for (const donkey::TypeApplication& application : types.value()) {
    if (application.kind == donkey::TypeApplicationKind::FunctionPrototype) {
      EXPECT_EQ(application.type_id, donkey::TypeId(3)) << "the new prototype was overwritten";
    }
    if (application.kind == donkey::TypeApplicationKind::DataSlot) {
      EXPECT_EQ(application.type_id, donkey::TypeId(1)) << "the library slot was not replaced";
      EXPECT_EQ(application.source, donkey::TypeProvenance::User);
    }
  }
}

TEST(DiffCarry, AmbiguousAndRemovedFunctionsCarryNothing) {
  Fixture fixture;
  ASSERT_TRUE(fixture.setup());
  const std::uint64_t removed_old = fixture.old_function("diff_removed");
  fixture.seed_annotation(fixture.old_id, donkey::AnnotationKind::Rename, removed_old,
                          "removed_name");
  fixture.seed_annotation(fixture.old_id, donkey::AnnotationKind::Comment, removed_old,
                          "removed comment");
#ifndef _MSC_VER
  const std::uint64_t twin_old = fixture.old_function("diff_twin_a");
  fixture.seed_annotation(fixture.old_id, donkey::AnnotationKind::Rename, twin_old, "twin_name");
#endif

  auto applied = fixture.carry(true);
  ASSERT_TRUE(applied.has_value()) << applied.diagnostic().message;
  const donkey::CarryReport& report = applied.value();
  EXPECT_TRUE(has_reason(report.skipped, "rename", removed_old, "removed_function"));
  EXPECT_TRUE(has_reason(report.skipped, "comment", removed_old, "removed_function"));
#ifndef _MSC_VER
  EXPECT_TRUE(has_reason(report.skipped, "rename", twin_old, "ambiguous_function"));
#endif
  for (const donkey::Annotation& annotation : fixture.new_annotations()) {
    EXPECT_NE(annotation.text, "removed_name");
    EXPECT_NE(annotation.text, "removed comment");
#ifndef _MSC_VER
    EXPECT_NE(annotation.text, "twin_name");
#endif
  }
}

TEST(DiffCarry, SameImageIsRefused) {
  Fixture fixture;
  ASSERT_TRUE(fixture.setup());
  auto same = donkey::carry_annotations(fixture.project_ref(), fixture.old_id, fixture.old_id,
                                        fixture.diff, fixture.old_analysis, false);
  ASSERT_FALSE(same.has_value());
  EXPECT_EQ(same.diagnostic().code, "diff.same_image");
  auto missing = donkey::carry_annotations(fixture.project_ref(), fixture.old_id, 9999,
                                           fixture.diff, fixture.old_analysis, false);
  ASSERT_FALSE(missing.has_value());
  EXPECT_EQ(missing.diagnostic().code, "project.image_missing");
}

TEST(DiffCarry, ReapplyLeavesTheProjectUnchanged) {
  Fixture fixture;
  ASSERT_TRUE(fixture.setup());
  const std::uint64_t helper_old = fixture.old_function("diff_helper");
  const std::uint64_t helper_new = fixture.new_function("diff_helper");
  fixture.seed_annotation(fixture.old_id, donkey::AnnotationKind::Rename, helper_old, "old name");
  fixture.seed_annotation(fixture.old_id, donkey::AnnotationKind::Comment, helper_old,
                          "old comment");
  fixture.seed_annotation(fixture.new_id, donkey::AnnotationKind::Rename, helper_new, "new name");

  auto first = fixture.carry(true);
  ASSERT_TRUE(first.has_value()) << first.diagnostic().message;
  EXPECT_EQ(first.value().conflicts.size(), 1U);
  const auto after_first = fixture.new_annotations();

  auto second = fixture.carry(true);
  ASSERT_TRUE(second.has_value()) << second.diagnostic().message;
  EXPECT_TRUE(second.value().carried.empty()) << "a re-apply carried anything again";
  EXPECT_EQ(second.value().conflicts.size(), 1U) << "the conflict did not stay a conflict";
  EXPECT_TRUE(has_reason(second.value().skipped, "comment", helper_old, "already_present"));
  const auto after_second = fixture.new_annotations();
  ASSERT_EQ(after_second.size(), after_first.size());
  for (std::size_t i = 0; i < after_first.size(); ++i) {
    EXPECT_EQ(after_second[i].kind, after_first[i].kind);
    EXPECT_EQ(after_second[i].address, after_first[i].address);
    EXPECT_EQ(after_second[i].text, after_first[i].text);
  }
}

TEST(DiffCarry, FailedApplyRollsBackEveryWrite) {
  Fixture fixture;
  ASSERT_TRUE(fixture.setup());
  const std::uint64_t helper_old = fixture.old_function("diff_helper");
  const std::uint64_t changed_old = fixture.old_function("diff_changed");
  fixture.seed_annotation(fixture.old_id, donkey::AnnotationKind::Comment, helper_old,
                          "helper comment");
  fixture.seed_annotation(fixture.old_id, donkey::AnnotationKind::Rename, changed_old,
                          "changed_name");
  // A target the storage integer cannot hold makes the second write fail;
  // the first (sorted by old address, the helper is first) must roll back.
  donkey::DiffResult broken = fixture.diff;
  for (donkey::DiffPair& pair : broken.matches) {
    if (pair.old_address == changed_old) {
      pair.new_address = 0xFFFFFFFFFFFFFFFFULL;
    }
  }
  auto applied = donkey::carry_annotations(fixture.project_ref(), fixture.old_id, fixture.new_id,
                                           broken, fixture.old_analysis, true);
  ASSERT_FALSE(applied.has_value());
  EXPECT_TRUE(fixture.new_annotations().empty())
      << "a failed apply left the helper comment behind (not all-or-nothing)";
}

TEST(DiffCarry, WrappingInteriorTargetIsSkippedSafely) {
  Fixture fixture;
  ASSERT_TRUE(fixture.setup());
  const std::uint64_t helper_old = fixture.old_function("diff_helper");
  const donkey::DiffPair* helper_pair = pair_of(fixture.diff, "diff_helper");
  ASSERT_NE(helper_pair, nullptr);
  ASSERT_GE(helper_pair->old_size, 2U);
  const std::uint64_t interior_old = helper_old + 1U;
  fixture.seed_annotation(fixture.old_id, donkey::AnnotationKind::Comment, interior_old,
                          "wrapping interior");
  donkey::DiffResult broken = fixture.diff;
  for (donkey::DiffPair& pair : broken.matches) {
    if (pair.old_address == helper_old) {
      pair.status = donkey::DiffStatus::Identical;
      pair.new_address = ~std::uint64_t{0};
      pair.new_size = 0x10;
    }
  }
  auto report = donkey::carry_annotations(fixture.project_ref(), fixture.old_id, fixture.new_id,
                                          broken, fixture.old_analysis, false);
  ASSERT_TRUE(report.has_value()) << report.diagnostic().message;
  EXPECT_TRUE(report.value().carried.empty());
  EXPECT_TRUE(
      has_reason(report.value().skipped, "comment", interior_old, "interior_outside_new_function"));
}

#endif  // DONKEY_DIFF_V1_PATH
