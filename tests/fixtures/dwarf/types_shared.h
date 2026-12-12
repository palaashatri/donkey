/* Shared by the two compilation units of the G05-T1 DWARF type fixture. Each unit
   describes these types in its own DWARF, so the importer must keep one of each
   (deduplicated by name, size and kind). */
#ifndef DONKEY_DWARF_TYPES_SHARED_H
#define DONKEY_DWARF_TYPES_SHARED_H

struct fixture_shared {
  int value;
  char tag;
};

enum fixture_color { FIXTURE_RED = 1, FIXTURE_GREEN = 2 };

typedef unsigned int fixture_word;

#endif
