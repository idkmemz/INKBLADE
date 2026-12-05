#pragma once

#include "audio.hpp"
#include "types.hpp"
#include <string>
#include <vector>

namespace ink {

class Game {
public:
    Game();

    void init(AudioSystem* audio);
    void update(float dt, int viewW, int viewH);

    // Input handlers
    void onKeyDown(uint32_t vk);
    void onKeyUp(uint32_t vk);
    void onMouseMove(int x, int y);
    void onMouseDown(int button, int x, int y, int viewW, int viewH);
    void onMouseUp(int button);

    // UI button registry updated by Renderer
    void clearButtons() { uiButtons_.clear(); }
    void addButton(const UIButton& btn) { uiButtons_.push_back(btn); }

    // Accessors for Renderer
    GameState state() const { return state_; }
    float elapsed() const { return elapsed_; }
    float camX() const { return camX_; }
    float camY() const { return camY_; }
    float shake() const { return shake_; }
    const Player& player() const { return player_; }
    const std::vector<Enemy>& enemies() const { return enemies_; }
    const std::vector<Projectile>& projectiles() const { return projectiles_; }
    const std::vector<SlashFx>& slashes() const { return slashes_; }
    const std::vector<Particle>& particles() const { return particles_; }
    const std::vector<Decal>& decals() const { return decals_; }
    const std::vector<Pickup>& pickups() const { return pickups_; }
    const std::vector<FloatingText>& floatingTexts() const { return floatingTexts_; }
    const std::vector<LightningArc>& lightningArcs() const { return lightningArcs_; }
    const std::vector<SpawnTelegraph>& spawnTelegraphs() const { return spawnTelegraphs_; }
    const std::vector<ShadowClone>& shadowClones() const { return shadowClones_; }

    int wave() const { return wave_; }
    int remainingEnemies() const;
    const Enemy* activeBoss() const;
    const RunStats& runStats() const { return runStats_; }
    const SaveData& saveData() const { return saveData_; }
    const std::string& selectedClassId() const { return selectedClassId_; }
    bool isNightmare() const { return nightmare_; }
    bool isAutoAim() const { return autoAim_; }
    bool isMuted() const { return audio_ ? audio_->isMuted() : false; }
    const std::vector<const UpgradeDef*>& draftOptions() const { return draftOptions_; }
    int mouseX() const { return mouseX_; }
    int mouseY() const { return mouseY_; }

private:
    void loadSave();
    void writeSave();
    void startRun();
    void startWave(int w);
    float waveMultiplier() const;
    void spawnEnemy(EnemyKind kind, bool isElite, float forcedX, float forcedY);
    void spawnBoss(const BossDef& def, int cycle);
    void performAttack();
    void performSpecial();
    void performDash();
    void damageEnemy(Enemy& e, float rawDmg, bool isCrit, float kx, float ky, float kbForce);
    void triggerLightning(Enemy& source, float dmg, int jumps);
    void handleEnemyDeath(Enemy& e);
    void triggerExplosion(float x, float y, float radius, float dmg, bool hurtsPlayer);
    void damagePlayer(float rawDmg);
    void updateEnemyAI(Enemy& e, float dt, float d, float dirX, float dirY, float slowFactor);
    void updateBossAI(Enemy& b, float dt, float d, float dirX, float dirY, float slowFactor);
    void endRun();
    void rollDraftOptions();
    void pickDraftIndex(int idx);
    void rerollDraft();
    void healInDraft();
    void buyMetaRank(int idx);

    void addFloatingText(float x, float y, const std::wstring& text, ColorRGBA color, float size);
    void spawnParticles(float x, float y, ColorRGBA color, int count, float speed, float size);
    void addDecal(float x, float y, ColorRGBA color, float radius);
    float randf(float lo, float hi);

    AudioSystem* audio_ = nullptr;
    GameState state_ = GameState::Title;
    SaveData saveData_;
    std::string selectedClassId_ = "samurai";
    bool nightmare_ = false;
    bool autoAim_ = false;

    float elapsed_ = 0.0f;
    float hitstop_ = 0.0f;
    float shake_ = 0.0f;
    float camX_ = ARENA_W * 0.5f;
    float camY_ = ARENA_H * 0.5f;

    bool keys_[256]{};
    int mouseX_ = 0;
    int mouseY_ = 0;
    bool mouseDown_ = false;
    int viewW_ = 1280;
    int viewH_ = 720;

    Player player_;
    uint64_t nextEnemyUid_ = 1;
    std::vector<Enemy> enemies_;
    std::vector<Projectile> projectiles_;
    std::vector<SlashFx> slashes_;
    std::vector<Particle> particles_;
    std::vector<Decal> decals_;
    std::vector<Pickup> pickups_;
    std::vector<FloatingText> floatingTexts_;
    std::vector<LightningArc> lightningArcs_;
    std::vector<SpawnTelegraph> spawnTelegraphs_;
    std::vector<ShadowClone> shadowClones_;

    int wave_ = 1;
    std::vector<QueuedSpawn> waveQueue_;
    float waveSpawnTimer_ = 0.0f;
    bool waveClearing_ = false;
    float waveClearDelay_ = 0.0f;
    RunStats runStats_;

    std::vector<const UpgradeDef*> draftOptions_;
    std::vector<UIButton> uiButtons_;
};

} // namespace ink
