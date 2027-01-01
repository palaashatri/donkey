#include <gtest/gtest.h>
#include <sqlite3.h>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <limits>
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
#include "donkey/binary/image.h"
#include "donkey/project/interchange.h"
#include "donkey/project/project.h"
#include "donkey/project/types.h"

namespace {

using donkey::AnalysisResult;
using donkey::Annotation;
using donkey::AnnotationBundle;
using donkey::AnnotationImportLimits;
using donkey::AnnotationImportOptions;
using donkey::AnnotationKind;
using donkey::LoadedBinary;
using donkey::LocalName;
using donkey::LocalType;
using donkey::Project;
using donkey::Status;
using donkey::TypeApplication;
using donkey::TypeApplicationKind;
using donkey::TypeDefinition;
using donkey::TypeEnumerator;
using donkey::TypeField;
using donkey::TypeId;
using donkey::TypeKind;
using donkey::TypeLibraryLoad;
using donkey::TypeLibraryRecord;
using donkey::TypeProvenance;
using donkey::TypeTable;

constexpr const char* kShaA = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
constexpr const char* kShaB = "fedcba9876543210fedcba9876543210fedcba9876543210fedcba9876543210";

std::uint64_t current_pid() {
#if defined(_WIN32)
  return static_cast<std::uint64_t>(GetCurrentProcessId());
#else
  return static_cast<std::uint64_t>(getpid());
#endif
}

class TempDb {
 public:
  explicit TempDb(const std::string& name) {
    static std::uint64_t counter = 0;
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    path_ = std::filesystem::temp_directory_path() /
            ("donkey-interchange-" + name + "-" + std::to_string(current_pid()) + "-" +
             std::to_string(stamp) + "-" + std::to_string(++counter) + ".db");
  }
  ~TempDb() { remove(); }
  TempDb(const TempDb&) = delete;
  TempDb& operator=(const TempDb&) = delete;

  [[nodiscard]] std::string str() const { return path_.string(); }

  void remove() const {
    std::error_code ec;
    std::filesystem::remove(path_, ec);
    std::filesystem::remove(path_.string() + "-wal", ec);
    std::filesystem::remove(path_.string() + "-shm", ec);
  }

