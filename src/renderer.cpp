#include "renderer.hpp"
#include "data.hpp"
#include "game.hpp"
#include "types.hpp"

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#ifdef _MSC_VER
#pragma comment(lib, "gdiplus.lib")
#endif

namespace ink {

namespace {

inline Gdiplus::Color toGdi(ColorRGBA c, uint8_t alphaOverride = 255) {
    uint8_t a = static_cast<uint8_t>((static_cast<int>(c.a) * alphaOverride) / 255);
    return Gdiplus::Color(a, c.r, c.g, c.b);
}

void addRoundRect(Gdiplus::GraphicsPath& path, float x, float y, float w, float h, float r) {
    float d = r * 2.0f;
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

void fillRoundRect(Gdiplus::Graphics& g, float x, float y, float w, float h, float r, const Gdiplus::Brush& br) {
    Gdiplus::GraphicsPath path;
    addRoundRect(path, x, y, w, h, r);
    g.FillPath(&br, &path);
}

void drawRoundRect(Gdiplus::Graphics& g, float x, float y, float w, float h, float r, const Gdiplus::Pen& pen) {
    Gdiplus::GraphicsPath path;
    addRoundRect(path, x, y, w, h, r);
    g.DrawPath(&pen, &path);
}

void drawText(Gdiplus::Graphics& g, const std::wstring& txt, float x, float y, float w, float h,
              float ptSize, Gdiplus::Color col, bool bold = false, Gdiplus::StringAlignment align = Gdiplus::StringAlignmentNear) {
    Gdiplus::FontFamily ff(L"Segoe UI");
    Gdiplus::Font font(&ff, ptSize, bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::SolidBrush br(col);
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(align);
    fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::RectF rect(x, y, w, h);
    g.DrawString(txt.c_str(), -1, &font, rect, &fmt, &br);
}

void drawLimb(Gdiplus::Graphics& g, float x1, float y1, float x2, float y2, float width, Gdiplus::Color col) {
    Gdiplus::Pen pen(col, width);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    g.DrawLine(&pen, x1, y1, x2, y2);
}

void drawWeapon(Gdiplus::Graphics& g, WeaponType wt, float hx, float hy, float angle, float s,
                ColorRGBA col, float swingProgress, bool isCharging) {
    auto state = g.Save();
    g.TranslateTransform(hx, hy);
    float swingOffset = swingProgress > 0.0f ? (std::sin(swingProgress * PI) * 1.35f - 0.65f) : 0.0f;
    g.RotateTransform((angle + swingOffset) * 180.0f / PI);

    Gdiplus::Color accent = toGdi(col);
    if (wt == WeaponType::Katana) {
        drawLimb(g, -4 * s, 0, 5 * s, 0, 3.0f * s, Gdiplus::Color(255, 148, 163, 184));
        drawLimb(g, 5 * s, 0, 36 * s, -4 * s, 2.6f * s, Gdiplus::Color(255, 248, 250, 252));
        drawLimb(g, 8 * s, 1 * s, 34 * s, -3 * s, 1.3f * s, accent);
    } else if (wt == WeaponType::Daggers) {
        drawLimb(g, 0, 0, 18 * s, 0, 2.4f * s, Gdiplus::Color(255, 226, 232, 240));
        drawLimb(g, 4 * s, 0, 16 * s, 0, 1.3f * s, accent);
    } else if (wt == WeaponType::Spear) {
        drawLimb(g, -10 * s, 0, 32 * s, 0, 2.4f * s, Gdiplus::Color(255, 203, 213, 225));
        Gdiplus::PointF pts[3] = {{32 * s, -4 * s}, {43 * s, 0}, {32 * s, 4 * s}};
        Gdiplus::SolidBrush br(accent);
        g.FillPolygon(&br, pts, 3);
    } else if (wt == WeaponType::Bow) {
        Gdiplus::Pen bowPen(Gdiplus::Color(255, 217, 119, 6), 2.5f * s);
        g.DrawArc(&bowPen, -10 * s, -14 * s, 28 * s, 28 * s, -80.0f, 160.0f);
        float pull = isCharging ? -6.0f * s : 0.0f;
        Gdiplus::Pen strPen(Gdiplus::Color(255, 226, 232, 240), 1.1f * s);
        g.DrawLine(&strPen, 4 * s, -13.5f * s, 4 * s + pull, 0.0f);
        g.DrawLine(&strPen, 4 * s + pull, 0.0f, 4 * s, 13.5f * s);
    } else if (wt == WeaponType::Staff) {
        drawLimb(g, -8 * s, 0, 24 * s, 0, 2.6f * s, Gdiplus::Color(255, 168, 85, 247));
        Gdiplus::SolidBrush orb(Gdiplus::Color(255, 233, 213, 255));
        g.FillEllipse(&orb, 22.5f * s, -4.5f * s, 9 * s, 9 * s);
    } else if (wt == WeaponType::Hammer) {
        drawLimb(g, -6 * s, 0, 24 * s, 0, 3.0f * s, Gdiplus::Color(255, 148, 163, 184));
        Gdiplus::SolidBrush headBr(Gdiplus::Color(255, 100, 116, 139));
        Gdiplus::Pen headPen(accent, 1.6f * s);
        g.FillRectangle(&headBr, 20 * s, -10 * s, 11 * s, 20 * s);
        g.DrawRectangle(&headPen, 20 * s, -10 * s, 11 * s, 20 * s);
    } else if (wt == WeaponType::Bomb) {
        Gdiplus::SolidBrush br(Gdiplus::Color(255, 251, 146, 60));
        g.FillEllipse(&br, 2 * s, -6 * s, 12 * s, 12 * s);
        Gdiplus::SolidBrush spark(Gdiplus::Color(255, 254, 240, 138));
        g.FillEllipse(&spark, 8.5f * s, -7.5f * s, 5 * s, 5 * s);
    }

    g.Restore(state);
}

struct StickmanDrawParams {
    float x = 0, y = 0, vx = 0, vy = 0;
    float scale = 1.0f;
    float aimAngle = 0.0f;
    float walkCycle = 0.0f;
    float swingProgress = 0.0f;
    float hp = 1.0f, maxHp = 1.0f;
    bool hitFlash = false;
    bool isPlayer = false;
    bool isElite = false;
    bool isBoss = false;
    bool isCharging = false;
    bool hasScarf = false;
    ColorRGBA color{248, 250, 252, 255};
    ColorRGBA scarfColor{255, 70, 85, 255};
    ColorRGBA eyeColor{255, 70, 85, 255};
    ColorRGBA weaponColor{255, 70, 85, 255};
    WeaponType weapon = WeaponType::Katana;
};

void drawStickman(Gdiplus::Graphics& g, const StickmanDrawParams& ent, float time) {
    float s = ent.scale;
    Gdiplus::Color bodyCol = ent.hitFlash ? Gdiplus::Color(255, 255, 255, 255) : toGdi(ent.color);
    float limbW = 3.2f * s;
    float facing = std::cos(ent.aimAngle) >= 0.0f ? 1.0f : -1.0f;

    // Ground shadow
    Gdiplus::SolidBrush shadowBr(Gdiplus::Color(92, 0, 0, 0));
    g.FillEllipse(&shadowBr, ent.x - 13 * s, ent.y + 13 * s, 26 * s, 10 * s);

    if (ent.isBoss) {
        Gdiplus::Pen aura(Gdiplus::Color(120, 255, 70, 85), 2.5f);
        g.DrawEllipse(&aura, ent.x - 24 * s, ent.y + 9 * s, 48 * s, 18 * s);
    } else if (ent.isElite) {
        Gdiplus::Pen aura(Gdiplus::Color(140, 250, 204, 21), 2.0f);
        g.DrawEllipse(&aura, ent.x - 17 * s, ent.y + 11 * s, 34 * s, 14 * s);
    }

    // Scarf
    if (ent.hasScarf) {
        float neckX = ent.x;
        float neckY = ent.y - 10 * s;
        float wave1 = std::sin(time * 9.0f + ent.x * 0.05f) * 4 * s;
        float wave2 = std::cos(time * 7.0f + ent.y * 0.05f) * 6 * s;
        Gdiplus::Pen scarfPen(ent.hitFlash ? Gdiplus::Color(255, 255, 255, 255) : toGdi(ent.scarfColor), 3.5f * s);
        scarfPen.SetStartCap(Gdiplus::LineCapRound);
        scarfPen.SetEndCap(Gdiplus::LineCapRound);
        g.DrawBezier(&scarfPen,
            neckX, neckY,
            neckX - facing * 8 * s, neckY + wave1,
            neckX - facing * 16 * s, neckY + 2 * s + wave2 * 0.6f,
            neckX - facing * 24 * s, neckY + 4 * s + wave2);
    }

    float spd = std::hypot(ent.vx, ent.vy);
    bool moving = spd > 10.0f;
    float stride = moving ? std::sin(ent.walkCycle * 10.0f) : 0.0f;
    float bounce = moving ? std::abs(std::cos(ent.walkCycle * 10.0f)) * 2.5f * s : std::sin(time * 3.5f) * 1.0f * s;

    float hipX = ent.x;
    float hipY = ent.y + 3 * s - bounce;
    float shoulderX = ent.x + facing * 2 * s;
    float shoulderY = hipY - 14 * s;
    float headX = shoulderX + facing * 1 * s;
    float headY = shoulderY - 8 * s;

    float spread = 7.0f * s;
    float footLX = hipX - stride * spread - 2 * s;
    float footLY = ent.y + 17 * s - maxf(0.0f, -stride) * 4 * s;
    float footRX = hipX + stride * spread + 2 * s;
    float footRY = ent.y + 17 * s - maxf(0.0f, stride) * 4 * s;

    float kneeLX = (hipX + footLX) * 0.5f + facing * 2 * s;
    float kneeLY = (hipY + footLY) * 0.5f - 1 * s;
    float kneeRX = (hipX + footRX) * 0.5f + facing * 2 * s;
    float kneeRY = (hipY + footRY) * 0.5f - 1 * s;

    drawLimb(g, hipX, hipY, kneeLX, kneeLY, limbW, bodyCol);
    drawLimb(g, kneeLX, kneeLY, footLX, footLY, limbW * 0.9f, bodyCol);
    drawLimb(g, hipX, hipY, kneeRX, kneeRY, limbW, bodyCol);
    drawLimb(g, kneeRX, kneeRY, footRX, footRY, limbW * 0.9f, bodyCol);

    drawLimb(g, hipX, hipY, shoulderX, shoulderY, limbW * 1.15f, bodyCol);

    float offHandX = shoulderX - facing * 7 * s + stride * 4 * s;
    float offHandY = shoulderY + 9 * s;
    drawLimb(g, shoulderX, shoulderY, offHandX, offHandY, limbW * 0.85f, bodyCol);

    float weaponHandX = shoulderX + std::cos(ent.aimAngle) * 10 * s;
    float weaponHandY = shoulderY + std::sin(ent.aimAngle) * 10 * s;
    drawLimb(g, shoulderX, shoulderY, weaponHandX, weaponHandY, limbW * 0.88f, bodyCol);

    // Head
    Gdiplus::SolidBrush headFill(ent.hitFlash ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 12, 13, 18));
    Gdiplus::Pen headPen(bodyCol, 2.6f * s);
    g.FillEllipse(&headFill, headX - 6.8f * s, headY - 6.8f * s, 13.6f * s, 13.6f * s);
    g.DrawEllipse(&headPen, headX - 6.8f * s, headY - 6.8f * s, 13.6f * s, 13.6f * s);

    // Eye
    Gdiplus::SolidBrush eyeBr(ent.hitFlash ? Gdiplus::Color(255, 255, 255, 255) : toGdi(ent.eyeColor));
    g.FillEllipse(&eyeBr, headX + facing * 2.5f * s - 1.5f * s, headY - 2.0f * s, 3.0f * s, 3.0f * s);

    // Crown / horns
    if (ent.isBoss) {
        Gdiplus::Pen crown(Gdiplus::Color(255, 251, 191, 36), 2.2f * s);
        Gdiplus::PointF pts[5] = {
            {headX - 5 * s, headY - 6 * s},
            {headX - 3 * s, headY - 12 * s},
            {headX, headY - 8 * s},
            {headX + 3 * s, headY - 12 * s},
            {headX + 5 * s, headY - 6 * s}
        };
        g.DrawLines(&crown, pts, 5);
    } else if (ent.isElite) {
        Gdiplus::Pen horn(Gdiplus::Color(255, 250, 204, 21), 1.8f * s);
        Gdiplus::PointF pts[3] = {
            {headX - 4 * s, headY - 6 * s},
            {headX, headY - 11 * s},
            {headX + 4 * s, headY - 6 * s}
        };
        g.DrawLines(&horn, pts, 3);
    }

    drawWeapon(g, ent.weapon, weaponHandX, weaponHandY, ent.aimAngle, s,
               ent.weaponColor, ent.swingProgress, ent.isCharging);

    if (!ent.isPlayer && !ent.isBoss && ent.hp < ent.maxHp) {
        float bw = 28 * s;
        float bh = 4.0f;
        float bx = ent.x - bw * 0.5f;
        float by = headY - 15 * s;
        Gdiplus::SolidBrush bg(Gdiplus::Color(190, 0, 0, 0));
        g.FillRectangle(&bg, bx - 1, by - 1, bw + 2, bh + 2);
        Gdiplus::SolidBrush hpBr(ent.isElite ? Gdiplus::Color(255, 250, 204, 21) : Gdiplus::Color(255, 255, 70, 85));
        g.FillRectangle(&hpBr, bx, by, bw * maxf(0.0f, ent.hp / ent.maxHp), bh);
    }
}

Gdiplus::Color rarityColor(Rarity r) {
    switch (r) {
    case Rarity::Common: return Gdiplus::Color(255, 154, 165, 180);
    case Rarity::Uncommon: return Gdiplus::Color(255, 74, 222, 128);
    case Rarity::Rare: return Gdiplus::Color(255, 56, 189, 248);
    case Rarity::Mythic: return Gdiplus::Color(255, 244, 114, 182);
    }
    return Gdiplus::Color(255, 200, 200, 200);
}

std::wstring rarityName(Rarity r) {
    switch (r) {
    case Rarity::Common: return L"COMMON";
    case Rarity::Uncommon: return L"UNCOMMON";
    case Rarity::Rare: return L"RARE";
    case Rarity::Mythic: return L"MYTHIC";
    }
    return L"";
}

} // namespace

void Renderer::render(HDC hdc, int width, int height, Game& game) {
    Gdiplus::Graphics g(hdc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);

    game.clearButtons();

    // Clear background
    Gdiplus::SolidBrush bgBrush(Gdiplus::Color(255, 7, 8, 12));
    g.FillRectangle(&bgBrush, 0, 0, width, height);

    if (game.state() != GameState::Title && game.state() != GameState::MetaShop) {
        auto worldState = g.Save();
        float sx = ((static_cast<float>(std::rand()) / RAND_MAX) - 0.5f) * game.shake() * 2.0f;
        float sy = ((static_cast<float>(std::rand()) / RAND_MAX) - 0.5f) * game.shake() * 2.0f;
        g.TranslateTransform(width * 0.5f - game.camX() + sx, height * 0.5f - game.camY() + sy);

        // Arena floor
        Gdiplus::SolidBrush arenaBr(Gdiplus::Color(255, 14, 16, 23));
        g.FillRectangle(&arenaBr, 0.0f, 0.0f, ARENA_W, ARENA_H);

        Gdiplus::Pen gridPen(Gdiplus::Color(12, 255, 255, 255), 1.0f);
        for (float x = 0.0f; x <= ARENA_W; x += 80.0f) g.DrawLine(&gridPen, x, 0.0f, x, ARENA_H);
        for (float y = 0.0f; y <= ARENA_H; y += 80.0f) g.DrawLine(&gridPen, 0.0f, y, ARENA_W, y);

        Gdiplus::Pen emblemPen(Gdiplus::Color(24, 255, 70, 85), 3.0f);
        g.DrawEllipse(&emblemPen, ARENA_W * 0.5f - 180.0f, ARENA_H * 0.5f - 180.0f, 360.0f, 360.0f);

        Gdiplus::Pen wallPen(Gdiplus::Color(120, 255, 70, 85), 4.0f);
        g.DrawRectangle(&wallPen, WALL_PAD - 14.0f, WALL_PAD - 14.0f,
                        ARENA_W - (WALL_PAD - 14.0f) * 2.0f, ARENA_H - (WALL_PAD - 14.0f) * 2.0f);

        // Decals
        for (const auto& d : game.decals()) {
            Gdiplus::SolidBrush br(toGdi(d.color, static_cast<uint8_t>(d.alpha * 255)));
            g.FillEllipse(&br, d.x - d.radius, d.y - d.radius * 0.55f, d.radius * 2.0f, d.radius * 1.1f);
        }

        const auto& p = game.player();

        // Frost Aura
        if (p.mods.frostAura > 0) {
            float r = 135.0f + p.mods.frostAura * 25.0f;
            Gdiplus::Pen frostPen(Gdiplus::Color(55, 56, 189, 248), 2.0f);
            g.DrawEllipse(&frostPen, p.x - r, p.y - r, r * 2.0f, r * 2.0f);
        }

        // Spawn telegraphs
        for (const auto& st : game.spawnTelegraphs()) {
            float prog = 1.0f - st.timer / st.maxTimer;
            float r = 24.0f * (1.0f - prog * 0.4f);
            Gdiplus::Pen pen(st.isElite ? Gdiplus::Color(180, 250, 204, 21) : Gdiplus::Color(170, 255, 70, 85), 2.0f);
            g.DrawEllipse(&pen, st.x - r, st.y - r, r * 2.0f, r * 2.0f);
        }

        // Enemy lunge telegraphs
        for (const auto& e : game.enemies()) {
            if (e.isCharging && e.stateTimer > 0.32f) {
                Gdiplus::Pen dashPen(Gdiplus::Color(145, 255, 70, 85), 3.0f);
                dashPen.SetDashStyle(Gdiplus::DashStyleDash);
                g.DrawLine(&dashPen, e.x, e.y, e.x + e.chargeDirX * 240.0f, e.y + e.chargeDirY * 240.0f);
            }
        }

        // Pickups
        for (const auto& pk : game.pickups()) {
            if (pk.type == PickupType::Gold) {
                Gdiplus::SolidBrush br(Gdiplus::Color(255, 245, 185, 66));
                g.FillEllipse(&br, pk.x - 5.5f, pk.y - 5.5f, 11.0f, 11.0f);
            } else if (pk.type == PickupType::Shard) {
                Gdiplus::SolidBrush br(Gdiplus::Color(255, 168, 117, 255));
                Gdiplus::PointF pts[4] = {{pk.x, pk.y - 8}, {pk.x + 6, pk.y}, {pk.x, pk.y + 8}, {pk.x - 6, pk.y}};
                g.FillPolygon(&br, pts, 4);
            } else {
                Gdiplus::SolidBrush br(Gdiplus::Color(255, 74, 222, 128));
                g.FillRectangle(&br, pk.x - 6.0f, pk.y - 2.0f, 12.0f, 4.0f);
                g.FillRectangle(&br, pk.x - 2.0f, pk.y - 6.0f, 4.0f, 12.0f);
            }
        }

        // Shadow Clones
        for (const auto& sc : game.shadowClones()) {
            StickmanDrawParams sp;
            sp.x = sc.x;
            sp.y = sc.y;
            sp.scale = 1.05f;
            sp.hasScarf = true;
            sp.color = {sc.color.r, sc.color.g, sc.color.b, 150};
            sp.scarfColor = {sc.color.r, sc.color.g, sc.color.b, 150};
            drawStickman(g, sp, game.elapsed());
        }

        // Y-sorted entities
        std::vector<StickmanDrawParams> renderList;
        renderList.reserve(game.enemies().size() + 1);

        StickmanDrawParams pp;
        pp.x = p.x; pp.y = p.y; pp.vx = p.vx; pp.vy = p.vy;
        pp.scale = p.scale; pp.aimAngle = p.aimAngle; pp.walkCycle = p.walkCycle;
        pp.swingProgress = p.swingProgress; pp.hitFlash = p.hitFlash > 0.0f;
        pp.isPlayer = true; pp.hasScarf = true;
        pp.color = {248, 250, 252, 255};
        pp.scarfColor = p.classDef.scarfColor;
        pp.eyeColor = p.classDef.color;
        pp.weaponColor = p.classDef.color;
        pp.weapon = p.classDef.weaponType;
        renderList.push_back(pp);

        for (const auto& e : game.enemies()) {
            StickmanDrawParams ep;
            ep.x = e.x; ep.y = e.y; ep.vx = e.vx; ep.vy = e.vy;
            ep.scale = e.scale; ep.aimAngle = e.aimAngle; ep.walkCycle = e.walkCycle;
            ep.swingProgress = e.swingProgress; ep.hitFlash = e.hitFlash > 0.0f;
            ep.isElite = e.isElite; ep.isBoss = e.isBoss; ep.isCharging = e.isCharging;
            ep.hasScarf = e.hasScarf; ep.scarfColor = e.scarfColor;
            ep.color = e.color; ep.eyeColor = e.color; ep.weaponColor = e.color;
            ep.weapon = e.weapon; ep.hp = e.hp; ep.maxHp = e.maxHp;
            renderList.push_back(ep);
        }

        std::sort(renderList.begin(), renderList.end(),
                  [](const StickmanDrawParams& a, const StickmanDrawParams& b) { return a.y < b.y; });

        for (const auto& ent : renderList) {
            drawStickman(g, ent, game.elapsed());
        }

        // Orbiting shurikens
        if (p.mods.orbitBlades > 0) {
            int count = p.mods.orbitBlades;
            float orbitR = 68.0f;
            for (int i = 0; i < count; ++i) {
                float a = game.elapsed() * 4.2f + (static_cast<float>(i) / count) * 2.0f * PI;
                float bx = p.x + std::cos(a) * orbitR;
                float by = p.y + std::sin(a) * orbitR;
                auto st = g.Save();
                g.TranslateTransform(bx, by);
                g.RotateTransform(game.elapsed() * 800.0f);
                Gdiplus::Pen bladePen(Gdiplus::Color(255, 56, 189, 248), 2.5f);
                g.DrawLine(&bladePen, -8.0f, 0.0f, 8.0f, 0.0f);
                g.DrawLine(&bladePen, 0.0f, -8.0f, 0.0f, 8.0f);
                g.Restore(st);
            }
        }

        // Slashes
        for (const auto& sl : game.slashes()) {
            float alpha = clampf(sl.life / sl.maxLife, 0.0f, 1.0f);
            Gdiplus::Color c = toGdi(sl.color, static_cast<uint8_t>(alpha * 255));
            if (sl.isRing) {
                float r = sl.radius * (1.0f - alpha * 0.25f);
                Gdiplus::Pen pen(c, 5.0f * alpha);
                g.DrawEllipse(&pen, sl.x - r, sl.y - r, r * 2.0f, r * 2.0f);
            } else {
                float r = sl.radius * 0.85f;
                float startDeg = (sl.angle - sl.arc * 0.5f) * 180.0f / PI;
                float sweepDeg = sl.arc * 180.0f / PI;
                Gdiplus::Pen pen(c, 10.0f * alpha);
                pen.SetStartCap(Gdiplus::LineCapRound);
                pen.SetEndCap(Gdiplus::LineCapRound);
                g.DrawArc(&pen, sl.x - r, sl.y - r, r * 2.0f, r * 2.0f, startDeg, sweepDeg);
            }
        }

        // Projectiles
        for (const auto& pr : game.projectiles()) {
            auto st = g.Save();
            g.TranslateTransform(pr.x, pr.y);
            g.RotateTransform(std::atan2(pr.vy, pr.vx) * 180.0f / PI);
            Gdiplus::Color c = toGdi(pr.color);
            if (pr.shape == ProjShape::Arrow) {
                Gdiplus::Pen pen(c, 2.6f);
                g.DrawLine(&pen, -12.0f, 0.0f, 8.0f, 0.0f);
            } else if (pr.shape == ProjShape::Crescent) {
                Gdiplus::Pen pen(c, 4.0f);
                g.DrawArc(&pen, -pr.radius, -pr.radius, pr.radius * 2.0f, pr.radius * 2.0f, -63.0f, 126.0f);
            } else {
                Gdiplus::SolidBrush br(c);
                g.FillEllipse(&br, -pr.radius, -pr.radius, pr.radius * 2.0f, pr.radius * 2.0f);
            }
            g.Restore(st);
        }

        // Lightning arcs
        for (const auto& la : game.lightningArcs()) {
            Gdiplus::Pen pen(Gdiplus::Color(255, 125, 211, 252), 2.5f);
            float mx = (la.x1 + la.x2) * 0.5f;
            float my = (la.y1 + la.y2) * 0.5f - 10.0f;
            Gdiplus::PointF pts[3] = {{la.x1, la.y1}, {mx, my}, {la.x2, la.y2}};
            g.DrawLines(&pen, pts, 3);
        }

        // Particles
        for (const auto& pt : game.particles()) {
            float a = clampf(pt.life / pt.maxLife, 0.0f, 1.0f);
            Gdiplus::SolidBrush br(toGdi(pt.color, static_cast<uint8_t>(a * 255)));
            g.FillEllipse(&br, pt.x - pt.size, pt.y - pt.size, pt.size * 2.0f, pt.size * 2.0f);
        }

        // Floating text
        for (const auto& ft : game.floatingTexts()) {
            float a = clampf(ft.life / ft.maxLife, 0.0f, 1.0f);
            Gdiplus::Color c = toGdi(ft.color, static_cast<uint8_t>(a * 255));
            drawText(g, ft.text, ft.x - 90.0f, ft.y - 16.0f, 180.0f, 32.0f,
                     ft.size * 0.78f, c, true, Gdiplus::StringAlignmentCenter);
        }

        g.Restore(worldState);
    }

    // HUD & Overlay Screens
    auto state = game.state();

    if (state == GameState::Playing || state == GameState::Draft || state == GameState::Pause) {
        const auto& p = game.player();
        const auto& stats = game.runStats();

        // Top-left HP bar
        wchar_t hpBuf[64];
        std::swprintf(hpBuf, 64, L"HP  %d / %d", static_cast<int>(std::ceil(p.hp)), static_cast<int>(p.maxHp));
        drawText(g, hpBuf, 20, 14, 240, 20, 10.5f, Gdiplus::Color(255, 242, 244, 248), true);

        Gdiplus::SolidBrush trackBr(Gdiplus::Color(180, 0, 0, 0));
        fillRoundRect(g, 20, 36, 240, 14, 7, trackBr);
        float hpPct = clampf(p.hp / p.maxHp, 0.0f, 1.0f);
        if (hpPct > 0.0f) {
            Gdiplus::SolidBrush hpBr(Gdiplus::Color(255, 255, 70, 85));
            fillRoundRect(g, 20, 36, maxf(10.0f, 240.0f * hpPct), 14, 7, hpBr);
        }
        Gdiplus::Pen trackBorder(Gdiplus::Color(50, 255, 255, 255), 1.0f);
        drawRoundRect(g, 20, 36, 240, 14, 7, trackBorder);

        // Dash dots + Gold + Shards
        Gdiplus::SolidBrush pillBr(Gdiplus::Color(200, 14, 16, 23));
        fillRoundRect(g, 20, 58, 240, 28, 8, pillBr);
        drawRoundRect(g, 20, 58, 240, 28, 8, trackBorder);
        drawText(g, L"Dash:", 28, 58, 46, 28, 9.5f, Gdiplus::Color(255, 200, 210, 225), true);
        for (int i = 0; i < p.maxDashes && i < 6; ++i) {
            Gdiplus::SolidBrush dotBr(i < p.dashCharges ? Gdiplus::Color(255, 56, 189, 248) : Gdiplus::Color(60, 255, 255, 255));
            g.FillEllipse(&dotBr, 74.0f + i * 15.0f, 67.0f, 10.0f, 10.0f);
        }

        wchar_t resBuf[64];
        std::swprintf(resBuf, 64, L"Gold: %d   Shards: %d", p.gold, stats.shards);
        drawText(g, resBuf, 20, 92, 240, 22, 9.5f, Gdiplus::Color(255, 245, 185, 66), true);

        // Center Wave Badge
        float cx = width * 0.5f;
        fillRoundRect(g, cx - 72, 16, 144, 44, 10, pillBr);
        drawRoundRect(g, cx - 72, 16, 144, 44, 10, trackBorder);
        wchar_t waveBuf[32];
        std::swprintf(waveBuf, 32, L"WAVE %d", game.wave());
        drawText(g, waveBuf, cx - 72, 16, 144, 28, 13.0f, Gdiplus::Color(255, 255, 255, 255), true, Gdiplus::StringAlignmentCenter);
        wchar_t remBuf[48];
        std::swprintf(remBuf, 48, L"Enemies: %d", game.remainingEnemies());
        drawText(g, remBuf, cx - 72, 42, 144, 16, 8.5f, Gdiplus::Color(255, 152, 162, 179), false, Gdiplus::StringAlignmentCenter);

        // Boss bar
        if (const Enemy* boss = game.activeBoss()) {
            drawText(g, boss->name, cx - 180, 66, 360, 20, 10.0f, Gdiplus::Color(255, 255, 128, 139), true, Gdiplus::StringAlignmentCenter);
            fillRoundRect(g, cx - 170, 88, 340, 12, 6, trackBr);
            float bp = clampf(boss->hp / boss->maxHp, 0.0f, 1.0f);
            if (bp > 0.0f) {
                Gdiplus::SolidBrush bossBr(Gdiplus::Color(255, 249, 115, 22));
                fillRoundRect(g, cx - 170, 88, maxf(10.0f, 340.0f * bp), 12, 6, bossBr);
            }
        }

        // Top-right HUD stats & quick buttons
        wchar_t killsBuf[48];
        std::swprintf(killsBuf, 48, L"Kills: %d  (%dx)", stats.kills, stats.combo);
        drawText(g, killsBuf, width - 350.0f, 16, 160, 28, 10.0f, Gdiplus::Color(255, 242, 244, 248), true, Gdiplus::StringAlignmentFar);

        RectF aimRect{width - 180.0f, 16, 82, 28};
        fillRoundRect(g, aimRect.x, aimRect.y, aimRect.w, aimRect.h, 8, pillBr);
        drawRoundRect(g, aimRect.x, aimRect.y, aimRect.w, aimRect.h, 8, trackBorder);
        drawText(g, game.isAutoAim() ? L"Aim: Auto" : L"Aim: Mouse", aimRect.x, aimRect.y, aimRect.w, aimRect.h,
                 8.5f, Gdiplus::Color(255, 242, 244, 248), true, Gdiplus::StringAlignmentCenter);
        game.addButton({aimRect, "toggle_aim", 0});

        RectF muteRect{width - 92.0f, 16, 36, 28};
        fillRoundRect(g, muteRect.x, muteRect.y, muteRect.w, muteRect.h, 8, pillBr);
        drawRoundRect(g, muteRect.x, muteRect.y, muteRect.w, muteRect.h, 8, trackBorder);
        drawText(g, game.isMuted() ? L"M:Off" : L"M:On", muteRect.x, muteRect.y, muteRect.w, muteRect.h,
                 8.0f, Gdiplus::Color(255, 242, 244, 248), true, Gdiplus::StringAlignmentCenter);
        game.addButton({muteRect, "toggle_mute", 0});

        RectF pauseRect{width - 50.0f, 16, 30, 28};
        fillRoundRect(g, pauseRect.x, pauseRect.y, pauseRect.w, pauseRect.h, 8, pillBr);
        drawRoundRect(g, pauseRect.x, pauseRect.y, pauseRect.w, pauseRect.h, 8, trackBorder);
        drawText(g, L"||", pauseRect.x, pauseRect.y, pauseRect.w, pauseRect.h,
                 9.5f, Gdiplus::Color(255, 242, 244, 248), true, Gdiplus::StringAlignmentCenter);
        game.addButton({pauseRect, "pause", 0});

        // Bottom-left Weapon + Special Cooldown
        fillRoundRect(g, 20, height - 64.0f, 260, 46, 10, pillBr);
        drawRoundRect(g, 20, height - 64.0f, 260, 46, 10, trackBorder);
        drawText(g, p.classDef.weaponName, 32, height - 60.0f, 236, 20, 10.5f, Gdiplus::Color(255, 255, 255, 255), true);
        wchar_t spBuf[64];
        if (p.specialCd <= 0.0f) {
            std::swprintf(spBuf, 64, L"[Q / Space] %s READY", p.classDef.specialName.c_str());
            drawText(g, spBuf, 32, height - 38.0f, 236, 16, 8.5f, Gdiplus::Color(255, 56, 189, 248), true);
        } else {
            std::swprintf(spBuf, 64, L"[Q / Space] %.1fs", p.specialCd);
            drawText(g, spBuf, 32, height - 38.0f, 236, 16, 8.5f, Gdiplus::Color(255, 148, 163, 184), false);
        }
    }

    // Modal Overlays
    if (state == GameState::Title) {
        Gdiplus::SolidBrush dim(Gdiplus::Color(210, 7, 8, 12));
        g.FillRectangle(&dim, 0, 0, width, height);

        float pw = minf(900.0f, width - 40.0f);
        float ph = minf(560.0f, height - 40.0f);
        float px = (width - pw) * 0.5f;
        float py = (height - ph) * 0.5f;

        Gdiplus::SolidBrush panelBr(Gdiplus::Color(242, 18, 20, 28));
        Gdiplus::Pen panelPen(Gdiplus::Color(35, 255, 255, 255), 1.5f);
        fillRoundRect(g, px, py, pw, ph, 16, panelBr);
        drawRoundRect(g, px, py, pw, ph, 16, panelPen);

        drawText(g, L"ENDLESS C++ ARENA ROGUELIKE", px, py + 18, pw, 18, 9.0f, Gdiplus::Color(255, 255, 70, 85), true, Gdiplus::StringAlignmentCenter);
        drawText(g, L"INKBLADE", px, py + 40, pw, 48, 30.0f, Gdiplus::Color(255, 255, 255, 255), true, Gdiplus::StringAlignmentCenter);
        drawText(g, L"Slice through infinite stickman waves, stack synergies, and survive.", px, py + 88, pw, 20, 10.0f, Gdiplus::Color(255, 152, 162, 179), false, Gdiplus::StringAlignmentCenter);

        // Meta banner
        const auto& save = game.saveData();
        wchar_t metaBuf[128];
        std::swprintf(metaBuf, 128, L"Best Wave: %d    |    Total Kills: %d    |    Ink Shards: %d", save.bestWave, save.totalKills, save.shards);
        Gdiplus::SolidBrush barBr(Gdiplus::Color(255, 26, 29, 40));
        fillRoundRect(g, px + 28, py + 120, pw - 56, 40, 10, barBr);
        drawText(g, metaBuf, px + 42, py + 120, pw - 210, 40, 10.0f, Gdiplus::Color(255, 226, 232, 240), true);

        RectF shrineBtn{px + pw - 168, py + 126, 126, 28};
        Gdiplus::SolidBrush secBr(Gdiplus::Color(255, 42, 47, 62));
        fillRoundRect(g, shrineBtn.x, shrineBtn.y, shrineBtn.w, shrineBtn.h, 8, secBr);
        drawText(g, L"Shrine Upgrades", shrineBtn.x, shrineBtn.y, shrineBtn.w, shrineBtn.h, 9.0f, Gdiplus::Color(255, 242, 244, 248), true, Gdiplus::StringAlignmentCenter);
        game.addButton({shrineBtn, "open_meta", 0});

        // Class cards
        const auto& classes = getClasses();
        float gap = 12.0f;
        float cw = (pw - 56.0f - gap * 4.0f) / 5.0f;
        float cy = py + 178.0f;
        float ch = 195.0f;
        for (int i = 0; i < static_cast<int>(classes.size()); ++i) {
            const auto& cls = classes[i];
            RectF cr{px + 28.0f + i * (cw + gap), cy, cw, ch};
            bool sel = (cls.id == game.selectedClassId());
            Gdiplus::SolidBrush cBr(sel ? Gdiplus::Color(40, 255, 70, 85) : Gdiplus::Color(15, 255, 255, 255));
            Gdiplus::Pen cPen(sel ? Gdiplus::Color(255, 255, 70, 85) : Gdiplus::Color(35, 255, 255, 255), sel ? 2.0f : 1.0f);
            fillRoundRect(g, cr.x, cr.y, cr.w, cr.h, 12, cBr);
            drawRoundRect(g, cr.x, cr.y, cr.w, cr.h, 12, cPen);

            drawText(g, cls.name, cr.x + 12, cr.y + 14, cr.w - 24, 24, 11.0f, Gdiplus::Color(255, 255, 255, 255), true);
            drawText(g, cls.weaponName, cr.x + 12, cr.y + 40, cr.w - 24, 18, 9.5f, Gdiplus::Color(255, 245, 185, 66), true);

            Gdiplus::FontFamily ff(L"Segoe UI");
            Gdiplus::Font descFont(&ff, 8.8f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
            Gdiplus::SolidBrush descBr(Gdiplus::Color(255, 152, 162, 179));
            Gdiplus::RectF dRect(cr.x + 12, cr.y + 66, cr.w - 24, cr.h - 78);
            g.DrawString(cls.desc.c_str(), -1, &descFont, dRect, nullptr, &descBr);

            game.addButton({cr, "select_class", i});
        }

        // Difficulty toggle
        RectF normBtn{px + pw * 0.5f - 155, py + 394, 145, 32};
        RectF nmBtn{px + pw * 0.5f + 10, py + 394, 165, 32};
        auto drawDiffBtn = [&](RectF r, const std::wstring& lbl, bool active, const char* act) {
            Gdiplus::SolidBrush br(active ? Gdiplus::Color(60, 255, 70, 85) : Gdiplus::Color(20, 255, 255, 255));
            Gdiplus::Pen pn(active ? Gdiplus::Color(255, 255, 70, 85) : Gdiplus::Color(40, 255, 255, 255), 1.5f);
            fillRoundRect(g, r.x, r.y, r.w, r.h, 8, br);
            drawRoundRect(g, r.x, r.y, r.w, r.h, 8, pn);
            drawText(g, lbl, r.x, r.y, r.w, r.h, 9.0f, Gdiplus::Color(255, 255, 255, 255), true, Gdiplus::StringAlignmentCenter);
            game.addButton({r, act, 0});
        };
        drawDiffBtn(normBtn, L"Endless Mode", !game.isNightmare(), "diff_normal");
        drawDiffBtn(nmBtn, L"Nightmare (1.5x)", game.isNightmare(), "diff_nightmare");

        // Start button
        RectF startBtn{px + pw * 0.5f - 130, py + 440, 260, 48};
        Gdiplus::SolidBrush priBr(Gdiplus::Color(255, 255, 70, 85));
        fillRoundRect(g, startBtn.x, startBtn.y, startBtn.w, startBtn.h, 10, priBr);
        drawText(g, L"ENTER THE ARENA", startBtn.x, startBtn.y, startBtn.w, startBtn.h, 12.0f, Gdiplus::Color(255, 255, 255, 255), true, Gdiplus::StringAlignmentCenter);
        game.addButton({startBtn, "start_run", 0});

        drawText(g, L"WASD Move  |  Mouse+Click Attack  |  Shift/Right-Click Dash  |  Q/Space Special  |  F Auto-Aim  |  Esc Pause",
                 px + 20, py + ph - 34, pw - 40, 24, 8.5f, Gdiplus::Color(255, 148, 163, 184), false, Gdiplus::StringAlignmentCenter);
    } else if (state == GameState::MetaShop) {
        Gdiplus::SolidBrush dim(Gdiplus::Color(220, 7, 8, 12));
        g.FillRectangle(&dim, 0, 0, width, height);

        float pw = minf(760.0f, width - 40.0f);
        float ph = minf(460.0f, height - 40.0f);
        float px = (width - pw) * 0.5f;
        float py = (height - ph) * 0.5f;

        Gdiplus::SolidBrush panelBr(Gdiplus::Color(245, 18, 20, 28));
        Gdiplus::Pen panelPen(Gdiplus::Color(40, 255, 255, 255), 1.5f);
        fillRoundRect(g, px, py, pw, ph, 16, panelBr);
        drawRoundRect(g, px, py, pw, ph, 16, panelPen);

        drawText(g, L"Ink Shrine (Permanent Upgrades)", px + 28, py + 22, 420, 30, 16.0f, Gdiplus::Color(255, 255, 255, 255), true);
        const auto& save = game.saveData();
        wchar_t sBuf[48];
        std::swprintf(sBuf, 48, L"Shards: %d", save.shards);
        drawText(g, sBuf, px + pw - 200, py + 24, 172, 26, 12.0f, Gdiplus::Color(255, 168, 117, 255), true, Gdiplus::StringAlignmentFar);

        const auto& metas = getMetaUpgrades();
        float cw = (pw - 56.0f - 24.0f) / 3.0f;
        for (int i = 0; i < static_cast<int>(metas.size()); ++i) {
            int col = i % 3;
            int row = i / 3;
            float rx = px + 28.0f + col * (cw + 12.0f);
            float ry = py + 74.0f + row * 145.0f;
            const auto& m = metas[i];
            int rank = 0;
            auto it = save.metaRanks.find(m.id);
            if (it != save.metaRanks.end()) rank = it->second;
            bool isMax = rank >= m.maxRank;
            int cost = m.baseCost + rank * m.costStep;

            Gdiplus::SolidBrush cBr(Gdiplus::Color(16, 255, 255, 255));
            Gdiplus::Pen cPen(Gdiplus::Color(35, 255, 255, 255), 1.0f);
            fillRoundRect(g, rx, ry, cw, 130, 12, cBr);
            drawRoundRect(g, rx, ry, cw, 130, 12, cPen);

            wchar_t rk[32];
            std::swprintf(rk, 32, L"%d / %d", rank, m.maxRank);
            drawText(g, m.name, rx + 12, ry + 12, cw - 60, 22, 10.5f, Gdiplus::Color(255, 255, 255, 255), true);
            drawText(g, rk, rx + cw - 62, ry + 12, 50, 22, 9.5f, Gdiplus::Color(255, 168, 117, 255), true, Gdiplus::StringAlignmentFar);
            drawText(g, m.desc, rx + 12, ry + 40, cw - 24, 38, 8.8f, Gdiplus::Color(255, 152, 162, 179));

            RectF buyBtn{rx + 12, ry + 86, cw - 24, 32};
            bool canBuy = !isMax && save.shards >= cost;
            Gdiplus::SolidBrush bBr(canBuy ? Gdiplus::Color(255, 50, 56, 75) : Gdiplus::Color(80, 30, 34, 46));
            fillRoundRect(g, buyBtn.x, buyBtn.y, buyBtn.w, buyBtn.h, 8, bBr);
            wchar_t bLbl[48];
            if (isMax) std::swprintf(bLbl, 48, L"MAXED");
            else std::swprintf(bLbl, 48, L"Upgrade (%d)", cost);
            drawText(g, bLbl, buyBtn.x, buyBtn.y, buyBtn.w, buyBtn.h, 9.0f,
                     canBuy ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 120, 128, 145), true, Gdiplus::StringAlignmentCenter);
            if (canBuy) game.addButton({buyBtn, "buy_meta", i});
        }

        RectF backBtn{px + pw - 148, py + ph - 54, 120, 36};
        Gdiplus::SolidBrush priBr(Gdiplus::Color(255, 255, 70, 85));
        fillRoundRect(g, backBtn.x, backBtn.y, backBtn.w, backBtn.h, 8, priBr);
        drawText(g, L"Back", backBtn.x, backBtn.y, backBtn.w, backBtn.h, 10.0f, Gdiplus::Color(255, 255, 255, 255), true, Gdiplus::StringAlignmentCenter);
        game.addButton({backBtn, "close_meta", 0});
    } else if (state == GameState::Draft) {
        Gdiplus::SolidBrush dim(Gdiplus::Color(210, 7, 8, 12));
        g.FillRectangle(&dim, 0, 0, width, height);

        float pw = minf(840.0f, width - 40.0f);
        float ph = 420.0f;
        float px = (width - pw) * 0.5f;
        float py = (height - ph) * 0.5f;

        Gdiplus::SolidBrush panelBr(Gdiplus::Color(245, 18, 20, 28));
        Gdiplus::Pen panelPen(Gdiplus::Color(40, 255, 255, 255), 1.5f);
        fillRoundRect(g, px, py, pw, ph, 16, panelBr);
        drawRoundRect(g, px, py, pw, ph, 16, panelPen);

        wchar_t clrBuf[64];
        std::swprintf(clrBuf, 64, L"WAVE %d CLEARED", game.wave());
        drawText(g, clrBuf, px, py + 20, pw, 20, 10.0f, Gdiplus::Color(255, 255, 70, 85), true, Gdiplus::StringAlignmentCenter);
        drawText(g, L"Choose Your Upgrade (or Press 1 / 2 / 3)", px, py + 44, pw, 32, 16.0f, Gdiplus::Color(255, 255, 255, 255), true, Gdiplus::StringAlignmentCenter);

        const auto& p = game.player();
        wchar_t gBuf[48];
        std::swprintf(gBuf, 48, L"Gold: %d", p.gold);
        drawText(g, gBuf, px + 36, py + 88, 150, 30, 11.0f, Gdiplus::Color(255, 245, 185, 66), true);

        RectF rerollBtn{px + pw * 0.5f - 140, py + 88, 130, 30};
        RectF healBtn{px + pw * 0.5f + 10, py + 88, 170, 30};
        bool canReroll = p.gold >= 15;
        bool canHeal = p.gold >= 20 && p.hp < p.maxHp;

        Gdiplus::SolidBrush rBr(canReroll ? Gdiplus::Color(255, 45, 52, 70) : Gdiplus::Color(80, 30, 34, 46));
        fillRoundRect(g, rerollBtn.x, rerollBtn.y, rerollBtn.w, rerollBtn.h, 8, rBr);
        drawText(g, L"[R] Reroll (15)", rerollBtn.x, rerollBtn.y, rerollBtn.w, rerollBtn.h, 9.0f,
                 canReroll ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 120, 128, 145), true, Gdiplus::StringAlignmentCenter);
        if (canReroll) game.addButton({rerollBtn, "reroll", 0});

        Gdiplus::SolidBrush hBr(canHeal ? Gdiplus::Color(255, 45, 52, 70) : Gdiplus::Color(80, 30, 34, 46));
        fillRoundRect(g, healBtn.x, healBtn.y, healBtn.w, healBtn.h, 8, hBr);
        drawText(g, L"[H] Heal +25 HP (20)", healBtn.x, healBtn.y, healBtn.w, healBtn.h, 9.0f,
                 canHeal ? Gdiplus::Color(255, 74, 222, 128) : Gdiplus::Color(255, 120, 128, 145), true, Gdiplus::StringAlignmentCenter);
        if (canHeal) game.addButton({healBtn, "heal_shop", 0});

        const auto& opts = game.draftOptions();
        float cw = (pw - 56.0f - 32.0f) / 3.0f;
        for (int i = 0; i < static_cast<int>(opts.size()); ++i) {
            const auto* u = opts[i];
            RectF cr{px + 28.0f + i * (cw + 16.0f), py + 138.0f, cw, 245.0f};
            Gdiplus::Color rc = rarityColor(u->rarity);
            Gdiplus::SolidBrush cBr(Gdiplus::Color(16, 255, 255, 255));
            Gdiplus::Pen cPen(rc, 2.0f);
            fillRoundRect(g, cr.x, cr.y, cr.w, cr.h, 14, cBr);
            drawRoundRect(g, cr.x, cr.y, cr.w, cr.h, 14, cPen);

            drawText(g, rarityName(u->rarity), cr.x + 16, cr.y + 18, cr.w - 32, 20, 9.0f, rc, true);
            drawText(g, u->name, cr.x + 16, cr.y + 46, cr.w - 32, 28, 13.0f, Gdiplus::Color(255, 255, 255, 255), true);

            Gdiplus::FontFamily ff(L"Segoe UI");
            Gdiplus::Font dFont(&ff, 10.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
            Gdiplus::SolidBrush dBr(Gdiplus::Color(255, 165, 175, 192));
            Gdiplus::RectF dr(cr.x + 16, cr.y + 88, cr.w - 32, 100);
            g.DrawString(u->desc.c_str(), -1, &dFont, dr, nullptr, &dBr);

            int stacks = 0;
            auto it = p.upgrades.find(u->id);
            if (it != p.upgrades.end()) stacks = it->second;
            wchar_t stBuf[32];
            if (stacks > 0) std::swprintf(stBuf, 32, L"[%d] Owned: x%d", i + 1, stacks);
            else std::swprintf(stBuf, 32, L"[%d] New", i + 1);
            drawText(g, stBuf, cr.x + 16, cr.y + cr.h - 36, cr.w - 32, 22, 9.5f, Gdiplus::Color(255, 245, 185, 66), true);

            game.addButton({cr, "pick_draft", i});
        }
    } else if (state == GameState::Pause) {
        Gdiplus::SolidBrush dim(Gdiplus::Color(210, 7, 8, 12));
        g.FillRectangle(&dim, 0, 0, width, height);

        float pw = 540.0f, ph = 380.0f;
        float px = (width - pw) * 0.5f, py = (height - ph) * 0.5f;
        Gdiplus::SolidBrush panelBr(Gdiplus::Color(245, 18, 20, 28));
        Gdiplus::Pen panelPen(Gdiplus::Color(40, 255, 255, 255), 1.5f);
        fillRoundRect(g, px, py, pw, ph, 16, panelBr);
        drawRoundRect(g, px, py, pw, ph, 16, panelPen);

        drawText(g, L"PAUSED", px + 28, py + 24, pw - 56, 32, 18.0f, Gdiplus::Color(255, 255, 255, 255), true);

        const auto& p = game.player();
        wchar_t sBuf[256];
        std::swprintf(sBuf, 256,
                      L"Class: %s    |    Wave: %d\nDamage: %d    |    Attack Rate: %.2f/s\nCrit: %d%%    |    Speed: %d    |    Armor: %d%%",
                      p.classDef.name.c_str(), game.wave(),
                      static_cast<int>(p.baseDamage * p.damageMult),
                      p.baseAttackRate * p.attackRateMult,
                      static_cast<int>(p.critChance * 100),
                      static_cast<int>(p.baseSpeed * p.speedMult),
                      static_cast<int>(p.damageReduction * 100));
        Gdiplus::FontFamily ff(L"Segoe UI");
        Gdiplus::Font sFont(&ff, 10.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
        Gdiplus::SolidBrush sBr(Gdiplus::Color(255, 210, 220, 235));
        Gdiplus::RectF sr(px + 28, py + 72, pw - 56, 90);
        g.DrawString(sBuf, -1, &sFont, sr, nullptr, &sBr);

        wchar_t upgBuf[32];
        std::swprintf(upgBuf, 32, L"Upgrades Collected: %d types", static_cast<int>(p.upgrades.size()));
        drawText(g, upgBuf, px + 28, py + 170, pw - 56, 24, 10.0f, Gdiplus::Color(255, 245, 185, 66), true);

        RectF abandonBtn{px + 28, py + ph - 62, 140, 38};
        RectF resumeBtn{px + pw - 168, py + ph - 62, 140, 38};
        Gdiplus::SolidBrush dngBr(Gdiplus::Color(180, 150, 25, 50));
        Gdiplus::SolidBrush priBr(Gdiplus::Color(255, 255, 70, 85));
        fillRoundRect(g, abandonBtn.x, abandonBtn.y, abandonBtn.w, abandonBtn.h, 8, dngBr);
        fillRoundRect(g, resumeBtn.x, resumeBtn.y, resumeBtn.w, resumeBtn.h, 8, priBr);
        drawText(g, L"Abandon Run", abandonBtn.x, abandonBtn.y, abandonBtn.w, abandonBtn.h, 10.0f, Gdiplus::Color(255, 253, 164, 175), true, Gdiplus::StringAlignmentCenter);
        drawText(g, L"Resume", resumeBtn.x, resumeBtn.y, resumeBtn.w, resumeBtn.h, 10.0f, Gdiplus::Color(255, 255, 255, 255), true, Gdiplus::StringAlignmentCenter);
        game.addButton({abandonBtn, "abandon", 0});
        game.addButton({resumeBtn, "resume", 0});
    } else if (state == GameState::GameOver) {
        Gdiplus::SolidBrush dim(Gdiplus::Color(220, 7, 8, 12));
        g.FillRectangle(&dim, 0, 0, width, height);

        float pw = 520.0f, ph = 340.0f;
        float px = (width - pw) * 0.5f, py = (height - ph) * 0.5f;
        Gdiplus::SolidBrush panelBr(Gdiplus::Color(245, 18, 20, 28));
        Gdiplus::Pen panelPen(Gdiplus::Color(40, 255, 255, 255), 1.5f);
        fillRoundRect(g, px, py, pw, ph, 16, panelBr);
        drawRoundRect(g, px, py, pw, ph, 16, panelPen);

        drawText(g, L"FALLEN IN BATTLE", px + 28, py + 22, pw - 56, 20, 9.5f, Gdiplus::Color(255, 251, 113, 133), true);
        drawText(g, L"Run Complete", px + 28, py + 44, pw - 56, 34, 20.0f, Gdiplus::Color(255, 255, 255, 255), true);

        const auto& st = game.runStats();
        wchar_t sumBuf[256];
        std::swprintf(sumBuf, 256,
                      L"Wave Reached: %d\nEnemies Slain: %d\nTotal Damage: %lld\nInk Shards Earned: +%d",
                      game.wave(), st.kills, st.damageDealt, st.shards);
        Gdiplus::FontFamily ff(L"Segoe UI");
        Gdiplus::Font sFont(&ff, 11.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
        Gdiplus::SolidBrush sBr(Gdiplus::Color(255, 226, 232, 240));
        Gdiplus::RectF sr(px + 28, py + 96, pw - 56, 140);
        g.DrawString(sumBuf, -1, &sFont, sr, nullptr, &sBr);

        RectF menuBtn{px + 28, py + ph - 62, 150, 38};
        RectF retryBtn{px + pw - 178, py + ph - 62, 150, 38};
        Gdiplus::SolidBrush secBr(Gdiplus::Color(255, 45, 52, 70));
        Gdiplus::SolidBrush priBr(Gdiplus::Color(255, 255, 70, 85));
        fillRoundRect(g, menuBtn.x, menuBtn.y, menuBtn.w, menuBtn.h, 8, secBr);
        fillRoundRect(g, retryBtn.x, retryBtn.y, retryBtn.w, retryBtn.h, 8, priBr);
        drawText(g, L"Main Menu", menuBtn.x, menuBtn.y, menuBtn.w, menuBtn.h, 10.0f, Gdiplus::Color(255, 255, 255, 255), true, Gdiplus::StringAlignmentCenter);
        drawText(g, L"Run Again", retryBtn.x, retryBtn.y, retryBtn.w, retryBtn.h, 10.0f, Gdiplus::Color(255, 255, 255, 255), true, Gdiplus::StringAlignmentCenter);
        game.addButton({menuBtn, "to_title", 0});
        game.addButton({retryBtn, "retry", 0});
    }
}

} // namespace ink
