/* The second compilation unit of the G05-T1 DWARF type fixture: it includes the
   same header as types_a.c, so its DWARF describes struct fixture_shared, enum
   fixture_color and fixture_word again. The importer must keep one of each. */
#include "types_shared.h"

struct fixture_shared fixture_shared_b;
fixture_word fixture_b_word;

enum fixture_color fixture_b_color(void) {
  return FIXTURE_GREEN;
}

int fixture_b_sum(void) {
  return fixture_shared_b.value + (int)fixture_b_color() + (int)fixture_b_word;
}