 private:
  std::filesystem::path path_;
};

std::int64_t seed_image(Project& project, const std::string& path, const std::string& sha256) {
  LoadedBinary loaded;
  loaded.image.path = path;
  loaded.image.sha256 = sha256;
  loaded.image.format = donkey::BinaryFormat::Elf;
  loaded.image.architecture = donkey::Architecture::X86_64;
  loaded.image.bits = 64;
  loaded.image.endian = donkey::Endian::Little;
  loaded.image.image_base = 0x400000;
  loaded.image.entry_point = 0x401000;
  loaded.image.file_size = 4096;
  AnalysisResult analysis;
  auto imported = project.import(loaded, analysis);
  EXPECT_TRUE(imported.has_value()) << imported.diagnostic().message;
  return imported.has_value() ? imported.value() : 0;
}

TypeTable make_sample_types() {
  TypeTable table;

  TypeDefinition i32;
  i32.id = TypeId(1);
  i32.kind = TypeKind::Integer;
  i32.name = "int";
  i32.provenance = TypeProvenance::User;
  i32.size = 4;
  i32.is_signed = true;
  table.put(i32);

  TypeDefinition color;
  color.id = TypeId(2);
  color.kind = TypeKind::Enum;
  color.name = "Color";
  color.provenance = TypeProvenance::User;
  color.size = 4;
  color.enumerators.push_back(TypeEnumerator{"RED", std::numeric_limits<std::int64_t>::min()});
  color.enumerators.push_back(TypeEnumerator{"GREEN", 0});
  color.enumerators.push_back(TypeEnumerator{"BLUE", std::numeric_limits<std::int64_t>::max()});
  table.put(color);

  TypeDefinition node;
  node.id = TypeId(3);
  node.kind = TypeKind::Struct;
  node.name = "Node";
  node.provenance = TypeProvenance::Dwarf;
  node.size = 16;
  node.fields.push_back(TypeField{"value", 0, TypeId(1), 0, 0, false});
  node.fields.push_back(TypeField{"flags", 4, TypeId(1), 0, 3, false});
  node.fields.push_back(TypeField{"", 4, TypeId(1), 3, 5, true});
  node.fields.push_back(TypeField{"next", 8, TypeId(4), 0, 0, false});
  table.put(node);

  TypeDefinition node_ptr;
  node_ptr.id = TypeId(4);
  node_ptr.kind = TypeKind::Pointer;
  node_ptr.provenance = TypeProvenance::Dwarf;
  node_ptr.size = 8;
  node_ptr.target = TypeId(3);
  table.put(node_ptr);

  TypeDefinition arr;
  arr.id = TypeId(5);
  arr.kind = TypeKind::Array;
  arr.provenance = TypeProvenance::User;
  arr.target = TypeId(1);
  arr.count = 4;
  arr.count_known = true;
  table.put(arr);

  TypeDefinition fn;
  fn.id = TypeId(6);
  fn.kind = TypeKind::Function;
  fn.name = "visit";
  fn.provenance = TypeProvenance::User;
  fn.target = TypeId(1);
  fn.fields.push_back(TypeField{"head", 0, TypeId(4), 0, 0, false});
  fn.variadic = true;
  table.put(fn);

  EXPECT_TRUE(table.validate().has_value());
  return table;
}

void seed_all_kinds(Project& project, std::int64_t image_id) {
  ASSERT_TRUE(
      project.set_annotation(image_id, AnnotationKind::Rename, 0x401000, "entry_fn").has_value());
  ASSERT_TRUE(
      project
          .set_annotation(image_id, AnnotationKind::Comment, 0x401000, "line 1\nline 2 \"quoted\"")
          .has_value());
  ASSERT_TRUE(
      project.set_annotation(image_id, AnnotationKind::Bookmark, 0x401004, "hot spot").has_value());
  ASSERT_TRUE(project.set_annotation(image_id, AnnotationKind::FunctionStart, 0x401020, "define")
                  .has_value());
  ASSERT_TRUE(
      project.set_annotation(image_id, AnnotationKind::CodeStart, 0x401040, "code").has_value());
  ASSERT_TRUE(project.set_annotation(image_id, AnnotationKind::DataRange, 0x402000, "string:12")
                  .has_value());
  ASSERT_TRUE(project.set_local_name(image_id, 0x401000, "arg:0", "head_node").has_value());
  ASSERT_TRUE(
      project.set_local_name(image_id, 0x401000, "frame:rbp:-8", "saved_count").has_value());
  ASSERT_TRUE(project.set_local_name(image_id, 0x401000, "reg:rbx", "cursor").has_value());
  ASSERT_TRUE(
      project.set_local_type(image_id, 0x401000, "arg:0", "struct Node *__donkey_local_type__")
          .has_value());
  ASSERT_TRUE(project.replace_types(make_sample_types()).has_value());
  ASSERT_TRUE(project
                  .set_type_application(image_id, TypeApplicationKind::FunctionPrototype, 0x401000,
                                        TypeId(6), TypeProvenance::User)
                  .has_value());
  ASSERT_TRUE(project
                  .set_type_application(image_id, TypeApplicationKind::DataSlot, 0x402000,
                                        TypeId(5), TypeProvenance::Dwarf)
                  .has_value());
}

std::string replace_once(std::string text, const std::string& from, const std::string& to) {
  const std::size_t pos = text.find(from);
  EXPECT_NE(pos, std::string::npos) << "needle not found: " << from;
  if (pos != std::string::npos) {
    text.replace(pos, from.size(), to);
  }
  return text;
}

TEST(Interchange, RoundTripIsLosslessAndByteDeterministic) {
  TempDb src_path("rt-src");
  TempDb dst_path("rt-dst");

  auto src = Project::create(src_path.str());
  ASSERT_TRUE(src.has_value());
  const std::int64_t src_id = seed_image(src.value(), "/samples/app", kShaA);
  seed_all_kinds(src.value(), src_id);

  auto exported1 = donkey::export_annotations_json(src.value(), src_id);
  ASSERT_TRUE(exported1.has_value()) << exported1.diagnostic().message;
  auto exported2 = donkey::export_annotations_json(src.value(), src_id);
  ASSERT_TRUE(exported2.has_value());
  EXPECT_EQ(exported1.value(), exported2.value());
  EXPECT_NE(exported1.value().find("\"schema\": \"donkey.annotations.v1\""), std::string::npos);

  auto dst = Project::create(dst_path.str());
  ASSERT_TRUE(dst.has_value());
  const std::int64_t dst_id = seed_image(dst.value(), "/samples/app", kShaA);

  // Dry run leaves destination empty.
  AnnotationImportOptions dry_opts;
  dry_opts.apply = false;
  auto dry_report =
      donkey::import_annotations_json(dst.value(), dst_id, exported1.value(), dry_opts);
  ASSERT_TRUE(dry_report.has_value()) << dry_report.diagnostic().message;
  EXPECT_FALSE(dry_report.value().applied);
  EXPECT_EQ(dry_report.value().added.size(), 18U);
  EXPECT_TRUE(dry_report.value().skipped_identical.empty());
  EXPECT_TRUE(dry_report.value().conflicts.empty());
  EXPECT_TRUE(dry_report.value().rejected.empty());
  EXPECT_TRUE(dst.value().annotations(dst_id).value().empty());
  EXPECT_EQ(dst.value().types().value().size(), 0U);

  // Apply commits everything.
  AnnotationImportOptions apply_opts;
  apply_opts.apply = true;
  auto apply_report =
      donkey::import_annotations_json(dst.value(), dst_id, exported1.value(), apply_opts);
  ASSERT_TRUE(apply_report.has_value()) << apply_report.diagnostic().message;
  EXPECT_TRUE(apply_report.value().applied);
  EXPECT_EQ(apply_report.value().added.size(), 18U);

  auto reexported = donkey::export_annotations_json(dst.value(), dst_id);
  ASSERT_TRUE(reexported.has_value());
  EXPECT_EQ(reexported.value(), exported1.value());

  // Re-importing the same bundle is fully idempotent.
  auto rerun = donkey::import_annotations_json(dst.value(), dst_id, exported1.value(), apply_opts);
  ASSERT_TRUE(rerun.has_value()) << rerun.diagnostic().message;
  EXPECT_TRUE(rerun.value().applied);
  EXPECT_TRUE(rerun.value().added.empty());
  EXPECT_EQ(rerun.value().skipped_identical.size(), 18U);
  EXPECT_TRUE(rerun.value().conflicts.empty());
  EXPECT_TRUE(rerun.value().rejected.empty());
}

TEST(Interchange, ConflictsAreReportedWithoutOverwritingExistingWork) {
  TempDb src_path("conflict-src");
  TempDb dst_path("conflict-dst");

  auto src = Project::create(src_path.str());
  ASSERT_TRUE(src.has_value());
  const std::int64_t src_id = seed_image(src.value(), "/samples/app", kShaA);
  ASSERT_TRUE(src.value()
                  .set_annotation(src_id, AnnotationKind::Rename, 0x401000, "from_bundle")
                  .has_value());
  ASSERT_TRUE(src.value()
                  .set_annotation(src_id, AnnotationKind::Comment, 0x401004, "new_comment")
                  .has_value());
  ASSERT_TRUE(src.value().set_local_name(src_id, 0x401000, "arg:0", "bundle_arg").has_value());
  ASSERT_TRUE(src.value()
                  .set_local_type(src_id, 0x401000, "arg:0", "long __donkey_local_type__")
                  .has_value());
  ASSERT_TRUE(src.value().replace_types(make_sample_types()).has_value());
  ASSERT_TRUE(src.value()
                  .set_type_application(src_id, TypeApplicationKind::FunctionPrototype, 0x401000,
                                        TypeId(6), TypeProvenance::User)
                  .has_value());

  auto bundle = donkey::export_annotations_json(src.value(), src_id);
  ASSERT_TRUE(bundle.has_value());

  auto dst = Project::create(dst_path.str());
  ASSERT_TRUE(dst.has_value());
  const std::int64_t dst_id = seed_image(dst.value(), "/samples/app", kShaA);
  ASSERT_TRUE(
      dst.value().set_annotation(dst_id, AnnotationKind::Rename, 0x401000, "keep_me").has_value());
  ASSERT_TRUE(dst.value().set_local_name(dst_id, 0x401000, "arg:0", "local_arg").has_value());
  ASSERT_TRUE(dst.value()
                  .set_local_type(dst_id, 0x401000, "arg:0", "int __donkey_local_type__")
                  .has_value());
  TypeTable dst_types = make_sample_types();
  TypeDefinition alt_fn;
  alt_fn.id = TypeId(10);
  alt_fn.kind = TypeKind::Function;
  alt_fn.name = "existing_fn";
  alt_fn.provenance = TypeProvenance::User;
  alt_fn.target = TypeId(1);
  dst_types.put(alt_fn);
  ASSERT_TRUE(dst.value().replace_types(dst_types).has_value());
  ASSERT_TRUE(dst.value()
                  .set_type_application(dst_id, TypeApplicationKind::FunctionPrototype, 0x401000,
                                        TypeId(10), TypeProvenance::Dwarf)
                  .has_value());

  AnnotationImportOptions opts;
  opts.apply = true;
  auto report = donkey::import_annotations_json(dst.value(), dst_id, bundle.value(), opts);
  ASSERT_TRUE(report.has_value()) << report.diagnostic().message;
  EXPECT_EQ(report.value().conflicts.size(), 4U);
  EXPECT_EQ(report.value().added.size(), 1U);  // new_comment
  EXPECT_EQ(report.value().skipped_identical.size(), 6U);

  const auto anns = dst.value().annotations(dst_id).value();
  ASSERT_EQ(anns.size(), 2U);
  EXPECT_EQ(anns[0].text, "keep_me");
  EXPECT_EQ(anns[1].text, "new_comment");
  EXPECT_EQ(dst.value().local_names(dst_id).value()[0].name, "local_arg");
  EXPECT_EQ(dst.value().local_types(dst_id).value()[0].type, "int __donkey_local_type__");
  EXPECT_EQ(dst.value().type_applications(dst_id).value()[0].type_id, TypeId(10));
}

TEST(Interchange, RemapsCollidingTypeIdsWithoutClobberingExistingTypes) {
  TempDb src_path("remap-src");
  TempDb dst_path("remap-dst");

  auto src = Project::create(src_path.str());
  ASSERT_TRUE(src.has_value());
  const std::int64_t src_id = seed_image(src.value(), "/samples/app", kShaA);
  TypeTable src_types;
  TypeDefinition src_i32;
  src_i32.id = TypeId(1);
  src_i32.kind = TypeKind::Integer;
  src_i32.name = "int";
  src_i32.size = 4;
  src_i32.is_signed = true;
  src_types.put(src_i32);
  TypeDefinition src_fn;
  src_fn.id = TypeId(2);
  src_fn.kind = TypeKind::Function;
  src_fn.name = "callee";
  src_fn.target = TypeId(1);
  src_types.put(src_fn);
  ASSERT_TRUE(src.value().replace_types(src_types).has_value());
  ASSERT_TRUE(src.value()
                  .set_type_application(src_id, TypeApplicationKind::FunctionPrototype, 0x401000,
                                        TypeId(2), TypeProvenance::User)
                  .has_value());
  auto json = donkey::export_annotations_json(src.value(), src_id);
  ASSERT_TRUE(json.has_value());

  auto dst = Project::create(dst_path.str());
  ASSERT_TRUE(dst.has_value());
  const std::int64_t dst_id = seed_image(dst.value(), "/samples/app", kShaA);
  TypeTable dst_types;
  TypeDefinition existing_f64;
  existing_f64.id = TypeId(1);
  existing_f64.kind = TypeKind::Float;
  existing_f64.name = "double";
  existing_f64.size = 8;
  dst_types.put(existing_f64);
  ASSERT_TRUE(dst.value().replace_types(dst_types).has_value());

  AnnotationImportOptions opts;
  opts.apply = true;
  auto report = donkey::import_annotations_json(dst.value(), dst_id, json.value(), opts);
  ASSERT_TRUE(report.has_value()) << report.diagnostic().message;
  EXPECT_TRUE(report.value().conflicts.empty());

  const TypeTable merged = dst.value().types().value();
  ASSERT_NE(merged.find(TypeId(1)), nullptr);
  EXPECT_EQ(merged.find(TypeId(1))->name, "double");
  ASSERT_NE(merged.find(TypeId(2)), nullptr);
  EXPECT_EQ(merged.find(TypeId(2))->name, "callee");
  const TypeId remapped_i32 = merged.find(TypeId(2))->target;
  EXPECT_NE(remapped_i32, TypeId(1));
  ASSERT_NE(merged.find(remapped_i32), nullptr);
  EXPECT_EQ(merged.find(remapped_i32)->name, "int");
  const auto apps = dst.value().type_applications(dst_id).value();
  ASSERT_EQ(apps.size(), 1U);
  EXPECT_EQ(apps[0].type_id, TypeId(2));
}

TEST(Interchange, RejectsUnloadedTypeLibraryMetadataAndClearsDanglingLibraryId) {
  TempDb src_path("lib-src");
  TempDb dst_path("lib-dst");

  auto src = Project::create(src_path.str());
  ASSERT_TRUE(src.has_value());
  const std::int64_t src_id = seed_image(src.value(), "/samples/app", kShaA);

  TypeLibraryRecord record;
  record.library = "samplelib";
  record.library_version = "1.0";
  record.architecture = "x86-64";
  record.platform = "linux";
  record.abi = "sysv";
  record.data_model = "LP64";
  record.provides = {"libsample.so.1"};
  record.body_sha256 = kShaB;
  auto loaded_lib = src.value().load_type_library(
      record,
      [](const TypeTable& existing, std::int64_t lib_id) -> donkey::Result<TypeLibraryLoad> {
        TypeLibraryLoad out;
        out.table = existing;
        TypeDefinition lib_int;
        lib_int.id = TypeId(1);
        lib_int.kind = TypeKind::Integer;
        lib_int.name = "sample_int";
        lib_int.provenance = TypeProvenance::Library;
        lib_int.size = 4;
        lib_int.is_signed = true;
        lib_int.library = lib_id;
        out.table.put(lib_int);
        out.added_types = 1;
        return out;
      });
  ASSERT_TRUE(loaded_lib.has_value()) << loaded_lib.diagnostic().message;

  auto exported = donkey::export_annotations_json(src.value(), src_id);
  ASSERT_TRUE(exported.has_value());

  auto dst = Project::create(dst_path.str());
  ASSERT_TRUE(dst.has_value());
  const std::int64_t dst_id = seed_image(dst.value(), "/samples/app", kShaA);
  AnnotationImportOptions opts;
  opts.apply = true;
  auto report = donkey::import_annotations_json(dst.value(), dst_id, exported.value(), opts);
  ASSERT_TRUE(report.has_value()) << report.diagnostic().message;
  ASSERT_EQ(report.value().rejected.size(), 1U);
  EXPECT_EQ(report.value().rejected[0].kind, "type_library");
  EXPECT_EQ(report.value().rejected[0].reason, "type_library_not_loaded");
  auto dst_types = dst.value().types();
  ASSERT_TRUE(dst_types.has_value()) << dst_types.diagnostic().message;
  const TypeDefinition* imported = dst_types.value().find(TypeId(1));
  ASSERT_NE(imported, nullptr);
  EXPECT_EQ(imported->provenance, TypeProvenance::Library);
  EXPECT_EQ(imported->library, 0);
}

TEST(Interchange, RollsBackTypesAndAnnotationsAtomicallyOnWriteFailure) {
  TempDb src_path("rb-src");
  TempDb dst_path("rb-dst");

  auto src = Project::create(src_path.str());
  ASSERT_TRUE(src.has_value());
  const std::int64_t src_id = seed_image(src.value(), "/samples/app", kShaA);
  seed_all_kinds(src.value(), src_id);
  auto exported = donkey::export_annotations_json(src.value(), src_id);
  ASSERT_TRUE(exported.has_value());

  std::int64_t dst_id = 0;
  {
    auto dst = Project::create(dst_path.str());
    ASSERT_TRUE(dst.has_value());
    dst_id = seed_image(dst.value(), "/samples/app", kShaA);
  }

  // Inject a trigger that aborts inserting annotations, after types are already replaced in the
  // same transaction.
  sqlite3* raw = nullptr;
  ASSERT_EQ(sqlite3_open_v2(dst_path.str().c_str(), &raw, SQLITE_OPEN_READWRITE, nullptr),
            SQLITE_OK);
  ASSERT_EQ(sqlite3_exec(raw,
                         "CREATE TRIGGER fail_ann BEFORE INSERT ON annotations BEGIN "
                         "SELECT RAISE(ABORT, 'injected failure'); END;",
                         nullptr, nullptr, nullptr),
            SQLITE_OK);
  sqlite3_close(raw);

  auto reopened = Project::open(dst_path.str());
  ASSERT_TRUE(reopened.has_value());
  AnnotationImportOptions opts;
  opts.apply = true;
  auto report = donkey::import_annotations_json(reopened.value(), dst_id, exported.value(), opts);
  ASSERT_FALSE(report.has_value());
  EXPECT_EQ(reopened.value().types().value().size(), 0U);
  EXPECT_TRUE(reopened.value().annotations(dst_id).value().empty());
  EXPECT_TRUE(reopened.value().local_names(dst_id).value().empty());
  EXPECT_TRUE(reopened.value().local_types(dst_id).value().empty());
  EXPECT_TRUE(reopened.value().type_applications(dst_id).value().empty());
}

TEST(Interchange, RefusesShaMismatchMalformedTruncatedOversizedAndInvalidInputs) {
  TempDb db_path("bad");
  auto db = Project::create(db_path.str());
  ASSERT_TRUE(db.has_value());
  const std::int64_t id = seed_image(db.value(), "/samples/app", kShaA);
  seed_all_kinds(db.value(), id);
  const auto valid_res = donkey::export_annotations_json(db.value(), id);
  ASSERT_TRUE(valid_res.has_value());
  const std::string& valid = valid_res.value();

  // Wrong SHA-256.
  const std::string wrong_sha = replace_once(valid, kShaA, kShaB);
  auto sha_res = donkey::import_annotations_json(db.value(), id, wrong_sha);
  ASSERT_FALSE(sha_res.has_value());
  EXPECT_EQ(sha_res.diagnostic().code, "interchange.sha256_mismatch");

  // Missing image id.
  auto missing_img = donkey::import_annotations_json(db.value(), 999, valid);
  ASSERT_FALSE(missing_img.has_value());
  EXPECT_EQ(missing_img.diagnostic().code, "project.image_not_found");

  // Truncated and malformed JSON.
  EXPECT_FALSE(donkey::parse_annotations_json(valid.substr(0, valid.size() / 2)).has_value());
  EXPECT_FALSE(donkey::parse_annotations_json("{\"schema\": ").has_value());
  EXPECT_FALSE(donkey::parse_annotations_json(valid + " trailing").has_value());

  // Oversized limit refusal.
  AnnotationImportLimits tiny;
  tiny.max_bytes = 64;
  auto too_large = donkey::parse_annotations_json(valid, tiny);
  ASSERT_FALSE(too_large.has_value());
  EXPECT_EQ(too_large.diagnostic().status, Status::ResourceLimit);
  EXPECT_EQ(too_large.diagnostic().code, "interchange.too_large");

  // Count cap refusal.
  AnnotationImportLimits few_ann;
  few_ann.max_annotations = 1;
  auto too_many = donkey::parse_annotations_json(valid, few_ann);
  ASSERT_FALSE(too_many.has_value());
  EXPECT_EQ(too_many.diagnostic().code, "interchange.too_many_annotations");

  // Unsupported schema.
  auto bad_schema =
      donkey::parse_annotations_json(replace_once(valid, "donkey.annotations.v1", "other.v99"));
  ASSERT_FALSE(bad_schema.has_value());
  EXPECT_EQ(bad_schema.diagnostic().code, "interchange.unsupported_schema");

  // Unknown field.
  auto extra_field = donkey::parse_annotations_json(
      replace_once(valid, "\"schema\": \"donkey.annotations.v1\",",
                   "\"extra\": true, \"schema\": \"donkey.annotations.v1\","));
  ASSERT_FALSE(extra_field.has_value());
  EXPECT_EQ(extra_field.diagnostic().code, "interchange.invalid_document");

  // Bad hex address (uppercase and > INT64_MAX).
  EXPECT_FALSE(donkey::parse_annotations_json(replace_once(valid, "\"0x401000\"", "\"0x40100A\""))
                   .has_value());
  EXPECT_FALSE(
      donkey::parse_annotations_json(replace_once(valid, "\"0x401000\"", "\"0x8000000000000000\""))
          .has_value());

  // Invalid local key and register local type.
  EXPECT_FALSE(
      donkey::parse_annotations_json(replace_once(valid, "\"arg:0\"", "\"var_1\"")).has_value());

  // Invalid FunctionStart / CodeStart / DataRange text.
  EXPECT_FALSE(
      donkey::parse_annotations_json(replace_once(valid, "\"define\"", "\"maybe\"")).has_value());
  EXPECT_FALSE(
      donkey::parse_annotations_json(replace_once(valid, "\"string:12\"", "\"9:1\"")).has_value());

  // Dangling type reference in type_applications.
  auto dangling_app =
      donkey::parse_annotations_json(replace_once(valid, "\"type_id\": 6", "\"type_id\": 999"));
  ASSERT_FALSE(dangling_app.has_value());
  EXPECT_EQ(dangling_app.diagnostic().code, "interchange.dangling_type_ref");

  // Prototype pointing at non-function type.
  auto non_fn =
      donkey::parse_annotations_json(replace_once(valid, "\"type_id\": 6", "\"type_id\": 1"));
  ASSERT_FALSE(non_fn.has_value());
  EXPECT_EQ(non_fn.diagnostic().code, "interchange.type_not_function");

  // Duplicate annotation entry.
  const std::string dup_ann = replace_once(
      valid,
      "    {\n      \"address\": \"0x401000\",\n      \"kind\": \"rename\",\n      \"text\": "
      "\"entry_fn\"\n    }",
      "    {\n      \"address\": \"0x401000\",\n      \"kind\": \"rename\",\n      \"text\": "
      "\"entry_fn\"\n    },\n    {\n      \"address\": \"0x401000\",\n      \"kind\": "
      "\"rename\",\n      \"text\": \"entry_fn\"\n    }");
  auto dup_res = donkey::parse_annotations_json(dup_ann);
  ASSERT_FALSE(dup_res.has_value());
  EXPECT_EQ(dup_res.diagnostic().code, "interchange.duplicate_annotation");

  // Embedded NUL escape refused.
  auto nul_res =
      donkey::parse_annotations_json(replace_once(valid, "\"entry_fn\"", "\"entry\\u0000fn\""));
  ASSERT_FALSE(nul_res.has_value());
  EXPECT_EQ(nul_res.diagnostic().code, "interchange.invalid_annotation");

  // Signed 64-bit overflow on enumerator value refused.
  auto enum_overflow = donkey::parse_annotations_json(
      replace_once(valid, "9223372036854775807", "9223372036854775808"));
  ASSERT_FALSE(enum_overflow.has_value());
  EXPECT_EQ(enum_overflow.diagnostic().code, "interchange.invalid_type");

  // Invalid bundle rejected directly by `parse_annotations_json` on float number for integer field.
  auto float_num =
      donkey::parse_annotations_json(replace_once(valid, "\"bits\": 64", "\"bits\": 64.0"));
  ASSERT_FALSE(float_num.has_value());
  EXPECT_EQ(float_num.diagnostic().code, "interchange.invalid_image");
}

TEST(Interchange, DirectImportRejectsMalformedBundles) {
  TempDb db_path("direct-bad");
  auto db = Project::create(db_path.str());
  ASSERT_TRUE(db.has_value());
  const std::int64_t id = seed_image(db.value(), "/samples/app", kShaA);

  AnnotationBundle base;
  base.schema = std::string(donkey::kAnnotationInterchangeSchema);
  base.project_schema_version = donkey::kProjectSchemaVersion;
  base.image.sha256 = kShaA;
  base.types = make_sample_types();

  {
    AnnotationBundle bad = base;
    bad.local_names.push_back(LocalName{0x401000, "var_1", "bad"});
    auto res = donkey::import_annotations(db.value(), id, bad);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "interchange.invalid_local_name");
  }
  {
    AnnotationBundle bad = base;
    bad.local_types.push_back(LocalType{0x401000, "reg:rax", "int __donkey_local_type__"});
    auto res = donkey::import_annotations(db.value(), id, bad);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "interchange.invalid_local_type");
  }
  {
    AnnotationBundle bad = base;
    bad.local_names.push_back(LocalName{0x401000, "arg:0", "a"});
    bad.local_names.push_back(LocalName{0x401000, "arg:0", "b"});
    auto res = donkey::import_annotations(db.value(), id, bad);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "interchange.duplicate_local_name");
  }
  {
    AnnotationBundle bad = base;
    bad.type_applications.push_back(TypeApplication{TypeApplicationKind::FunctionPrototype,
                                                    0x401000, TypeId(1), TypeProvenance::User});
    auto res = donkey::import_annotations(db.value(), id, bad);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "interchange.type_not_function");
  }
  {
    AnnotationBundle bad = base;
    bad.type_applications.push_back(
        TypeApplication{TypeApplicationKind::DataSlot, 0x401000, TypeId(1), TypeProvenance::User});
    bad.type_applications.push_back(
        TypeApplication{TypeApplicationKind::DataSlot, 0x401000, TypeId(1), TypeProvenance::User});
    auto res = donkey::import_annotations(db.value(), id, bad);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "interchange.duplicate_type_application");
  }
  {
    AnnotationBundle bad = base;
    TypeLibraryRecord rec;
    rec.id = 0;
    bad.type_libraries.push_back(rec);
    auto res = donkey::import_annotations(db.value(), id, bad);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "interchange.invalid_type_library");
  }
  {
    AnnotationBundle bad = base;
    TypeLibraryRecord rec;
    rec.id = 1;
    rec.body_sha256 = "NOT_HEX";
    bad.type_libraries.push_back(rec);
    auto res = donkey::import_annotations(db.value(), id, bad);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "interchange.invalid_type_library");
  }
  {
    AnnotationBundle bad = base;
    TypeLibraryRecord rec;
    rec.id = 1;
    bad.type_libraries.push_back(rec);
    bad.type_libraries.push_back(rec);
    auto res = donkey::import_annotations(db.value(), id, bad);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "interchange.duplicate_type_library");
  }
  {
    AnnotationBundle bad = base;
    TypeDefinition dangling;
    dangling.id = TypeId(99);
    dangling.kind = TypeKind::Integer;
    dangling.name = "orphan";
    dangling.size = 4;
    dangling.library = 42;
    bad.types.put(dangling);
    auto res = donkey::import_annotations(db.value(), id, bad);
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.diagnostic().code, "interchange.dangling_type_library_ref");
  }
}

