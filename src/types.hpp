#pragma once

#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ink {

constexpr float PI = 3.14159265358979323846f;
constexpr float ARENA_W = 1900.0f;
constexpr float ARENA_H = 1300.0f;
constexpr float WALL_PAD = 44.0f;

struct ColorRGBA {
    uint8_t r = 255;
    uint8_t g = 255;
    uint8_t b = 255;
    uint8_t a = 255;
};

inline float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

inline float minf(float a, float b) { return a < b ? a : b; }
inline float maxf(float a, float b) { return a > b ? a : b; }

inline float dist2d(float ax, float ay, float bx, float by) {
    return std::hypot(bx - ax, by - ay);
}

enum class GameState {
    Title,
    MetaShop,
    Playing,
    Draft,
    Pause,
    GameOver
};

enum class WeaponType {
    Katana,
    Daggers,
    Bow,
    Staff,
    Hammer,
    Spear,
    Bomb
};

enum class Rarity {
    Common,
    Uncommon,
    Rare,
    Mythic
};

enum class EnemyKind {
    Grunt,
    Lancer,
    Archer,
    Bomber,
    Mage,
    Brute,
    Boss
};

enum class PickupType {
    Gold,
    Shard,
    Heal
};

struct ClassStats {
    float maxHp = 100.0f;
    float speed = 250.0f;
    float damage = 20.0f;
    float attackRate = 2.0f;
    float range = 90.0f;
    float arc = PI * 0.85f;
    float projSpeed = 0.0f;
    float homing = 0.0f;
    float knockback = 210.0f;
    float critChance = 0.12f;
    float critMult = 1.85f;
    int pierce = 0;
    int maxDashes = 2;
};

struct PlayerClassDef {
    std::string id;
    std::wstring name;
    std::wstring weaponName;
    WeaponType weaponType;
    ColorRGBA color;
    ColorRGBA scarfColor;
    std::wstring desc;
    std::wstring specialName;
    float specialCooldown;
    ClassStats stats;
};

struct PlayerMods {
    int killHeal = 0;
    int killHealCounter = 0;
    int multishot = 0;
    int pierce = 0;
    int frostAura = 0;
    int bleed = 0;
    int lightning = 0;
    int explodeOnKill = 0;
    int orbitBlades = 0;
    int dashClone = 0;
    int berserker = 0;
    int ricochet = 0;
    float percentHpDmg = 0.0f;
    int revives = 0;
};

struct Player {
    PlayerClassDef classDef;
    float x = ARENA_W * 0.5f;
    float y = ARENA_H * 0.5f;
    float vx = 0.0f;
    float vy = 0.0f;
    float radius = 15.0f;
    float scale = 1.05f;
    float aimAngle = 0.0f;
    float walkCycle = 0.0f;
    float swingProgress = 0.0f;
    float hitFlash = 0.0f;
    float invuln = 0.0f;

    float hp = 100.0f;
    float maxHp = 100.0f;
    float baseSpeed = 250.0f;
    float speedMult = 1.0f;
    float baseDamage = 20.0f;
    float damageMult = 1.0f;
    float baseAttackRate = 2.0f;
    float attackRateMult = 1.0f;
    float baseRange = 90.0f;
    float rangeMult = 1.0f;
    float arc = PI * 0.85f;
    float projSpeed = 0.0f;
    float homing = 0.0f;
    float baseKnockback = 210.0f;
    float knockbackMult = 1.0f;
    float critChance = 0.12f;
    float critMult = 1.85f;
    float damageReduction = 0.0f;
    float pickupRadius = 115.0f;
    float goldMult = 1.0f;
    float shardMult = 1.0f;

    int gold = 0;
    float attackCd = 0.0f;
    float specialCd = 0.0f;
    float specialCooldownMult = 1.0f;

    int maxDashes = 2;
    int dashCharges = 2;
    float dashRecharge = 1.8f;
    float dashRechargeTimer = 0.0f;
    float dashCooldownMult = 1.0f;
    float dashTimer = 0.0f;
    float dashDirX = 0.0f;
    float dashDirY = 0.0f;

    std::unordered_map<std::string, int> upgrades;
    PlayerMods mods;
};

struct UpgradeDef {
    std::string id;
    std::wstring name;
    std::wstring desc;
    Rarity rarity;
    std::function<void(Player&)> apply;
};

