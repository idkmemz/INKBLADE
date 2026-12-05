#include "game.hpp"
#include "data.hpp"

#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>

namespace ink {

Game::Game() {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
}

void Game::init(AudioSystem* audio) {
    audio_ = audio;
    loadSave();
}

float Game::randf(float lo, float hi) {
    float t = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
    return lo + t * (hi - lo);
}

void Game::loadSave() {
    saveData_ = SaveData{};
    std::ifstream in("save.dat");
    if (!in.is_open()) return;
    std::string key;
    while (in >> key) {
        if (key == "shards") in >> saveData_.shards;
        else if (key == "bestWave") in >> saveData_.bestWave;
        else if (key == "totalKills") in >> saveData_.totalKills;
        else if (key == "meta") {
            std::string id;
            int rank = 0;
            in >> id >> rank;
            saveData_.metaRanks[id] = rank;
        }
    }
}

void Game::writeSave() {
    std::ofstream out("save.dat");
    if (!out.is_open()) return;
    out << "shards " << saveData_.shards << "\n";
    out << "bestWave " << saveData_.bestWave << "\n";
    out << "totalKills " << saveData_.totalKills << "\n";
    for (const auto& kv : saveData_.metaRanks) {
        out << "meta " << kv.first << " " << kv.second << "\n";
    }
}

int Game::remainingEnemies() const {
    return static_cast<int>(enemies_.size() + waveQueue_.size() + spawnTelegraphs_.size());
}

const Enemy* Game::activeBoss() const {
    for (const auto& e : enemies_) {
        if (e.isBoss && e.hp > 0.0f) return &e;
    }
    return nullptr;
}

void Game::startRun() {
    const auto& classes = getClasses();
    PlayerClassDef cls = classes[0];
    for (const auto& c : classes) {
        if (c.id == selectedClassId_) {
            cls = c;
            break;
        }
    }

    auto metaRank = [&](const std::string& id) -> int {
        auto it = saveData_.metaRanks.find(id);
        return it != saveData_.metaRanks.end() ? it->second : 0;
    };

    player_ = Player{};
    player_.classDef = cls;
    player_.x = ARENA_W * 0.5f;
    player_.y = ARENA_H * 0.5f;

    const auto& st = cls.stats;
    player_.maxHp = st.maxHp + metaRank("meta_hp") * 15.0f;
    player_.hp = player_.maxHp;
    player_.baseSpeed = st.speed;
    player_.speedMult = 1.0f + metaRank("meta_spd") * 0.05f;
    player_.baseDamage = st.damage;
    player_.damageMult = 1.0f + metaRank("meta_dmg") * 0.08f;
    player_.baseAttackRate = st.attackRate;
    player_.baseRange = st.range;
    player_.arc = st.arc;
    player_.projSpeed = st.projSpeed;
    player_.homing = st.homing;
    player_.baseKnockback = st.knockback;
    player_.critChance = st.critChance + metaRank("meta_crit") * 0.04f;
    player_.critMult = st.critMult;
    player_.maxDashes = st.maxDashes;
    player_.dashCharges = st.maxDashes;
    player_.mods.pierce = st.pierce;

    int greed = metaRank("meta_greed");
    player_.goldMult = 1.0f + greed * 0.15f;
    player_.shardMult = (1.0f + greed * 0.15f) * (nightmare_ ? 1.5f : 1.0f);

    enemies_.clear();
    projectiles_.clear();
    slashes_.clear();
    particles_.clear();
    decals_.clear();
    pickups_.clear();
    floatingTexts_.clear();
    lightningArcs_.clear();
    spawnTelegraphs_.clear();
    shadowClones_.clear();

    wave_ = 1;
    waveClearing_ = false;
    waveClearDelay_ = 0.0f;
    runStats_ = RunStats{};
    hitstop_ = 0.0f;
    shake_ = 0.0f;
    camX_ = player_.x;
    camY_ = player_.y;
    state_ = GameState::Playing;
    startWave(1);
}

float Game::waveMultiplier() const {
    float diffMult = nightmare_ ? 1.32f : 1.0f;
    float w = static_cast<float>(wave_ - 1);
    return (1.0f + w * 0.17f + std::pow(w, 1.3f) * 0.035f) * diffMult;
}

void Game::startWave(int w) {
    wave_ = w;
    waveQueue_.clear();
    waveClearing_ = false;
    waveSpawnTimer_ = 0.25f;

    int budget = static_cast<int>(6.0f + w * 3.4f + std::pow(static_cast<float>(w), 1.2f) * 0.7f);
    std::vector<EnemyKind> pool = {EnemyKind::Grunt, EnemyKind::Archer};
    if (w >= 2) pool.push_back(EnemyKind::Lancer);
    if (w >= 3) pool.push_back(EnemyKind::Bomber);
    if (w >= 4) pool.push_back(EnemyKind::Mage);
    if (w >= 6) pool.push_back(EnemyKind::Brute);

    float eliteChance = minf(0.32f, maxf(0.0f, (w - 2) * 0.025f));
    for (int i = 0; i < budget; ++i) {
        EnemyKind k = pool[std::rand() % pool.size()];
        bool elite = randf(0.0f, 1.0f) < eliteChance;
        waveQueue_.push_back({k, elite});
    }

    if (w % 5 == 0) {
        const auto& bosses = getBosses();
        int idx = ((w / 5) - 1) % static_cast<int>(bosses.size());
        int cycle = ((w / 5) - 1) / static_cast<int>(bosses.size());
        spawnBoss(bosses[idx], cycle);
        if (audio_) audio_->bossWarn();
        wchar_t buf[48];
        std::swprintf(buf, 48, L"BOSS WAVE %d!", w);
        addFloatingText(player_.x, player_.y - 70.0f, buf, {255, 70, 85, 255}, 22.0f);
    } else {
        wchar_t buf[32];
        std::swprintf(buf, 32, L"WAVE %d", w);
        addFloatingText(player_.x, player_.y - 60.0f, buf, {248, 250, 252, 255}, 20.0f);
    }
}

void Game::spawnEnemy(EnemyKind kind, bool isElite, float forcedX, float forcedY) {
    const EnemyDef& def = getEnemyDef(kind);
    float mult = waveMultiplier();
    float eliteMult = isElite ? 2.1f : 1.0f;

    Enemy e;
    e.uid = nextEnemyUid_++;
    e.kind = kind;
    e.name = isElite ? (L"Elite " + def.name) : def.name;
    e.isElite = isElite;
    e.x = forcedX;
    e.y = forcedY;
    e.maxHp = std::round(def.hp * mult * eliteMult);
    e.hp = e.maxHp;
    e.speed = def.speed * (1.0f + minf(0.45f, wave_ * 0.012f)) * (isElite ? 1.12f : 1.0f);
    e.damage = std::round(def.damage * (1.0f + (wave_ - 1) * 0.11f) * (isElite ? 1.3f : 1.0f));
    e.radius = def.radius * (isElite ? 1.2f : 1.0f);
    e.scale = def.scale * (isElite ? 1.2f : 1.0f);
    e.color = def.color;
    e.weapon = def.weapon;
    e.gold = static_cast<int>(std::round(def.gold * (isElite ? 2.5f : 1.0f)));
    e.walkCycle = randf(0.0f, 10.0f);
    e.attackTimer = randf(0.4f, 1.3f);
    enemies_.push_back(e);
}

void Game::spawnBoss(const BossDef& def, int cycle) {
    float mult = waveMultiplier() * (1.0f + cycle * 0.75f);
    float ang = randf(0.0f, 2.0f * PI);

    Enemy b;
    b.uid = nextEnemyUid_++;
    b.kind = EnemyKind::Boss;
    b.name = def.name;
    b.isBoss = true;
    b.isElite = true;
    b.hasScarf = true;
    b.scarfColor = def.color;
    b.x = clampf(player_.x + std::cos(ang) * 380.0f, WALL_PAD + 60.0f, ARENA_W - WALL_PAD - 60.0f);
    b.y = clampf(player_.y + std::sin(ang) * 380.0f, WALL_PAD + 60.0f, ARENA_H - WALL_PAD - 60.0f);
    b.maxHp = std::round(def.baseHp * mult);
    b.hp = b.maxHp;
    b.speed = def.speed * (1.0f + cycle * 0.1f);
    b.damage = std::round(def.damage * (1.0f + maxf(0.0f, static_cast<float>(wave_ - 5)) * 0.09f));
    b.radius = def.radius;
    b.scale = def.scale;
    b.color = def.color;
    b.weapon = def.weapon;
    b.gold = 35 + wave_ * 3;
    b.attackTimer = 1.4f;
    enemies_.push_back(b);
}

void Game::addFloatingText(float x, float y, const std::wstring& text, ColorRGBA color, float size) {
    floatingTexts_.push_back({x, y, -46.0f, text, color, size, 0.75f, 0.75f});
}

void Game::spawnParticles(float x, float y, ColorRGBA color, int count, float speed, float size) {
    for (int i = 0; i < count; ++i) {
        float a = randf(0.0f, 2.0f * PI);
        float sp = randf(speed * 0.35f, speed);
        particles_.push_back({x, y, std::cos(a) * sp, std::sin(a) * sp, color, randf(size * 0.6f, size * 1.3f), randf(0.22f, 0.55f), 0.55f});
    }
}

void Game::addDecal(float x, float y, ColorRGBA color, float radius) {
    decals_.push_back({x, y, color, radius, 0.35f});
    if (decals_.size() > 90) decals_.erase(decals_.begin());
}

void Game::damageEnemy(Enemy& e, float rawDmg, bool isCrit, float kx, float ky, float kbForce) {
    if (e.hp <= 0.0f) return;

    float dmg = rawDmg;
    if (player_.mods.percentHpDmg > 0.0f) {
        float pct = e.isBoss ? player_.mods.percentHpDmg * 0.5f : player_.mods.percentHpDmg;
        dmg += std::round(e.maxHp * pct);
    }

    e.hp -= dmg;
    e.hitFlash = 0.11f;
    runStats_.damageDealt += static_cast<long long>(dmg);

    float kbResist = e.isBoss ? 0.12f : (e.kind == EnemyKind::Brute ? 0.35f : 1.0f);
    e.kbVx += kx * kbForce * kbResist;
    e.kbVy += ky * kbForce * kbResist;

    if (player_.mods.bleed > 0) {
        e.bleedTimer = 2.5f;
        e.bleedDps = maxf(e.bleedDps, player_.baseDamage * player_.damageMult * 0.16f * player_.mods.bleed);
    }

    wchar_t dBuf[32];
    std::swprintf(dBuf, 32, isCrit ? L"%d!" : L"%d", static_cast<int>(dmg));
    addFloatingText(e.x + randf(-10.0f, 10.0f), e.y - 24.0f * e.scale, dBuf,
                    isCrit ? ColorRGBA{250, 204, 21, 255} : ColorRGBA{248, 250, 252, 255}, isCrit ? 18.0f : 13.0f);

    spawnParticles(e.x, e.y, e.color, isCrit ? 9 : 5, isCrit ? 200.0f : 120.0f, 3.0f);
    if (audio_) audio_->hit(isCrit);

    if (isCrit) {
        hitstop_ = maxf(hitstop_, 0.025f);
        shake_ = maxf(shake_, 4.0f);
    }

    if (player_.mods.lightning > 0 && randf(0.0f, 1.0f) < 0.35f) {
        triggerLightning(e, std::round(dmg * 0.55f * player_.mods.lightning), 3);
    }

    if (e.hp <= 0.0f) {
        handleEnemyDeath(e);
    }
}

void Game::triggerLightning(Enemy& source, float dmg, int jumps) {
    Enemy* curr = &source;
    std::unordered_set<uint64_t> hitSet;
    hitSet.insert(curr->uid);

    for (int j = 0; j < jumps; ++j) {
        Enemy* best = nullptr;
        float bestD = 230.0f;
        for (auto& other : enemies_) {
            if (other.hp <= 0.0f || hitSet.count(other.uid)) continue;
            float d = dist2d(curr->x, curr->y, other.x, other.y);
            if (d < bestD) {
                bestD = d;
                best = &other;
            }
        }
        if (!best) break;
        hitSet.insert(best->uid);
        lightningArcs_.push_back({curr->x, curr->y - 10.0f, best->x, best->y - 10.0f, 0.16f});
        best->hp -= dmg;
        best->hitFlash = 0.08f;
        wchar_t buf[24];
        std::swprintf(buf, 24, L"%d", static_cast<int>(dmg));
        addFloatingText(best->x, best->y - 20.0f, buf, {56, 189, 248, 255}, 13.0f);
        if (best->hp <= 0.0f) handleEnemyDeath(*best);
        curr = best;
    }
}

void Game::handleEnemyDeath(Enemy& e) {
    runStats_.kills += 1;
    runStats_.combo += 1;
    runStats_.comboTimer = 2.6f;
    if (audio_) audio_->kill();

    addDecal(e.x, e.y + 12.0f, e.isBoss ? ColorRGBA{255, 70, 85, 255} : ColorRGBA{51, 65, 85, 255}, e.radius * 1.15f);
    spawnParticles(e.x, e.y, e.color, e.isBoss ? 34 : 14, e.isBoss ? 280.0f : 180.0f, e.isBoss ? 5.0f : 3.5f);
    if (e.isBoss) {
        shake_ = maxf(shake_, 14.0f);
        hitstop_ = maxf(hitstop_, 0.07f);
    }

    if (e.kind == EnemyKind::Bomber) {
        triggerExplosion(e.x, e.y, 92.0f, std::round(e.damage * 1.1f), true);
    }

    if (player_.mods.explodeOnKill > 0) {
        triggerExplosion(e.x, e.y, 75.0f + player_.mods.explodeOnKill * 15.0f,
                         std::round(player_.baseDamage * player_.damageMult * 0.7f * player_.mods.explodeOnKill), false);
    }

    if (player_.mods.killHeal > 0) {
        player_.mods.killHealCounter += 1;
        if (player_.mods.killHealCounter >= 4) {
            player_.mods.killHealCounter = 0;
            player_.hp = minf(player_.maxHp, player_.hp + static_cast<float>(player_.mods.killHeal));
            wchar_t buf[24];
            std::swprintf(buf, 24, L"+%d", player_.mods.killHeal);
            addFloatingText(player_.x, player_.y - 30.0f, buf, {74, 222, 128, 255}, 14.0f);
        }
    }

    int goldVal = (std::max)(1, static_cast<int>(std::round(e.gold * player_.goldMult)));
    pickups_.push_back({e.x + randf(-8.0f, 8.0f), e.y + randf(-8.0f, 8.0f), PickupType::Gold, goldVal, 25.0f});

    if (e.isElite || e.isBoss || randf(0.0f, 1.0f) < 0.22f) {
        int sv = e.isBoss ? (10 + wave_) : (e.isElite ? 3 : 1);
        int shardVal = (std::max)(1, static_cast<int>(std::round(sv * player_.shardMult)));
        pickups_.push_back({e.x + randf(-12.0f, 12.0f), e.y + randf(-12.0f, 12.0f), PickupType::Shard, shardVal, 30.0f});
    }

    if (randf(0.0f, 1.0f) < (e.isBoss ? 1.0f : 0.08f)) {
        pickups_.push_back({e.x + randf(-10.0f, 10.0f), e.y + randf(-10.0f, 10.0f), PickupType::Heal, e.isBoss ? 35 : 14, 25.0f});
    }
}

void Game::triggerExplosion(float x, float y, float radius, float dmg, bool hurtsPlayer) {
    if (audio_) audio_->explosion();
    shake_ = maxf(shake_, 8.0f);
    spawnParticles(x, y, {251, 146, 60, 255}, 18, 250.0f, 5.0f);
    slashes_.push_back({true, x, y, 0.0f, 0.0f, radius, {251, 146, 60, 255}, 0.24f, 0.24f});

    for (auto& e : enemies_) {
        if (e.hp <= 0.0f) continue;
        if (dist2d(x, y, e.x, e.y) <= radius + e.radius) {
            float ang = std::atan2(e.y - y, e.x - x);
            damageEnemy(e, dmg, false, std::cos(ang), std::sin(ang), 240.0f);
        }
    }

    if (hurtsPlayer && dist2d(x, y, player_.x, player_.y) <= radius + player_.radius) {
        damagePlayer(dmg);
    }
}

void Game::damagePlayer(float rawDmg) {
    if (player_.invuln > 0.0f || player_.dashTimer > 0.0f || state_ != GameState::Playing) return;
    float dmg = maxf(1.0f, std::round(rawDmg * (1.0f - player_.damageReduction)));
    player_.hp -= dmg;
    player_.hitFlash = 0.16f;
    player_.invuln = 0.45f;
    shake_ = maxf(shake_, 10.0f);
    if (audio_) audio_->hurt();

    wchar_t buf[24];
    std::swprintf(buf, 24, L"-%d", static_cast<int>(dmg));
    addFloatingText(player_.x, player_.y - 32.0f, buf, {255, 70, 85, 255}, 16.0f);
    spawnParticles(player_.x, player_.y, {255, 70, 85, 255}, 10, 180.0f, 4.0f);

    if (player_.hp <= 0.0f) {
        if (player_.mods.revives > 0) {
            player_.mods.revives -= 1;
            player_.hp = std::round(player_.maxHp * 0.6f);
            player_.invuln = 1.6f;
            addFloatingText(player_.x, player_.y - 50.0f, L"INK PHOENIX!", {251, 191, 36, 255}, 22.0f);
            triggerExplosion(player_.x, player_.y, 180.0f, player_.baseDamage * player_.damageMult * 3.0f, false);
        } else {
            player_.hp = 0.0f;
            endRun();
        }
    }
}

void Game::performAttack() {
    const auto& cls = player_.classDef;
    float angle = player_.aimAngle;
    float rate = player_.baseAttackRate * player_.attackRateMult;
    player_.attackCd = 1.0f / rate;
    player_.swingProgress = 1.0f;

    auto computeDmg = [&](bool& isCrit) -> float {
        float dmg = player_.baseDamage * player_.damageMult;
        if (player_.mods.berserker > 0) {
            float missing = maxf(0.0f, 1.0f - player_.hp / player_.maxHp);
            dmg *= 1.0f + missing * 0.7f * player_.mods.berserker;
        }
        isCrit = randf(0.0f, 1.0f) < player_.critChance;
        if (isCrit) dmg *= player_.critMult;
        return std::round(dmg);
    };

    if (cls.weaponType == WeaponType::Katana || cls.weaponType == WeaponType::Daggers || cls.weaponType == WeaponType::Hammer) {
        if (audio_) audio_->slash();
        float range = player_.baseRange * player_.rangeMult;
        float arc = player_.arc;
        slashes_.push_back({false, player_.x, player_.y, angle, arc, range, cls.color, 0.16f, 0.16f});

        bool isCrit = false;
        float dmg = computeDmg(isCrit);
        float kb = player_.baseKnockback * player_.knockbackMult;

        for (auto& e : enemies_) {
            if (e.hp <= 0.0f) continue;
            float dx = e.x - player_.x;
            float dy = e.y - player_.y;
            float d = std::hypot(dx, dy);
            if (d <= range + e.radius) {
                float diff = std::atan2(dy, dx) - angle;
                while (diff > PI) diff -= 2.0f * PI;
                while (diff < -PI) diff += 2.0f * PI;
                if (std::abs(diff) <= arc * 0.55f || d < 26.0f) {
                    float ang = std::atan2(dy, dx);
                    damageEnemy(e, dmg, isCrit, std::cos(ang), std::sin(ang), kb);
                }
            }
        }

        int waves = player_.mods.multishot + (player_.mods.ricochet > 0 ? 1 : 0);
        for (int i = 0; i < waves; ++i) {
            float spread = (static_cast<float>(i) - (waves - 1) * 0.5f) * 0.24f;
            Projectile pr;
            pr.fromPlayer = true;
            pr.x = player_.x + std::cos(angle + spread) * 20.0f;
            pr.y = player_.y + std::sin(angle + spread) * 20.0f;
            pr.vx = std::cos(angle + spread) * 520.0f;
            pr.vy = std::sin(angle + spread) * 520.0f;
            pr.radius = 10.0f * player_.rangeMult;
            pr.damage = std::round(dmg * 0.6f);
            pr.isCrit = isCrit;
            pr.pierce = 1 + player_.mods.pierce;
            pr.bounces = player_.mods.ricochet;
            pr.color = cls.color;
            pr.shape = ProjShape::Crescent;
            pr.life = 0.65f;
            projectiles_.push_back(std::move(pr));
        }
    } else {
        if (audio_) {
            if (cls.weaponType == WeaponType::Bow) audio_->shoot();
            else audio_->magic();
        }
        int count = 1 + player_.mods.multishot;
        for (int i = 0; i < count; ++i) {
            float a = angle + (static_cast<float>(i) - (count - 1) * 0.5f) * 0.14f;
            bool isCrit = false;
            float dmg = computeDmg(isCrit);
            Projectile pr;
            pr.fromPlayer = true;
            pr.x = player_.x + std::cos(a) * 18.0f;
            pr.y = player_.y + std::sin(a) * 18.0f;
            pr.vx = std::cos(a) * player_.projSpeed;
            pr.vy = std::sin(a) * player_.projSpeed;
            pr.radius = (cls.weaponType == WeaponType::Staff ? 7.0f : 5.0f) * std::sqrt(player_.rangeMult);
            pr.damage = dmg;
            pr.isCrit = isCrit;
            pr.pierce = player_.mods.pierce;
            pr.bounces = player_.mods.ricochet;
            pr.homing = player_.homing;
            pr.color = cls.color;
            pr.shape = cls.weaponType == WeaponType::Bow ? ProjShape::Arrow : ProjShape::Orb;
            pr.life = (player_.baseRange * player_.rangeMult) / player_.projSpeed;
            projectiles_.push_back(std::move(pr));
        }
    }
}

void Game::performSpecial() {
    if (player_.specialCd > 0.0f || state_ != GameState::Playing) return;
    const auto& cls = player_.classDef;
    player_.specialCd = cls.specialCooldown * player_.specialCooldownMult;

    bool isCrit = randf(0.0f, 1.0f) < player_.critChance;
    float dmg = std::round(player_.baseDamage * player_.damageMult * (isCrit ? player_.critMult : 1.0f));

    if (cls.id == "samurai") {
        if (audio_) audio_->slash();
        shake_ = maxf(shake_, 8.0f);
        float r = player_.baseRange * player_.rangeMult * 1.65f;
        slashes_.push_back({true, player_.x, player_.y, 0.0f, 0.0f, r, cls.color, 0.25f, 0.25f});
        for (auto& e : enemies_) {
            if (e.hp > 0.0f && dist2d(player_.x, player_.y, e.x, e.y) <= r + e.radius) {
                float ang = std::atan2(e.y - player_.y, e.x - player_.x);
                damageEnemy(e, std::round(dmg * 1.9f), isCrit, std::cos(ang), std::sin(ang), 340.0f);
            }
        }
    } else if (cls.id == "rogue" || cls.id == "ranger") {
        if (audio_) audio_->shoot();
        int count = (cls.id == "rogue" ? 9 : 7) + player_.mods.multishot * 2;
        float speed = cls.id == "rogue" ? 680.0f : 820.0f;
        float mult = cls.id == "rogue" ? 1.1f : 1.25f;
        int pierce = (cls.id == "rogue" ? 1 : 3) + player_.mods.pierce;
        for (int i = 0; i < count; ++i) {
            float a = player_.aimAngle + (static_cast<float>(i) - (count - 1) * 0.5f) * 0.11f;
            Projectile pr;
            pr.fromPlayer = true;
            pr.x = player_.x;
            pr.y = player_.y;
            pr.vx = std::cos(a) * speed;
            pr.vy = std::sin(a) * speed;
            pr.radius = 5.5f;
            pr.damage = std::round(dmg * mult);
            pr.isCrit = isCrit;
            pr.pierce = pierce;
            pr.bounces = player_.mods.ricochet;
            pr.color = cls.color;
            pr.shape = ProjShape::Arrow;
            pr.life = 0.85f;
            projectiles_.push_back(std::move(pr));
        }
    } else if (cls.id == "mage") {
        if (audio_) audio_->magic();
        shake_ = maxf(shake_, 9.0f);
        float r = 210.0f * player_.rangeMult;
        slashes_.push_back({true, player_.x, player_.y, 0.0f, 0.0f, r, cls.color, 0.3f, 0.3f});
        for (auto& e : enemies_) {
            if (e.hp > 0.0f && dist2d(player_.x, player_.y, e.x, e.y) <= r + e.radius) {
                float ang = std::atan2(e.y - player_.y, e.x - player_.x);
                e.slowTimer = maxf(e.slowTimer, 2.5f);
                damageEnemy(e, std::round(dmg * 1.85f), isCrit, std::cos(ang), std::sin(ang), 360.0f);
            }
        }
    } else if (cls.id == "titan") {
        if (audio_) audio_->explosion();
        shake_ = maxf(shake_, 13.0f);
        float r = 175.0f * player_.rangeMult;
        slashes_.push_back({true, player_.x, player_.y, 0.0f, 0.0f, r, cls.color, 0.28f, 0.28f});
        for (auto& e : enemies_) {
            if (e.hp > 0.0f && dist2d(player_.x, player_.y, e.x, e.y) <= r + e.radius) {
                float ang = std::atan2(e.y - player_.y, e.x - player_.x);
                damageEnemy(e, std::round(dmg * 2.2f), isCrit, std::cos(ang), std::sin(ang), 520.0f);
            }
        }
    }
}

void Game::performDash() {
    if (player_.dashCharges <= 0 || player_.dashTimer > 0.0f || state_ != GameState::Playing) return;
    float dx = 0.0f, dy = 0.0f;
    if (keys_['W'] || keys_[VK_UP]) dy -= 1.0f;
    if (keys_['S'] || keys_[VK_DOWN]) dy += 1.0f;
    if (keys_['A'] || keys_[VK_LEFT]) dx -= 1.0f;
    if (keys_['D'] || keys_[VK_RIGHT]) dx += 1.0f;

    if (dx == 0.0f && dy == 0.0f) {
        dx = std::cos(player_.aimAngle);
        dy = std::sin(player_.aimAngle);
    } else {
        float len = std::hypot(dx, dy);
        dx /= len;
        dy /= len;
    }

    player_.dashCharges -= 1;
    player_.dashTimer = 0.16f;
    player_.dashDirX = dx;
    player_.dashDirY = dy;
    if (audio_) audio_->dash();
    spawnParticles(player_.x, player_.y, player_.classDef.scarfColor, 10, 140.0f, 3.0f);

    if (player_.mods.dashClone > 0) {
        shadowClones_.push_back({player_.x, player_.y, player_.classDef.scarfColor, 0.45f,
                                 std::round(player_.baseDamage * player_.damageMult * (1.2f + 0.5f * player_.mods.dashClone))});
    }
}

void Game::updateEnemyAI(Enemy& e, float dt, float d, float dirX, float dirY, float slowFactor) {
    float spd = e.speed * slowFactor;
    if (e.kind == EnemyKind::Grunt || e.kind == EnemyKind::Bomber || e.kind == EnemyKind::Brute) {
        e.vx = dirX * spd;
        e.vy = dirY * spd;
    } else if (e.kind == EnemyKind::Lancer) {
        if (e.isCharging) {
            e.stateTimer -= dt;
            if (e.stateTimer > 0.32f) {
                e.vx = 0.0f;
                e.vy = 0.0f;
            } else {
                e.vx = e.chargeDirX * spd * 3.5f;
                e.vy = e.chargeDirY * spd * 3.5f;
            }
            if (e.stateTimer <= 0.0f) {
                e.isCharging = false;
                e.attackTimer = 1.8f;
            }
        } else {
            e.vx = dirX * spd;
            e.vy = dirY * spd;
            e.attackTimer -= dt;
            if (e.attackTimer <= 0.0f && d < 280.0f) {
                e.isCharging = true;
                e.stateTimer = 0.72f;
                e.chargeDirX = dirX;
                e.chargeDirY = dirY;
            }
        }
    } else if (e.kind == EnemyKind::Archer || e.kind == EnemyKind::Mage) {
        float ideal = e.kind == EnemyKind::Archer ? 290.0f : 250.0f;
        if (d > ideal + 35.0f) {
            e.vx = dirX * spd;
            e.vy = dirY * spd;
        } else if (d < ideal - 55.0f) {
            e.vx = -dirX * spd * 0.75f;
            e.vy = -dirY * spd * 0.75f;
        } else {
            e.vx = -dirY * spd * 0.5f;
            e.vy = dirX * spd * 0.5f;
        }

        e.attackTimer -= dt;
        e.isCharging = e.attackTimer < 0.35f;
        if (e.attackTimer <= 0.0f) {
            e.attackTimer = e.kind == EnemyKind::Archer ? 2.1f : 2.5f;
            e.swingProgress = 1.0f;
            float projSpd = e.kind == EnemyKind::Archer ? 370.0f : 280.0f;
            int count = e.kind == EnemyKind::Mage ? 3 : 1;
            for (int c = 0; c < count; ++c) {
                float a = e.aimAngle + (static_cast<float>(c) - (count - 1) * 0.5f) * 0.25f;
                Projectile pr;
                pr.fromPlayer = false;
                pr.x = e.x;
                pr.y = e.y;
                pr.vx = std::cos(a) * projSpd;
                pr.vy = std::sin(a) * projSpd;
                pr.radius = e.kind == EnemyKind::Mage ? 7.0f : 5.0f;
                pr.damage = e.damage;
                pr.color = e.color;
                pr.shape = e.kind == EnemyKind::Archer ? ProjShape::Arrow : ProjShape::Orb;
                pr.life = 2.6f;
                projectiles_.push_back(std::move(pr));
            }
        }
    }
}

void Game::updateBossAI(Enemy& b, float dt, float /*d*/, float dirX, float dirY, float slowFactor) {
    float spd = b.speed * slowFactor;
    if (b.isCharging) {
        b.stateTimer -= dt;
        if (b.stateTimer > 0.38f) {
            b.vx = 0.0f;
            b.vy = 0.0f;
        } else {
            b.vx = b.chargeDirX * spd * 3.6f;
            b.vy = b.chargeDirY * spd * 3.6f;
        }
        if (b.stateTimer <= 0.0f) b.isCharging = false;
        return;
    }

    b.vx = dirX * spd;
    b.vy = dirY * spd;
    b.attackTimer -= dt;

    if (b.attackTimer <= 0.0f) {
        b.phaseCounter = (b.phaseCounter + 1) % 3;
        b.attackTimer = maxf(1.2f, 2.2f - wave_ * 0.02f);
        b.swingProgress = 1.0f;

        if (b.phaseCounter == 0) {
            b.isCharging = true;
            b.stateTimer = 0.85f;
            b.chargeDirX = dirX;
            b.chargeDirY = dirY;
        } else if (b.phaseCounter == 1) {
            int bolts = 10 + (std::min)(8, (wave_ / 5) * 2);
            for (int i = 0; i < bolts; ++i) {
                float a = (static_cast<float>(i) / bolts) * 2.0f * PI + b.aimAngle;
                Projectile pr;
                pr.fromPlayer = false;
                pr.x = b.x;
                pr.y = b.y;
                pr.vx = std::cos(a) * 300.0f;
                pr.vy = std::sin(a) * 300.0f;
                pr.radius = 7.0f;
                pr.damage = b.damage;
                pr.color = b.color;
                pr.shape = ProjShape::Orb;
                pr.life = 3.0f;
                projectiles_.push_back(std::move(pr));
            }
        } else {
            for (int i = -2; i <= 2; ++i) {
                float a = b.aimAngle + i * 0.16f;
                Projectile pr;
                pr.fromPlayer = false;
                pr.x = b.x;
                pr.y = b.y;
                pr.vx = std::cos(a) * 380.0f;
                pr.vy = std::sin(a) * 380.0f;
                pr.radius = 6.0f;
                pr.damage = b.damage;
                pr.color = b.color;
                pr.shape = b.weapon == WeaponType::Bow ? ProjShape::Arrow : ProjShape::Orb;
                pr.life = 2.5f;
                projectiles_.push_back(std::move(pr));
            }
            if (enemies_.size() < 18) {
                float sx = clampf(b.x + randf(-120.0f, 120.0f), WALL_PAD + 30.0f, ARENA_W - WALL_PAD - 30.0f);
                float sy = clampf(b.y + randf(-120.0f, 120.0f), WALL_PAD + 30.0f, ARENA_H - WALL_PAD - 30.0f);
                spawnTelegraphs_.push_back({sx, sy, EnemyKind::Grunt, false, 0.65f, 0.65f});
            }
        }
    }
}

void Game::update(float dt, int viewW, int viewH) {
    viewW_ = viewW;
    viewH_ = viewH;
    elapsed_ += dt;
    if (state_ != GameState::Playing) return;

    if (hitstop_ > 0.0f) {
        hitstop_ -= dt;
        return;
    }

    if (shake_ > 0.0f) shake_ = maxf(0.0f, shake_ - dt * 28.0f);

    if (runStats_.comboTimer > 0.0f) {
        runStats_.comboTimer -= dt;
        if (runStats_.comboTimer <= 0.0f) runStats_.combo = 0;
    }

    // Player movement
    float mx = 0.0f, my = 0.0f;
    if (keys_['W'] || keys_[VK_UP]) my -= 1.0f;
    if (keys_['S'] || keys_[VK_DOWN]) my += 1.0f;
    if (keys_['A'] || keys_[VK_LEFT]) mx -= 1.0f;
    if (keys_['D'] || keys_[VK_RIGHT]) mx += 1.0f;

    float moveSpeed = player_.baseSpeed * player_.speedMult;
    if (player_.dashTimer > 0.0f) {
        player_.dashTimer -= dt;
        player_.vx = player_.dashDirX * moveSpeed * 3.1f;
        player_.vy = player_.dashDirY * moveSpeed * 3.1f;
        if (randf(0.0f, 1.0f) < 0.7f) {
            particles_.push_back({player_.x, player_.y, 0.0f, 0.0f, player_.classDef.scarfColor, 5.0f, 0.18f, 0.18f});
        }
    } else if (mx != 0.0f || my != 0.0f) {
        float len = std::hypot(mx, my);
        player_.vx = (mx / len) * moveSpeed;
        player_.vy = (my / len) * moveSpeed;
    } else {
        player_.vx *= std::pow(0.001f, dt);
        player_.vy *= std::pow(0.001f, dt);
    }

    player_.x = clampf(player_.x + player_.vx * dt, WALL_PAD, ARENA_W - WALL_PAD);
    player_.y = clampf(player_.y + player_.vy * dt, WALL_PAD, ARENA_H - WALL_PAD);
    float pSpd = std::hypot(player_.vx, player_.vy);
    if (pSpd > 15.0f) player_.walkCycle += dt * (pSpd / 220.0f);

    if (autoAim_ && !enemies_.empty()) {
        const Enemy* nearest = nullptr;
        float bestD = 1e9f;
        for (const auto& e : enemies_) {
            float d = dist2d(player_.x, player_.y, e.x, e.y);
            if (d < bestD) { bestD = d; nearest = &e; }
        }
        if (nearest) player_.aimAngle = std::atan2(nearest->y - player_.y, nearest->x - player_.x);
    } else {
        float wx = camX_ - viewW * 0.5f + static_cast<float>(mouseX_);
        float wy = camY_ - viewH * 0.5f + static_cast<float>(mouseY_);
        player_.aimAngle = std::atan2(wy - player_.y, wx - player_.x);
    }

    if (player_.invuln > 0.0f) player_.invuln -= dt;
    if (player_.hitFlash > 0.0f) player_.hitFlash -= dt;
    if (player_.swingProgress > 0.0f) player_.swingProgress = maxf(0.0f, player_.swingProgress - dt * 5.5f);
    if (player_.attackCd > 0.0f) player_.attackCd -= dt;
    if (player_.specialCd > 0.0f) player_.specialCd = maxf(0.0f, player_.specialCd - dt);

    if (player_.dashCharges < player_.maxDashes) {
        player_.dashRechargeTimer += dt;
        float needed = player_.dashRecharge * player_.dashCooldownMult;
        if (player_.dashRechargeTimer >= needed) {
            player_.dashRechargeTimer = 0.0f;
            player_.dashCharges += 1;
        }
    }

    if ((mouseDown_ || keys_['J'] || autoAim_) && player_.attackCd <= 0.0f) {
        performAttack();
    }

    if (player_.mods.frostAura > 0) {
        float auraR = 135.0f + player_.mods.frostAura * 25.0f;
        for (auto& e : enemies_) {
            if (dist2d(player_.x, player_.y, e.x, e.y) <= auraR) {
                e.slowTimer = maxf(e.slowTimer, 0.25f);
            }
        }
    }

    if (player_.mods.orbitBlades > 0) {
        int count = player_.mods.orbitBlades;
        float orbitR = 68.0f;
        for (int i = 0; i < count; ++i) {
            float a = elapsed_ * 4.2f + (static_cast<float>(i) / count) * 2.0f * PI;
            float bx = player_.x + std::cos(a) * orbitR;
            float by = player_.y + std::sin(a) * orbitR;
            for (auto& e : enemies_) {
                if (e.hp > 0.0f && e.bladeCd <= 0.0f && dist2d(bx, by, e.x, e.y) <= e.radius + 12.0f) {
                    e.bladeCd = 0.35f;
                    float ang = std::atan2(e.y - player_.y, e.x - player_.x);
                    damageEnemy(e, std::round(player_.baseDamage * player_.damageMult * 0.65f), false, std::cos(ang), std::sin(ang), 90.0f);
                }
            }
        }
    }

    for (int i = static_cast<int>(shadowClones_.size()) - 1; i >= 0; --i) {
        shadowClones_[i].timer -= dt;
        if (shadowClones_[i].timer <= 0.0f) {
            triggerExplosion(shadowClones_[i].x, shadowClones_[i].y, 110.0f, shadowClones_[i].damage, false);
            shadowClones_.erase(shadowClones_.begin() + i);
        }
    }

    if (!waveQueue_.empty()) {
        waveSpawnTimer_ -= dt;
        if (waveSpawnTimer_ <= 0.0f) {
            int batch = (std::min)(static_cast<int>(waveQueue_.size()), 1 + wave_ / 4);
            for (int b = 0; b < batch; ++b) {
                QueuedSpawn item = waveQueue_.front();
                waveQueue_.erase(waveQueue_.begin());
                float sx = ARENA_W * 0.5f, sy = ARENA_H * 0.5f;
                for (int t = 0; t < 8; ++t) {
                    sx = randf(WALL_PAD + 40.0f, ARENA_W - WALL_PAD - 40.0f);
                    sy = randf(WALL_PAD + 40.0f, ARENA_H - WALL_PAD - 40.0f);
                    if (dist2d(sx, sy, player_.x, player_.y) > 280.0f) break;
                }
                spawnTelegraphs_.push_back({sx, sy, item.kind, item.isElite, 0.65f, 0.65f});
            }
            waveSpawnTimer_ = maxf(0.35f, 1.35f - wave_ * 0.04f);
        }
    }

    for (int i = static_cast<int>(spawnTelegraphs_.size()) - 1; i >= 0; --i) {
        spawnTelegraphs_[i].timer -= dt;
        if (spawnTelegraphs_[i].timer <= 0.0f) {
            const auto st = spawnTelegraphs_[i];
            spawnEnemy(st.kind, st.isElite, st.x, st.y);
            spawnTelegraphs_.erase(spawnTelegraphs_.begin() + i);
        }
    }

    for (int i = static_cast<int>(enemies_.size()) - 1; i >= 0; --i) {
        auto& e = enemies_[i];
        if (e.hp <= 0.0f) {
            enemies_.erase(enemies_.begin() + i);
            continue;
        }

        if (e.hitFlash > 0.0f) e.hitFlash -= dt;
        if (e.swingProgress > 0.0f) e.swingProgress = maxf(0.0f, e.swingProgress - dt * 5.0f);
        if (e.bladeCd > 0.0f) e.bladeCd -= dt;
        if (e.slowTimer > 0.0f) e.slowTimer -= dt;

        if (e.bleedTimer > 0.0f) {
            e.bleedTimer -= dt;
            e.hp -= e.bleedDps * dt;
            if (e.hp <= 0.0f) {
                handleEnemyDeath(e);
                enemies_.erase(enemies_.begin() + i);
                continue;
            }
        }

        float slowFactor = e.slowTimer > 0.0f ? maxf(0.45f, 0.75f - player_.mods.frostAura * 0.05f) : 1.0f;
        float dx = player_.x - e.x;
        float dy = player_.y - e.y;
        float d = maxf(1.0f, std::hypot(dx, dy));
        float dirX = dx / d;
        float dirY = dy / d;
        e.aimAngle = std::atan2(dy, dx);

        if (e.isBoss) updateBossAI(e, dt, d, dirX, dirY, slowFactor);
        else updateEnemyAI(e, dt, d, dirX, dirY, slowFactor);

        e.x = clampf(e.x + (e.vx + e.kbVx) * dt, WALL_PAD, ARENA_W - WALL_PAD);
        e.y = clampf(e.y + (e.vy + e.kbVy) * dt, WALL_PAD, ARENA_H - WALL_PAD);
        e.kbVx *= std::pow(0.002f, dt);
        e.kbVy *= std::pow(0.002f, dt);

        float spd = std::hypot(e.vx, e.vy);
        if (spd > 10.0f) e.walkCycle += dt * (spd / 160.0f);

        if (d < e.radius + player_.radius - 2.0f) {
            if (e.kind == EnemyKind::Bomber) {
                e.hp = 0.0f;
                handleEnemyDeath(e);
                enemies_.erase(enemies_.begin() + i);
                continue;
            } else {
                damagePlayer(e.damage);
            }
        }
    }

    // Enemy separation
    for (size_t i = 0; i < enemies_.size(); ++i) {
        for (size_t j = i + 1; j < enemies_.size(); ++j) {
            auto& a = enemies_[i];
            auto& b = enemies_[j];
            float dx = b.x - a.x;
            float dy = b.y - a.y;
            float minD = a.radius + b.radius;
            float dSq = dx * dx + dy * dy;
            if (dSq > 0.01f && dSq < minD * minD) {
                float d = std::sqrt(dSq);
                float push = (minD - d) * 0.35f;
                float nx = dx / d;
                float ny = dy / d;
                a.x -= nx * push;
                a.y -= ny * push;
                b.x += nx * push;
                b.y += ny * push;
            }
        }
    }

    // Projectiles
    for (int i = static_cast<int>(projectiles_.size()) - 1; i >= 0; --i) {
        auto& pr = projectiles_[i];
        pr.life -= dt;
        if (pr.life <= 0.0f) {
            projectiles_.erase(projectiles_.begin() + i);
            continue;
        }

        if (pr.fromPlayer && pr.homing > 0.0f && !enemies_.empty()) {
            const Enemy* target = nullptr;
            float bestD = 360.0f;
            for (const auto& e : enemies_) {
                if (e.hp <= 0.0f || pr.hitIds.count(e.uid)) continue;
                float d = dist2d(pr.x, pr.y, e.x, e.y);
                if (d < bestD) { bestD = d; target = &e; }
            }
            if (target) {
                float desired = std::atan2(target->y - pr.y, target->x - pr.x);
                float cur = std::atan2(pr.vy, pr.vx);
                float diff = desired - cur;
                while (diff > PI) diff -= 2.0f * PI;
                while (diff < -PI) diff += 2.0f * PI;
                float spd = std::hypot(pr.vx, pr.vy);
                float nextA = cur + clampf(diff, -pr.homing * dt, pr.homing * dt);
                pr.vx = std::cos(nextA) * spd;
                pr.vy = std::sin(nextA) * spd;
            }
        }

        pr.x += pr.vx * dt;
        pr.y += pr.vy * dt;
        if (pr.x < WALL_PAD || pr.x > ARENA_W - WALL_PAD || pr.y < WALL_PAD || pr.y > ARENA_H - WALL_PAD) {
            projectiles_.erase(projectiles_.begin() + i);
            continue;
        }

        if (pr.fromPlayer) {
            bool erased = false;
            for (auto& e : enemies_) {
                if (e.hp <= 0.0f || pr.hitIds.count(e.uid)) continue;
                if (dist2d(pr.x, pr.y, e.x, e.y) <= pr.radius + e.radius) {
                    pr.hitIds.insert(e.uid);
                    float spd = maxf(1.0f, std::hypot(pr.vx, pr.vy));
                    damageEnemy(e, pr.damage, pr.isCrit, pr.vx / spd, pr.vy / spd, 120.0f * player_.knockbackMult);

                    if (pr.bounces > 0) {
                        pr.bounces -= 1;
                        const Enemy* nextTarget = nullptr;
                        float bestD = 320.0f;
                        for (const auto& other : enemies_) {
                            if (other.hp <= 0.0f || pr.hitIds.count(other.uid)) continue;
                            float d = dist2d(pr.x, pr.y, other.x, other.y);
                            if (d < bestD) { bestD = d; nextTarget = &other; }
                        }
                        if (nextTarget) {
                            float a = std::atan2(nextTarget->y - pr.y, nextTarget->x - pr.x);
                            pr.vx = std::cos(a) * spd;
                            pr.vy = std::sin(a) * spd;
                            continue;
                        }
                    }

                    if (pr.pierce > 0) {
                        pr.pierce -= 1;
                    } else {
                        projectiles_.erase(projectiles_.begin() + i);
                        erased = true;
                        break;
                    }
                }
            }
            if (erased) continue;
        } else {
            if (dist2d(pr.x, pr.y, player_.x, player_.y) <= pr.radius + player_.radius) {
                damagePlayer(pr.damage);
                projectiles_.erase(projectiles_.begin() + i);
                continue;
            }
        }
    }

    // Pickups
    for (int i = static_cast<int>(pickups_.size()) - 1; i >= 0; --i) {
        auto& pk = pickups_[i];
        pk.life -= dt;
        if (pk.life <= 0.0f) {
            pickups_.erase(pickups_.begin() + i);
            continue;
        }
        float d = dist2d(pk.x, pk.y, player_.x, player_.y);
        if (d < player_.pickupRadius) {
            float a = std::atan2(player_.y - pk.y, player_.x - pk.x);
            pk.x += std::cos(a) * 460.0f * dt;
            pk.y += std::sin(a) * 460.0f * dt;
        }
        if (d < player_.radius + 14.0f) {
            if (pk.type == PickupType::Gold) {
                player_.gold += pk.amount;
            } else if (pk.type == PickupType::Shard) {
                runStats_.shards += pk.amount;
                wchar_t buf[32];
                std::swprintf(buf, 32, L"+%d Shard", pk.amount);
                addFloatingText(player_.x, player_.y - 28.0f, buf, {168, 117, 255, 255}, 14.0f);
            } else {
                float prev = player_.hp;
                player_.hp = minf(player_.maxHp, player_.hp + static_cast<float>(pk.amount));
                int gained = static_cast<int>(player_.hp - prev);
                if (gained > 0) {
                    wchar_t buf[32];
                    std::swprintf(buf, 32, L"+%d HP", gained);
                    addFloatingText(player_.x, player_.y - 28.0f, buf, {74, 222, 128, 255}, 14.0f);
                }
            }
            if (audio_) audio_->pick();
            pickups_.erase(pickups_.begin() + i);
        }
    }

    // FX lifetimes
    for (int i = static_cast<int>(slashes_.size()) - 1; i >= 0; --i) {
        slashes_[i].life -= dt;
        if (slashes_[i].life <= 0.0f) slashes_.erase(slashes_.begin() + i);
    }
    for (int i = static_cast<int>(particles_.size()) - 1; i >= 0; --i) {
        auto& pt = particles_[i];
        pt.life -= dt;
        pt.x += pt.vx * dt;
        pt.y += pt.vy * dt;
        pt.vx *= std::pow(0.04f, dt);
        pt.vy *= std::pow(0.04f, dt);
        if (pt.life <= 0.0f) particles_.erase(particles_.begin() + i);
    }
    for (int i = static_cast<int>(floatingTexts_.size()) - 1; i >= 0; --i) {
        floatingTexts_[i].life -= dt;
        floatingTexts_[i].y += floatingTexts_[i].vy * dt;
        if (floatingTexts_[i].life <= 0.0f) floatingTexts_.erase(floatingTexts_.begin() + i);
    }
    for (int i = static_cast<int>(lightningArcs_.size()) - 1; i >= 0; --i) {
        lightningArcs_[i].life -= dt;
        if (lightningArcs_[i].life <= 0.0f) lightningArcs_.erase(lightningArcs_.begin() + i);
    }

    // Camera follow
    float lookX = std::cos(player_.aimAngle) * 45.0f;
    float lookY = std::sin(player_.aimAngle) * 45.0f;
    camX_ += (player_.x + lookX - camX_) * minf(1.0f, dt * 8.0f);
    camY_ += (player_.y + lookY - camY_) * minf(1.0f, dt * 8.0f);

    // Wave clear
    if (!waveClearing_ && waveQueue_.empty() && spawnTelegraphs_.empty() && enemies_.empty()) {
        waveClearing_ = true;
        waveClearDelay_ = 0.45f;
        if (audio_) audio_->waveClear();
        runStats_.shards += (std::max)(1, static_cast<int>(std::round((2 + wave_ / 3) * player_.shardMult)));
    }

    if (waveClearing_) {
        waveClearDelay_ -= dt;
        if (waveClearDelay_ <= 0.0f) {
            rollDraftOptions();
            state_ = GameState::Draft;
        }
    }
}

void Game::rollDraftOptions() {
    draftOptions_.clear();
    const auto& all = getUpgrades();
    std::vector<const UpgradeDef*> pool;
    pool.reserve(all.size());
    for (const auto& u : all) pool.push_back(&u);

    auto weightOf = [&](Rarity r) -> float {
        switch (r) {
        case Rarity::Common: return maxf(25.0f, 62.0f - wave_ * 1.4f);
        case Rarity::Uncommon: return 28.0f + minf(12.0f, wave_ * 0.4f);
        case Rarity::Rare: return 12.0f + minf(20.0f, wave_ * 0.8f);
        case Rarity::Mythic: return 3.0f + minf(12.0f, wave_ * 0.45f);
        }
        return 10.0f;
    };

    for (int i = 0; i < 3 && !pool.empty(); ++i) {
        float totalW = 0.0f;
        for (const auto* u : pool) totalW += weightOf(u->rarity);
        float r = randf(0.0f, totalW);
        size_t idx = 0;
        for (size_t j = 0; j < pool.size(); ++j) {
            r -= weightOf(pool[j]->rarity);
            if (r <= 0.0f) { idx = j; break; }
        }
        draftOptions_.push_back(pool[idx]);
        pool.erase(pool.begin() + idx);
    }
}

void Game::pickDraftIndex(int idx) {
    if (idx < 0 || idx >= static_cast<int>(draftOptions_.size())) return;
    const auto* u = draftOptions_[idx];
    u->apply(player_);
    player_.upgrades[u->id] += 1;
    if (audio_) audio_->pick();
    state_ = GameState::Playing;
    startWave(wave_ + 1);
}

void Game::rerollDraft() {
    if (player_.gold < 15) return;
    player_.gold -= 15;
    if (audio_) audio_->pick();
    rollDraftOptions();
}

void Game::healInDraft() {
    if (player_.gold < 20 || player_.hp >= player_.maxHp) return;
    player_.gold -= 20;
    player_.hp = minf(player_.maxHp, player_.hp + 25.0f);
    if (audio_) audio_->pick();
}

void Game::buyMetaRank(int idx) {
    const auto& metas = getMetaUpgrades();
    if (idx < 0 || idx >= static_cast<int>(metas.size())) return;
    const auto& m = metas[idx];
    int rank = saveData_.metaRanks[m.id];
    int cost = m.baseCost + rank * m.costStep;
    if (rank < m.maxRank && saveData_.shards >= cost) {
        saveData_.shards -= cost;
        saveData_.metaRanks[m.id] = rank + 1;
        writeSave();
        if (audio_) audio_->pick();
    }
}

void Game::endRun() {
    state_ = GameState::GameOver;
    saveData_.shards += runStats_.shards;
    saveData_.totalKills += runStats_.kills;
    if (wave_ > saveData_.bestWave) saveData_.bestWave = wave_;
    writeSave();
}

void Game::onKeyDown(uint32_t vk) {
    if (vk < 256) keys_[vk] = true;

    if (state_ == GameState::Playing) {
        if (vk == VK_SHIFT) performDash();
        else if (vk == 'Q' || vk == 'E' || vk == VK_SPACE) performSpecial();
        else if (vk == 'F') autoAim_ = !autoAim_;
        else if (vk == 'M' && audio_) audio_->toggleMute();
        else if (vk == VK_ESCAPE || vk == 'P') state_ = GameState::Pause;
    } else if (state_ == GameState::Pause) {
        if (vk == VK_ESCAPE || vk == 'P') state_ = GameState::Playing;
    } else if (state_ == GameState::Draft) {
        if (vk == '1') pickDraftIndex(0);
        else if (vk == '2') pickDraftIndex(1);
        else if (vk == '3') pickDraftIndex(2);
        else if (vk == 'R') rerollDraft();
        else if (vk == 'H') healInDraft();
    } else if (state_ == GameState::Title) {
        if (vk == VK_RETURN) startRun();
    }
}

void Game::onKeyUp(uint32_t vk) {
    if (vk < 256) keys_[vk] = false;
}

void Game::onMouseMove(int x, int y) {
    mouseX_ = x;
    mouseY_ = y;
}

void Game::onMouseDown(int button, int x, int y, int /*viewW*/, int /*viewH*/) {
    mouseX_ = x;
    mouseY_ = y;

    // Check UI buttons first
    for (int i = static_cast<int>(uiButtons_.size()) - 1; i >= 0; --i) {
        const auto& btn = uiButtons_[i];
        if (btn.rect.contains(static_cast<float>(x), static_cast<float>(y))) {
            if (btn.action == "select_class") {
                const auto& classes = getClasses();
                if (btn.index >= 0 && btn.index < static_cast<int>(classes.size())) {
                    selectedClassId_ = classes[btn.index].id;
                    if (audio_) audio_->pick();
                }
            } else if (btn.action == "diff_normal") {
                nightmare_ = false;
            } else if (btn.action == "diff_nightmare") {
                nightmare_ = true;
            } else if (btn.action == "start_run") {
                startRun();
            } else if (btn.action == "open_meta") {
                state_ = GameState::MetaShop;
            } else if (btn.action == "close_meta") {
                state_ = GameState::Title;
            } else if (btn.action == "buy_meta") {
                buyMetaRank(btn.index);
            } else if (btn.action == "pick_draft") {
                pickDraftIndex(btn.index);
            } else if (btn.action == "reroll") {
                rerollDraft();
            } else if (btn.action == "heal_shop") {
                healInDraft();
            } else if (btn.action == "toggle_aim") {
                autoAim_ = !autoAim_;
            } else if (btn.action == "toggle_mute") {
                if (audio_) audio_->toggleMute();
            } else if (btn.action == "pause") {
                state_ = GameState::Pause;
            } else if (btn.action == "resume") {
                state_ = GameState::Playing;
            } else if (btn.action == "abandon") {
                endRun();
            } else if (btn.action == "to_title") {
                state_ = GameState::Title;
            } else if (btn.action == "retry") {
                startRun();
            }
            return;
        }
    }

    if (state_ == GameState::Playing) {
        if (button == 0) mouseDown_ = true;
        else if (button == 2) performDash();
    }
}

void Game::onMouseUp(int button) {
    if (button == 0) mouseDown_ = false;
}

} // namespace ink
