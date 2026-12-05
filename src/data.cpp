#include "data.hpp"

namespace ink {

const std::vector<PlayerClassDef>& getClasses() {
    static const std::vector<PlayerClassDef> classes = {
        {
            "samurai", L"Ink Ronin", L"Katana", WeaponType::Katana,
            {255, 70, 85, 255}, {255, 70, 85, 255},
            L"Balanced sweeping blade. Special: Crimson Whirlwind 360 slash.",
            L"Crimson Whirlwind", 4.5f,
            {110.f, 255.f, 24.f, 2.3f, 92.f, PI * 0.85f, 0.f, 0.f, 210.f, 0.12f, 1.85f, 0, 2}
        },
        {
            "rogue", L"Shadow Rogue", L"Twin Daggers", WeaponType::Daggers,
            {56, 189, 248, 255}, {56, 189, 248, 255},
            L"Blazing speed, high crit, 3 dashes. Special: Kunai Fan.",
            L"Kunai Fan", 3.5f,
            {85.f, 295.f, 14.f, 4.2f, 70.f, PI * 0.65f, 0.f, 0.f, 160.f, 0.25f, 2.1f, 0, 3}
        },
        {
            "ranger", L"Wind Archer", L"Longbow", WeaponType::Bow,
            {74, 222, 128, 255}, {74, 222, 128, 255},
            L"Piercing arrows from afar. Special: Arrow Storm volley.",
            L"Arrow Storm", 4.0f,
            {90.f, 265.f, 22.f, 2.1f, 560.f, 0.f, 720.f, 0.f, 180.f, 0.18f, 1.9f, 1, 2}
        },
        {
            "mage", L"Arcane Monk", L"Void Staff", WeaponType::Staff,
            {192, 132, 252, 255}, {168, 85, 247, 255},
            L"Homing arcane bolts. Special: Arcane Nova shockwave.",
            L"Arcane Nova", 5.0f,
            {90.f, 245.f, 19.f, 2.4f, 460.f, 0.f, 470.f, 4.5f, 180.f, 0.10f, 1.8f, 0, 2}
        },
        {
            "titan", L"Iron Titan", L"Great Hammer", WeaponType::Hammer,
            {245, 158, 11, 255}, {251, 191, 36, 255},
            L"Crushing knockback & high HP. Special: Earthshaker slam.",
            L"Earthshaker", 5.5f,
            {150.f, 220.f, 42.f, 1.25f, 105.f, PI * 1.05f, 0.f, 0.f, 420.f, 0.10f, 2.0f, 0, 2}
        }
    };
    return classes;
}

const std::vector<UpgradeDef>& getUpgrades() {
    static const std::vector<UpgradeDef> upgrades = {
        {"whetstone", L"Razor Edge", L"+18% Attack Damage.", Rarity::Common,
            [](Player& p) { p.damageMult += 0.18f; }},
        {"swift_hands", L"Swift Hands", L"+16% Attack Speed.", Rarity::Common,
            [](Player& p) { p.attackRateMult += 0.16f; }},
        {"iron_body", L"Iron Vitality", L"+25 Max HP and heal 25 HP.", Rarity::Common,
            [](Player& p) { p.maxHp += 25.f; p.hp = minf(p.maxHp, p.hp + 25.f); }},
        {"wind_step", L"Wind Sandals", L"+12% Move Speed and +10% Dash Recharge.", Rarity::Common,
            [](Player& p) { p.speedMult += 0.12f; p.dashCooldownMult *= 0.90f; }},
        {"keen_eye", L"Keen Eye", L"+10% Crit Chance and +20% Crit Damage.", Rarity::Common,
            [](Player& p) { p.critChance += 0.10f; p.critMult += 0.20f; }},
        {"wide_reach", L"Extended Reach", L"+18% Weapon Range / Projectile Size.", Rarity::Common,
            [](Player& p) { p.rangeMult += 0.18f; }},
        {"gold_magnet", L"Ink Magnet", L"+70 Pickup Range and +15% Gold drops.", Rarity::Common,
            [](Player& p) { p.pickupRadius += 70.f; p.goldMult += 0.15f; }},
        {"steel_skin", L"Hardened Ink", L"Reduce incoming damage by 12%.", Rarity::Common,
            [](Player& p) { p.damageReduction = 1.0f - (1.0f - p.damageReduction) * 0.88f; }},

        {"lifesteal", L"Crimson Leech", L"Heal 2 HP on every 4th kill (stacks).", Rarity::Uncommon,
            [](Player& p) { p.mods.killHeal += 2; }},
        {"extra_dash", L"Phantom Stride", L"+1 Max Dash Charge and +15% Dash Recharge.", Rarity::Uncommon,
            [](Player& p) { p.maxDashes += 1; p.dashCharges += 1; p.dashCooldownMult *= 0.85f; }},
        {"multishot", L"Split Technique", L"+1 Extra Projectile or Melee Shockwave.", Rarity::Uncommon,
            [](Player& p) { p.mods.multishot += 1; }},
        {"pierce", L"Impaling Force", L"+2 Projectile Pierce and +20% Knockback.", Rarity::Uncommon,
            [](Player& p) { p.mods.pierce += 2; p.knockbackMult += 0.20f; }},
        {"frost_aura", L"Rime Presence", L"Chilling aura slows nearby enemies.", Rarity::Uncommon,
            [](Player& p) { p.mods.frostAura += 1; }},
        {"quick_special", L"Flow State", L"-22% Special Skill Cooldown.", Rarity::Uncommon,
            [](Player& p) { p.specialCooldownMult *= 0.78f; }},
        {"bleed", L"Serrated Ink", L"Hits inflict Bleed dealing damage over 2.5s.", Rarity::Uncommon,
            [](Player& p) { p.mods.bleed += 1; }},

        {"chain_lightning", L"Storm Conduit", L"35% chance on hit to arc Chain Lightning to 3 foes.", Rarity::Rare,
            [](Player& p) { p.mods.lightning += 1; }},
        {"explosive_finish", L"Volatile Finale", L"Enemies explode on death for AoE damage.", Rarity::Rare,
            [](Player& p) { p.mods.explodeOnKill += 1; }},
        {"orbiting_blades", L"Orbiting Shuriken", L"+2 Spinning blades orbit you.", Rarity::Rare,
            [](Player& p) { p.mods.orbitBlades += 2; }},
        {"dash_nova", L"Shadow Clone", L"Dashing leaves a decoy that detonates after 0.45s.", Rarity::Rare,
            [](Player& p) { p.mods.dashClone += 1; }},
        {"berserker", L"Bloodlust", L"Gain up to +70% Damage as HP gets lower.", Rarity::Rare,
            [](Player& p) { p.mods.berserker += 1; }},
        {"ricochet", L"Ricochet", L"Projectiles bounce; melee fires bouncing waves.", Rarity::Rare,
            [](Player& p) { p.mods.ricochet += 1; }},

        {"giant_slayer", L"Executioner's Vow", L"+30% Damage, +15% Crit, +4% enemy Max HP hit.", Rarity::Mythic,
            [](Player& p) { p.damageMult += 0.30f; p.critChance += 0.15f; p.mods.percentHpDmg += 0.04f; }},
        {"godspeed", L"Overclocked Reflex", L"+45% Attack Speed, +20% Move Speed, +1 Dash.", Rarity::Mythic,
            [](Player& p) { p.attackRateMult += 0.45f; p.speedMult += 0.20f; p.maxDashes += 1; p.dashCharges += 1; }},
        {"phoenix", L"Ink Phoenix", L"Revive once on lethal hit with 60% HP & blast (+25% Dmg).", Rarity::Mythic,
            [](Player& p) { p.mods.revives += 1; p.damageMult += 0.25f; }}
    };
    return upgrades;
}

const std::vector<MetaUpgradeDef>& getMetaUpgrades() {
    static const std::vector<MetaUpgradeDef> metas = {
        {"meta_hp", L"Tempered Ink", L"+15 starting Max HP per rank.", 6, 15, 12},
        {"meta_dmg", L"Sharpened Edge", L"+8% base Damage per rank.", 6, 18, 14},
        {"meta_spd", L"Fleet Foot", L"+5% Move Speed per rank.", 5, 15, 12},
        {"meta_greed", L"Collector's Eye", L"+15% Gold & Shards per rank.", 5, 20, 15},
        {"meta_crit", L"Lethal Focus", L"+4% base Crit Chance per rank.", 5, 20, 15}
    };
    return metas;
}

const EnemyDef& getEnemyDef(EnemyKind kind) {
    static const EnemyDef defs[] = {
        {EnemyKind::Grunt, L"Ink Brawler", 36.f, 145.f, 10.f, 14.f, 0.95f, {226, 232, 240, 255}, WeaponType::Daggers, 3},
        {EnemyKind::Lancer, L"Crimson Lancer", 44.f, 135.f, 15.f, 15.f, 1.00f, {251, 113, 133, 255}, WeaponType::Spear, 5},
        {EnemyKind::Archer, L"Shadow Marksman", 30.f, 115.f, 12.f, 14.f, 0.95f, {163, 230, 53, 255}, WeaponType::Bow, 5},
        {EnemyKind::Bomber, L"Volatile Spark", 26.f, 185.f, 26.f, 14.f, 0.92f, {251, 146, 60, 255}, WeaponType::Bomb, 4},
        {EnemyKind::Mage, L"Void Weaver", 48.f, 105.f, 14.f, 15.f, 1.02f, {192, 132, 252, 255}, WeaponType::Staff, 6},
        {EnemyKind::Brute, L"Iron Brute", 130.f, 88.f, 22.f, 22.f, 1.45f, {148, 163, 184, 255}, WeaponType::Hammer, 10}
    };
    int idx = static_cast<int>(kind);
    if (idx < 0 || idx > 5) idx = 0;
    return defs[idx];
}

const std::vector<BossDef>& getBosses() {
    static const std::vector<BossDef> bosses = {
        {L"Kurogane, The Crimson Ronin", {255, 59, 92, 255}, WeaponType::Katana, 1.85f, 28.f, 580.f, 145.f, 22.f},
        {L"Vexis, Twin-Star Marksman", {56, 189, 248, 255}, WeaponType::Bow, 1.75f, 26.f, 760.f, 150.f, 20.f},
        {L"Goliath, Iron Colossus", {245, 158, 11, 255}, WeaponType::Hammer, 2.20f, 34.f, 1150.f, 110.f, 30.f},
        {L"Nihilus, The Endless Monarch", {192, 132, 252, 255}, WeaponType::Staff, 2.00f, 30.f, 1450.f, 140.f, 26.f}
    };
    return bosses;
}

} // namespace ink