struct MetaUpgradeDef {
    std::string id;
    std::wstring name;
    std::wstring desc;
    int maxRank;
    int baseCost;
    int costStep;
};

struct EnemyDef {
    EnemyKind kind;
    std::wstring name;
    float hp;
    float speed;
    float damage;
    float radius;
    float scale;
    ColorRGBA color;
    WeaponType weapon;
    int gold;
};

struct BossDef {
    std::wstring name;
    ColorRGBA color;
    WeaponType weapon;
    float scale;
    float radius;
    float baseHp;
    float speed;
    float damage;
};

struct Enemy {
    uint64_t uid = 0;
    EnemyKind kind = EnemyKind::Grunt;
    std::wstring name;
    bool isElite = false;
    bool isBoss = false;

    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float kbVx = 0.0f;
    float kbVy = 0.0f;
    float hp = 30.0f;
    float maxHp = 30.0f;
    float speed = 140.0f;
    float damage = 10.0f;
    float radius = 14.0f;
    float scale = 1.0f;
    ColorRGBA color;
    ColorRGBA scarfColor{0, 0, 0, 0};
    bool hasScarf = false;
    WeaponType weapon = WeaponType::Daggers;
    int gold = 3;

    float aimAngle = 0.0f;
    float walkCycle = 0.0f;
    float swingProgress = 0.0f;
    float hitFlash = 0.0f;
    float attackTimer = 1.0f;
    float stateTimer = 0.0f;
    float chargeDirX = 0.0f;
    float chargeDirY = 0.0f;
    bool isCharging = false;
    int phaseCounter = 0;

    float bleedTimer = 0.0f;
    float bleedDps = 0.0f;
    float slowTimer = 0.0f;
    float bladeCd = 0.0f;
};

enum class ProjShape {
    Arrow,
    Orb,
    Crescent
};

struct Projectile {
    bool fromPlayer = true;
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float radius = 5.0f;
    float damage = 10.0f;
    bool isCrit = false;
    int pierce = 0;
    int bounces = 0;
    float homing = 0.0f;
    ColorRGBA color;
    ProjShape shape = ProjShape::Orb;
    float life = 1.0f;
    std::unordered_set<uint64_t> hitIds;
};

struct SlashFx {
    bool isRing = false;
    float x = 0.0f;
    float y = 0.0f;
    float angle = 0.0f;
    float arc = 0.0f;
    float radius = 60.0f;
    ColorRGBA color;
    float life = 0.2f;
    float maxLife = 0.2f;
};

struct Particle {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    ColorRGBA color;
    float size = 3.0f;
    float life = 0.3f;
    float maxLife = 0.3f;
};

struct Decal {
    float x = 0.0f;
    float y = 0.0f;
    ColorRGBA color;
    float radius = 14.0f;
    float alpha = 0.35f;
};

struct Pickup {
    float x = 0.0f;
    float y = 0.0f;
    PickupType type = PickupType::Gold;
    int amount = 1;
    float life = 25.0f;
};

struct FloatingText {
    float x = 0.0f;
    float y = 0.0f;
    float vy = -45.0f;
    std::wstring text;
    ColorRGBA color;
    float size = 14.0f;
    float life = 0.75f;
    float maxLife = 0.75f;
};

struct LightningArc {
    float x1 = 0.0f;
    float y1 = 0.0f;
    float x2 = 0.0f;
    float y2 = 0.0f;
    float life = 0.16f;
};

struct SpawnTelegraph {
    float x = 0.0f;
    float y = 0.0f;
    EnemyKind kind = EnemyKind::Grunt;
    bool isElite = false;
    float timer = 0.65f;
    float maxTimer = 0.65f;
};

struct ShadowClone {
    float x = 0.0f;
    float y = 0.0f;
    ColorRGBA color;
    float timer = 0.45f;
    float damage = 20.0f;
};

struct QueuedSpawn {
    EnemyKind kind;
    bool isElite;
};

struct RunStats {
    int kills = 0;
    int shards = 0;
    int combo = 0;
    float comboTimer = 0.0f;
    long long damageDealt = 0;
};

struct SaveData {
    int shards = 0;
    int bestWave = 0;
    int totalKills = 0;
    std::unordered_map<std::string, int> metaRanks;
};

struct RectF {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;

    bool contains(float px, float py) const {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

struct UIButton {
    RectF rect;
    std::string action;
    int index = -1;
};

} // namespace ink
