#include "test_support.hpp"

#include <space_invaders/arcade_rules.hpp>

using namespace invaders;

#define req(x) test::require((x), "shot rules: " #x)

int main() {
  return test::run([] {
    Config c;
    req(reloadRateForScore(0, c) == 48);
    req(reloadRateForScore(200, c) == 48);
    req(reloadRateForScore(201, c) == 16);
    req(reloadRateForScore(1000, c) == 16);
    req(reloadRateForScore(1001, c) == 11);
    req(reloadRateForScore(2000, c) == 11);
    req(reloadRateForScore(2001, c) == 8);
    req(reloadRateForScore(3000, c) == 8);
    req(reloadRateForScore(3001, c) == 7);
    req(reloadRateForScore(99990, c) == 7);
    req(shotKindForTick(60, c) == ShotKind::Rolling);
    req(shotKindForTick(61, c) == ShotKind::Plunger);
    req(shotKindForTick(62, c) == ShotKind::Squiggly);
    req(shotSteps(60, 203, c) == 47 && shotSteps(60, 204, c) == 48);
    req(reloadAllows({}, 48) && reloadAllows({48, 50}, 48) && !reloadAllows({48, 47}, 48));

    Config slowerTasks = c;
    slowerTasks.shotTaskPeriodTicks = 5;
    req(shotKindForTick(65, slowerTasks) == ShotKind::Rolling);
    req(!shotKindForTick(63, slowerTasks) && !shotKindForTick(64, slowerTasks));
    req(shotSteps(60, 64, slowerTasks) == 0 && shotSteps(60, 65, slowerTasks) == 1);
    slowerTasks.rollingShotPhaseTick = 4;
    req(shotKindForTick(64, slowerTasks) == ShotKind::Rolling);
    req(shotKindForTick(65, slowerTasks) == ShotKind::Plunger);
    req(shotKindForTick(66, slowerTasks) == ShotKind::Squiggly);
    req(!shotKindForTick(67, slowerTasks));

    ColumnCursor plunger{0, 0, 15};
    std::vector<int> columns;
    for (int i = 0; i < 17; ++i)
      columns.push_back(nextTableColumn(plunger, c));
    req((columns == std::vector<int>{0, 6, 0, 0, 0, 3, 10, 0, 5, 2, 0, 0, 10, 8, 1, 7, 0}));

    ColumnCursor squiggly{6, 6, 20};
    req(nextTableColumn(squiggly, c) == 10 && nextTableColumn(squiggly, c) == 0);
    req(nextTableColumn(squiggly, c) == 5 && nextTableColumn(squiggly, c) == 2);
    for (int i = 0; i < 11; ++i)
      nextTableColumn(squiggly, c);
    req(squiggly.index == 6);

    Config rightToLeft = c;
    rightToLeft.shotTableColumnOneIsLeftmost = false;
    req(nextTableColumn(squiggly, rightToLeft) == 0);
    req(nextTableColumn(squiggly, rightToLeft) == 10);

    req(columnUnder(960.f, 576.f, c) == 6 && columnUnder(959.f, 576.f, c) == 5);
    req(columnUnder(575.f, 576.f, c) == -1 && columnUnder(1280.f, 576.f, c) == -1);
  });
}
