#include "test_support.hpp"
#include <space_invaders/arcade_rules.hpp>

#include <array>
#include <vector>

using namespace invaders;

#define req(x) test::require((x), "default shot columns: " #x)

namespace {

std::vector<int> readCycle(const Config &config, const std::array<int, 2> &range) {
  ColumnCursor cursor{range.front(), range.front(), range.back()};
  std::vector<int> columns;
  for (int i = range.front(); i <= range.back(); ++i)
    columns.push_back(nextTableColumn(cursor, config) + 1); // The spec numbers columns from 1.
  req(cursor.index == range.front());
  return columns;
}

} // namespace

int main() {
  return test::run([] {
    const Config defaults;
    const std::vector<int> plunger{1, 7, 1, 1, 1, 4, 11, 1, 6, 3, 1, 1, 11, 9, 2, 8};
    const std::vector<int> squiggly{11, 1, 6, 3, 1, 1, 11, 9, 2, 8, 2, 11, 4, 7, 10};
    req(readCycle(defaults, defaults.plungerColumnRange) == plunger);
    req(readCycle(defaults, defaults.squigglyColumnRange) == squiggly);
  });
}
