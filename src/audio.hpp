#pragma once

namespace ink {

class AudioSystem {
public:
    AudioSystem();
    ~AudioSystem();

    void init();
    void shutdown();

    bool isMuted() const { return muted_; }
    void toggleMute() { muted_ = !muted_; }

    void slash();
    void shoot();
    void magic();
    void hit(bool isCrit);
    void kill();
    void dash();
    void hurt();
    void explosion();
    void waveClear();
    void pick();
    void bossWarn();

private:
    enum class SfxId {
        Slash, Shoot, Magic, Hit, Crit, Kill, Dash, Hurt, Explosion, WaveClear, Pick, BossWarn, Count
    };

    void play(SfxId id);
    bool muted_ = false;
    bool initialized_ = false;
};

} // namespace ink