TEST(Interchange, ThreeWayMergeHandlesDisjointEditsDeletionsTypeRemapAndConflicts) {
  AnnotationBundle base;
  base.schema = std::string(donkey::kAnnotationInterchangeSchema);
  base.project_schema_version = 10;
  base.image.sha256 = kShaA;
  base.annotations = {
      Annotation{AnnotationKind::Rename, 0x401000, "orig_name"},
      Annotation{AnnotationKind::Comment, 0x401004, "to_delete"},
      Annotation{AnnotationKind::Comment, 0x401008, "keep_vs_edit"},
      Annotation{AnnotationKind::Comment, 0x40100c, "both_edit"},
  };
  base.local_names = {LocalName{0x401000, "arg:0", "param"}};
  base.types = make_sample_types();

  AnnotationBundle ours = base;
  // Delete 0x401004 cleanly; edit 0x40100c differently; add 0x401020.
  ours.annotations.erase(ours.annotations.begin() + 1);
  ours.annotations[2].text = "ours_edit";
  ours.annotations.push_back(Annotation{AnnotationKind::Bookmark, 0x401020, "ours_mark"});
  // Edit 0x401008 in `ours` while `theirs` deletes it -> modify_delete conflict (keep ours).
  ours.annotations[1].text = "ours_modified";
  // Distinct colliding type id 20 in `ours`.
  TypeDefinition our_u64;
  our_u64.id = TypeId(20);
  our_u64.kind = TypeKind::Integer;
  our_u64.name = "u64";
  our_u64.size = 8;
  ours.types.put(our_u64);

  AnnotationBundle theirs = base;
  // Rename 0x401000 cleanly; delete 0x401008 (conflicts with ours_modified); edit 0x40100c.
  theirs.annotations[0].text = "theirs_name";
  theirs.annotations.erase(theirs.annotations.begin() + 2);
  theirs.annotations[2].text = "theirs_edit";
  theirs.annotations.push_back(Annotation{AnnotationKind::Bookmark, 0x401030, "theirs_mark"});
  // Add a different type at colliding id 20 plus a function referencing it.
  TypeDefinition their_f32;
  their_f32.id = TypeId(20);
  their_f32.kind = TypeKind::Float;
  their_f32.name = "float";
  their_f32.size = 4;
  theirs.types.put(their_f32);
  TypeDefinition their_fn;
  their_fn.id = TypeId(21);
  their_fn.kind = TypeKind::Function;
  their_fn.name = "their_fn";
  their_fn.target = TypeId(20);
  theirs.types.put(their_fn);
  theirs.type_applications.push_back(TypeApplication{TypeApplicationKind::FunctionPrototype,
                                                     0x401030, TypeId(21), TypeProvenance::User});

  auto merged_res = donkey::merge_annotation_bundles(base, ours, theirs);
  ASSERT_TRUE(merged_res.has_value()) << merged_res.diagnostic().message;
  const auto& merged = merged_res.value().merged;
  const auto& conflicts = merged_res.value().conflicts;

  ASSERT_EQ(conflicts.size(), 2U);
  EXPECT_EQ(conflicts[0].address, 0x401008u);
  EXPECT_EQ(conflicts[0].reason, "modify_delete");
  EXPECT_EQ(conflicts[0].ours_value, "ours_modified");
  EXPECT_FALSE(conflicts[0].theirs_value.has_value());
  EXPECT_EQ(conflicts[1].address, 0x40100cu);
  EXPECT_EQ(conflicts[1].reason, "modify_modify");
  EXPECT_EQ(conflicts[1].ours_value, "ours_edit");
  EXPECT_EQ(conflicts[1].theirs_value, "theirs_edit");

  // 0x401000 took theirs, 0x401004 deleted, 0x401008 & 0x40100c kept ours, both bookmarks kept.
  ASSERT_EQ(merged.annotations.size(), 5U);
  EXPECT_EQ(merged.annotations[0].text, "theirs_name");
  EXPECT_EQ(merged.annotations[1].address, 0x401008u);
  EXPECT_EQ(merged.annotations[1].text, "ours_modified");
  EXPECT_EQ(merged.annotations[2].address, 0x40100cu);
  EXPECT_EQ(merged.annotations[2].text, "ours_edit");
  EXPECT_EQ(merged.annotations[3].text, "ours_mark");
  EXPECT_EQ(merged.annotations[4].text, "theirs_mark");

  // Colliding id 20 preserved ours (`u64`) and remapped `their_fn`'s return type to `float`.
  ASSERT_NE(merged.types.find(TypeId(20)), nullptr);
  EXPECT_EQ(merged.types.find(TypeId(20))->name, "u64");
  ASSERT_EQ(merged.type_applications.size(), 1U);
  const TypeDefinition* merged_fn = merged.types.find(merged.type_applications[0].type_id);
  ASSERT_NE(merged_fn, nullptr);
  EXPECT_EQ(merged_fn->name, "their_fn");
  ASSERT_NE(merged_fn->target, TypeId(20));
  ASSERT_NE(merged.types.find(merged_fn->target), nullptr);
  EXPECT_EQ(merged.types.find(merged_fn->target)->name, "float");

  // SHA-256 mismatch refuses merge.
  AnnotationBundle wrong = theirs;
  wrong.image.sha256 = kShaB;
  auto bad = donkey::merge_annotation_bundles(base, ours, wrong);
  ASSERT_FALSE(bad.has_value());
  EXPECT_EQ(bad.diagnostic().code, "interchange.sha256_mismatch");
}

}  // namespace
