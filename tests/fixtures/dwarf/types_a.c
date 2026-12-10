/* The first compilation unit of the G05-T1 DWARF type fixture: a struct with
   members, a nested (anonymous) struct, an enum and a typedef, a type the reader
   cannot represent, and the shared header's types (also in types_b.c).

   _Atomic int is described by GCC as DW_TAG_atomic_type, which the DWARF reader
   does not record: the member's type is unknown, so the importer must skip the
   struct with a diagnostic instead of guessing. */
#include "types_shared.h"

struct fixture_nested {
  int number;
  struct {
    char letter;
    int count;
  } inner;
};

struct fixture_holder {
  struct fixture_nested nested;
  enum fixture_color color;
  fixture_word word;
  int values[3];
};

union fixture_numbers {
  int integer;
  float real;
};

struct fixture_malformed {
  int before;
#if defined(_MSC_VER)
  int atomic_value; /* MSVC writes PDB, not DWARF: the fixture is skipped there anyway. */
#else
  _Atomic int atomic_value;
#endif
  int after;
};

struct fixture_holder fixture_holder_value;
union fixture_numbers fixture_numbers_value;
struct fixture_malformed fixture_malformed_value;
struct fixture_shared fixture_shared_a;

int fixture_a_sum(struct fixture_holder* holder) {
  return holder->nested.number + holder->nested.inner.count + holder->values[0] +
         (int)holder->color + (int)holder->word + fixture_malformed_value.after;
}
