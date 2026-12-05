#pragma once

#include "types.hpp"
#include <vector>

namespace ink {

const std::vector<PlayerClassDef>& getClasses();
const std::vector<UpgradeDef>& getUpgrades();
const std::vector<MetaUpgradeDef>& getMetaUpgrades();
const EnemyDef& getEnemyDef(EnemyKind kind);
const std::vector<BossDef>& getBosses();

} // namespace ink
