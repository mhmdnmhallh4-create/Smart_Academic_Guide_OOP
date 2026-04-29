#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <random>
#include <functional>
#include <sstream>
#include <cctype>
#include <fstream>
#include <ctime>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
void openURL(const std::string& url) { ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
#elif __APPLE__
#include <cstdlib>
void openURL(const std::string& url) { std::system(("open \"" + url + "\"").c_str()); }
#else
#include <cstdlib>
void openURL(const std::string& url) { std::system(("xdg-open \"" + url + "\"").c_str()); }
#endif

// =============================================================================
//  SMART ACADEMIC GUIDE v4.2
//  Changes from v4.1:
//   - Login is ALWAYS shown at startup (never skipped)
//   - "Switch User" button in main screen returns to login
//   - Progress is saved/loaded per student ID
// =============================================================================

// ── Color Palette ─────────────────────────────────────────────────────────────
const sf::Color C_PRIMARY(0, 185, 255);
const sf::Color C_ACCENT(57, 255, 20);
const sf::Color C_GOLD(255, 210, 0);
const sf::Color C_DANGER(255, 55, 90);
const sf::Color C_BG(10, 14, 22);
const sf::Color C_PANEL(16, 22, 34, 245);
const sf::Color C_PANEL2(20, 28, 44, 245);
const sf::Color C_BORDER(0, 185, 255, 70);
const sf::Color C_TEXT_DIM(140, 165, 195);
const sf::Color C_LOCKED(28, 38, 55);
const sf::Color C_LOCKED_BD(55, 75, 105);
const sf::Color C_DONE(0, 160, 100);
const sf::Color C_DONE_BD(0, 230, 130);
const sf::Color C_WATCH(255, 145, 0);
const sf::Color C_WATCH_BD(255, 200, 50);
const sf::Color C_VIOLET(180, 100, 255);
const sf::Color C_BOSS(220, 50, 50);

const sf::Color BRANCH_COLORS[5] = {
    sf::Color(0,185,255), sf::Color(57,255,20),
    sf::Color(255,210,0), sf::Color(255,60,180), sf::Color(180,100,255)
};

// =============================================================================
// Data Structures
// =============================================================================
struct QuestionVariant {
    std::string txt;
    std::string opts[4];
    int correct;
    std::string hint;
};

struct ShuffledQuestion {
    std::string txt;
    std::string displayOpts[4];
    int correctDisplayIdx;
    std::string hint;
};

struct Achievement {
    std::string title, desc, icon;
    bool unlocked = false;
    sf::Color color;
};

struct RoadmapStep {
    std::string title, description, link, ytLink;
    std::vector<QuestionVariant> questionPool;
    bool completed = false, quizPassed = false, linkWatched = false;
    float treeX = 0.f, treeY = 0.f, animPhase = 0.f;
    int correctAnswers = 0, questionsAsked = 0;
};

struct Track {
    std::string title, desc, icon;
    std::vector<RoadmapStep> steps;
    int cost; bool locked;
    bool bossUnlocked = false;
};

struct LeaderEntry {
    std::string name;
    int xp;
    int streak;
};

struct Particle {
    sf::Vector2f pos, vel;
    float size, phase; int colorIdx;
    void update(float) {
        phase += 0.024f; pos += vel;
        if (pos.x < 0 || pos.x > 1280) vel.x *= -1;
        if (pos.y < 0 || pos.y > 820)  vel.y *= -1;
    }
};

struct GlowOrb {
    sf::Vector2f pos, vel;
    float radius, phase, speed;
    sf::Color color;
    void update(float dt) {
        phase += speed * dt;
        pos += vel * dt;
        if (pos.x < -200 || pos.x > 1480) vel.x *= -1;
        if (pos.y < -200 || pos.y > 1020) vel.y *= -1;
    }
};

struct Confetti {
    sf::Vector2f pos, vel;
    float rot, rotSpeed, size, life, maxLife;
    sf::Color color;
    bool alive()const { return life > 0; }
    void update(float dt) { pos += vel * dt; vel.y += 300 * dt; rot += rotSpeed * dt; life -= dt; }
};

struct FloatText {
    sf::Vector2f pos;
    std::string txt;
    float life, maxLife;
    sf::Color color;
    bool alive()const { return life > 0; }
    void update(float dt) { pos.y -= 70 * dt; life -= dt; }
};

// =============================================================================
// Random
// =============================================================================
std::mt19937 rng(std::random_device{}());
int randInt(int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); }
float randF(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng); }

int pickQuestion(const std::vector<QuestionVariant>& pool, int lastIdx) {
    if ((int)pool.size() == 1) return 0;
    int idx; do { idx = randInt(0, (int)pool.size() - 1); } while (idx == lastIdx);
    return idx;
}

ShuffledQuestion shuffleQuestion(const QuestionVariant& q) {
    ShuffledQuestion sq; sq.txt = q.txt; sq.hint = q.hint;
    int perm[4] = { 0,1,2,3 };
    for (int i = 3; i > 0; i--) { int j = randInt(0, i); std::swap(perm[i], perm[j]); }
    for (int i = 0; i < 4; i++) {
        sq.displayOpts[i] = q.opts[perm[i]];
        if (perm[i] == q.correct) sq.correctDisplayIdx = i;
    }
    return sq;
}

// =============================================================================
// Drawing Helpers
// =============================================================================
void drawThickLine(sf::RenderWindow& win, sf::Vector2f a, sf::Vector2f b, sf::Color color, float thickness, float glowRadius = 0) {
    sf::Vector2f dir = b - a;
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len < 1) return;
    sf::Vector2f norm(-dir.y / len, dir.x / len);
    if (glowRadius > 0) {
        sf::ConvexShape glow(4); float hw = thickness * glowRadius;
        glow.setPoint(0, a + norm * hw); glow.setPoint(1, b + norm * hw);
        glow.setPoint(2, b - norm * hw); glow.setPoint(3, a - norm * hw);
        glow.setFillColor(sf::Color(color.r, color.g, color.b, 25)); win.draw(glow);
    }
    sf::ConvexShape line(4); float hw = thickness / 2;
    line.setPoint(0, a + norm * hw); line.setPoint(1, b + norm * hw);
    line.setPoint(2, b - norm * hw); line.setPoint(3, a - norm * hw);
    line.setFillColor(color); win.draw(line);
}

void drawBezierBranch(sf::RenderWindow& win, sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f p2, sf::Vector2f p3, sf::Color color, float thickness, int segments = 20) {
    std::vector<sf::Vector2f> pts;
    for (int i = 0; i <= segments; i++) {
        float t = (float)i / segments, u = 1 - t;
        pts.push_back(u * u * u * p0 + 3 * u * u * t * p1 + 3 * u * t * t * p2 + t * t * t * p3);
    }
    for (int i = 0; i < (int)pts.size() - 1; i++) {
        float ar = 0.5f + 0.5f * ((float)i / segments);
        sf::Color c(color.r, color.g, color.b, (uint8_t)(180 * ar));
        drawThickLine(win, pts[i], pts[i + 1], c, thickness, 3);
    }
}

void drawFancyRect(sf::RenderWindow& win, sf::Vector2f pos, sf::Vector2f sz, sf::Color fill, sf::Color border, float thickness = 1.5f) {
    sf::RectangleShape r(sz); r.setPosition(pos);
    r.setFillColor(fill); r.setOutlineThickness(thickness); r.setOutlineColor(border);
    win.draw(r);
}

void drawButton(sf::RenderWindow& win, sf::Font& font, sf::Vector2f pos, sf::Vector2f sz, const std::string& txt, sf::Color fillColor, bool hovered = false) {
    sf::Color af(fillColor.r, fillColor.g, fillColor.b, hovered ? 255 : 210);
    if (hovered) {
        for (int g = 3; g >= 1; g--) {
            float sp = (float)g * 4;
            sf::RectangleShape halo({ sz.x + sp * 2, sz.y + sp * 2 });
            halo.setPosition({ pos.x - sp, pos.y - sp });
            halo.setFillColor(sf::Color::Transparent);
            halo.setOutlineThickness(sp * 0.5f);
            halo.setOutlineColor(sf::Color(fillColor.r, fillColor.g, fillColor.b, (uint8_t)(30 * (4 - g))));
            win.draw(halo);
        }
    }
    sf::RectangleShape r(sz); r.setPosition(pos);
    r.setFillColor(af); r.setOutlineThickness(hovered ? 2.5f : 1.5f);
    r.setOutlineColor(sf::Color(255, 255, 255, hovered ? 160 : 70)); win.draw(r);
    sf::RectangleShape shine({ sz.x, sz.y * 0.35f }); shine.setPosition(pos);
    shine.setFillColor(sf::Color(255, 255, 255, hovered ? 25 : 12)); win.draw(shine);
    sf::Text t(font, txt, 15);
    auto tb = t.getLocalBounds();
    t.setOrigin({ tb.size.x / 2, tb.size.y / 2 });
    t.setPosition({ pos.x + sz.x / 2, pos.y + sz.y / 2 - 3 });
    t.setFillColor(sf::Color::White); win.draw(t);
}

void drawInputField(sf::RenderWindow& win, sf::Font& font, sf::Vector2f pos, const std::string& label, const std::string& val, bool active, bool err, bool isPassword = false) {
    if (active) {
        for (int g = 3; g >= 1; g--) {
            float sp = (float)g * 5;
            sf::RectangleShape glo({ 560 + sp * 2, 75 + sp * 2 });
            glo.setOrigin({ 280 + sp, 37.5f + sp }); glo.setPosition(pos);
            glo.setFillColor(sf::Color::Transparent);
            glo.setOutlineThickness(sp * 0.4f);
            glo.setOutlineColor(sf::Color(0, 185, 255, (uint8_t)(18 * (4 - g)))); win.draw(glo);
        }
    }
    sf::RectangleShape box({ 550, 65 }); box.setOrigin({ 275, 32.5f }); box.setPosition(pos);
    box.setFillColor(C_PANEL); box.setOutlineThickness(active ? 2.5f : 1);
    box.setOutlineColor(err ? C_DANGER : (active ? C_PRIMARY : C_BORDER)); win.draw(box);
    sf::Text l(font, label, 13); l.setPosition({ pos.x - 275, pos.y - 58 });
    l.setFillColor(err ? C_DANGER : (active ? C_PRIMARY : C_TEXT_DIM)); win.draw(l);
    bool showCursor = active && (static_cast<int>(clock() / 450) % 2 == 0);
    sf::Text v(font, val + (showCursor ? "|" : " "), 22); v.setOrigin({ 0, 15 });
    v.setPosition({ pos.x - 260, pos.y }); v.setFillColor(sf::Color::White); win.draw(v);
}

void drawXPBar(sf::RenderWindow& win, sf::Font& font, int xp, int maxXP, float animTime) {
    const float bx = 530, by = 28, bw = 420, bh = 26;
    sf::RectangleShape bg({ bw, bh }); bg.setPosition({ bx, by });
    bg.setFillColor(sf::Color(15, 22, 38));
    bg.setOutlineThickness(1.5f); bg.setOutlineColor(sf::Color(0, 185, 255, 60)); win.draw(bg);
    float pct = std::min(1.f, (float)xp / maxXP);
    float fw = pct * bw;
    if (fw > 2) {
        float sh = 0.5f + 0.5f * std::sin(animTime * 3);
        sf::RectangleShape fill({ fw, bh }); fill.setPosition({ bx, by });
        fill.setFillColor(sf::Color((uint8_t)(220 + sh * 35), (uint8_t)(170 + sh * 40), (uint8_t)(sh * 60)));
        win.draw(fill);
        sf::RectangleShape edge({ 3, bh }); edge.setPosition({ bx + fw - 2, by });
        edge.setFillColor(sf::Color(255, 230, 80, (uint8_t)(180 + 75 * sh))); win.draw(edge);
    }
    sf::Text xt(font, "XP  " + std::to_string(xp) + " / " + std::to_string(maxXP), 14);
    xt.setPosition({ bx + bw + 12, by + 5 }); xt.setFillColor(C_GOLD); win.draw(xt);
}

void drawProgressRing(sf::RenderWindow& win, sf::Vector2f center, float radius, float pct, sf::Color color, float animTime) {
    int segments = 60;
    float filled = (float)(int)(pct * segments);
    for (int i = 0; i < segments; i++) {
        float a1 = ((float)i / segments) * 6.2832f - 1.5708f;
        float a2 = ((float)(i + 1) / segments) * 6.2832f - 1.5708f;
        sf::Vector2f p1 = { center.x + std::cos(a1) * radius, center.y + std::sin(a1) * radius };
        sf::Vector2f p2 = { center.x + std::cos(a2) * radius, center.y + std::sin(a2) * radius };
        sf::Color c = (i < (int)filled) ? color : sf::Color(40, 50, 70);
        if (i == (int)filled - 1) {
            float pulse = 0.8f + 0.2f * std::sin(animTime * 6);
            c = sf::Color((uint8_t)(color.r * pulse), (uint8_t)(color.g * pulse), (uint8_t)(color.b * pulse));
        }
        drawThickLine(win, p1, p2, c, 6, 2);
    }
}

void drawLoginBackground(sf::RenderWindow& win, sf::Font& font,
    std::vector<GlowOrb>& orbs,
    std::vector<Particle>& loginParticles,
    float animTime)
{
    {
        int vLines = 18, hLines = 10;
        float horizon = 380.f;
        float vanishX = 640.f;
        float gridW = 1600.f;
        float gridBottom = 900.f;

        for (int i = 0; i <= vLines; i++) {
            float t = (float)i / vLines;
            float bx = -gridW / 2.f + t * gridW + 640.f - gridW / 2.f;
            float alpha = 18.f + 22.f * std::sin(animTime * 0.8f + t * 3.14f);
            sf::Color gc(0, 120, 200, (uint8_t)alpha);
            drawThickLine(win, { vanishX, horizon }, { bx, gridBottom }, gc, 1.f);
        }
        for (int i = 1; i <= hLines; i++) {
            float t = (float)i / hLines;
            float y = horizon + (gridBottom - horizon) * (t * t);
            float xspan = 200.f + (gridW / 2.f) * t;
            float alpha = 10.f + 25.f * t;
            sf::Color gc(0, 100, 180, (uint8_t)alpha);
            drawThickLine(win, { vanishX - xspan, y }, { vanishX + xspan, y }, gc, 1.f);
        }
    }

    for (auto& orb : orbs) {
        float pulse = 0.55f + 0.45f * std::sin(orb.phase);
        float r = orb.radius * pulse;
        for (int layer = 5; layer >= 1; layer--) {
            float lr = r * (float)layer / 3.5f;
            uint8_t alpha = (uint8_t)(12.f * (6 - layer) * pulse);
            sf::CircleShape circle(lr);
            circle.setOrigin({ lr, lr });
            circle.setPosition(orb.pos);
            circle.setFillColor(sf::Color(orb.color.r, orb.color.g, orb.color.b, alpha));
            win.draw(circle);
        }
        float coreR = r * 0.12f;
        sf::CircleShape core(coreR);
        core.setOrigin({ coreR, coreR });
        core.setPosition(orb.pos);
        core.setFillColor(sf::Color(orb.color.r, orb.color.g, orb.color.b, (uint8_t)(80 * pulse)));
        win.draw(core);
    }

    const sf::Color pCols[3] = { C_PRIMARY, C_ACCENT, C_GOLD };
    for (auto& p : loginParticles) {
        float alpha = 60.f + 80.f * std::sin(p.phase);
        sf::CircleShape cs(p.size);
        sf::Color pc = pCols[p.colorIdx];
        cs.setFillColor(sf::Color(pc.r, pc.g, pc.b, (uint8_t)alpha));
        cs.setPosition(p.pos);
        win.draw(cs);
    }

    {
        struct HexPos { float x, y, size, speed, phase; sf::Color col; };
        static std::vector<HexPos> hexes;
        if (hexes.empty()) {
            for (int i = 0; i < 12; i++) {
                HexPos h;
                h.x = randF(50, 1230);
                h.y = randF(50, 770);
                h.size = randF(18, 55);
                h.speed = randF(0.3f, 1.2f);
                h.phase = randF(0, 6.28f);
                const sf::Color hcols[4] = { C_PRIMARY, C_ACCENT, C_VIOLET, C_GOLD };
                h.col = hcols[randInt(0, 3)];
                hexes.push_back(h);
            }
        }
        for (auto& h : hexes) {
            float alpha = 20.f + 30.f * std::sin(animTime * h.speed + h.phase);
            float rotate = animTime * h.speed * 25.f;
            sf::ConvexShape hex(6);
            for (int v = 0; v < 6; v++) {
                float angle = (float)v / 6.f * 6.2832f + rotate * 3.14159f / 180.f;
                hex.setPoint(v, { h.x + std::cos(angle) * h.size, h.y + std::sin(angle) * h.size });
            }
            hex.setFillColor(sf::Color::Transparent);
            hex.setOutlineThickness(1.f);
            hex.setOutlineColor(sf::Color(h.col.r, h.col.g, h.col.b, (uint8_t)alpha));
            win.draw(hex);
        }
    }
}

void drawLoginStepBar(sf::RenderWindow& win, sf::Font& font, int currentStep, float animTime) {
    const char* labels[4] = { "NAME", "ID", "YEAR", "UNIVERSITY" };
    float startX = 305.f, y = 630.f;
    float stepW = 160.f;

    for (int i = 0; i < 4; i++) {
        float cx = startX + i * stepW;

        if (i < 3) {
            sf::Color lc = (i < currentStep) ? C_ACCENT : sf::Color(40, 55, 80);
            drawThickLine(win, { cx + 22, y + 14 }, { cx + stepW - 22, y + 14 }, lc, 2.f);
        }

        bool done = (i < currentStep);
        bool active = (i == currentStep);
        float radius = active ? 18.f : 14.f;
        float pulse = active ? (0.85f + 0.15f * std::sin(animTime * 4.f)) : 1.f;

        if (active) {
            for (int g = 3; g >= 1; g--) {
                sf::CircleShape glow(radius + g * 5.f);
                glow.setOrigin({ radius + g * 5.f, radius + g * 5.f });
                glow.setPosition({ cx, y + 14 - radius });
                glow.setFillColor(sf::Color(C_PRIMARY.r, C_PRIMARY.g, C_PRIMARY.b, (uint8_t)(20 * (4 - g) * pulse)));
                win.draw(glow);
            }
        }

        sf::CircleShape circle(radius * pulse);
        circle.setOrigin({ radius * pulse, radius * pulse });
        circle.setPosition({ cx, y + 14 - radius });
        circle.setFillColor(done ? C_ACCENT : (active ? C_PRIMARY : sf::Color(20, 30, 50)));
        circle.setOutlineThickness(active ? 2.5f : 1.5f);
        circle.setOutlineColor(done ? C_ACCENT : (active ? C_PRIMARY : sf::Color(50, 70, 100)));
        win.draw(circle);

        sf::Text icon(font, done ? "v" : std::to_string(i + 1), active ? 14 : 11);
        auto ib = icon.getLocalBounds();
        icon.setOrigin({ ib.size.x / 2, ib.size.y / 2 });
        icon.setPosition({ cx, y + 12 - radius });
        icon.setFillColor(sf::Color::White);
        win.draw(icon);

        sf::Text lbl(font, labels[i], 11);
        auto lb = lbl.getLocalBounds();
        lbl.setOrigin({ lb.size.x / 2, lb.size.y / 2 });
        lbl.setPosition({ cx, y + 38 });
        lbl.setFillColor(active ? C_PRIMARY : (done ? C_ACCENT : C_TEXT_DIM));
        win.draw(lbl);
    }
}

// =============================================================================
// Tree Layout
// =============================================================================
void computeTreeLayout(std::vector<RoadmapStep>& steps, float panelX, float panelW) {
    int n = (int)steps.size(); if (!n) return;
    float spacing = std::min(120.f, 580.f / std::max(1, n));
    float centerY = 450;
    for (int i = 0; i < n; i++) {
        int col = i % 2;
        float colFraction = (n == 1) ? 0.5f : (col == 0 ? 0.35f : 0.72f);
        steps[i].treeX = panelX + colFraction * panelW;
        float totalH = spacing * (n - 1);
        steps[i].treeY = (centerY - totalH / 2) + i * spacing;
        steps[i].animPhase = randF(0, 6.28f);
    }
}

bool isLettersOnly(const std::string& s) {
    for (char c : s) if (!std::isalpha((unsigned char)c) && c != ' ') return false;
    return true;
}

bool isDigitsOnly(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s) if (!std::isdigit((unsigned char)c)) return false;
    return true;
}

// =============================================================================
// Achievements
// =============================================================================
std::vector<Achievement> buildAchievements() {
    std::vector<Achievement> a;
    a.push_back({ "First Step",   "Complete your first quiz",         "STAR",  false, C_GOLD });
    a.push_back({ "Track Master", "Complete all steps in any track",  "CROWN", false, sf::Color(255,100,50) });
    a.push_back({ "XP Hunter",    "Earn 300+ XP",                     "BOLT",  false, C_PRIMARY });
    a.push_back({ "Scholar",      "Complete 5 steps total",           "BOOK",  false, C_ACCENT });
    a.push_back({ "Dedicated",    "Complete 10 steps total",          "FIRE",  false, sf::Color(255,80,20) });
    a.push_back({ "Multitasker",  "Unlock 3 different tracks",        "KEY",   false, C_VIOLET });
    a.push_back({ "XP Legend",    "Earn 600+ XP",                     "GEM",   false, sf::Color(180,0,255) });
    a.push_back({ "Completionist","Complete 15 steps total",          "MEDAL", false, C_GOLD });
    a.push_back({ "Streak Master","Achieve 7-day streak",             "FLAME", false, sf::Color(255,120,0) });
    a.push_back({ "Boss Slayer",  "Pass a Boss Quiz",                 "SKULL", false, C_BOSS });
    return a;
}

void checkAchievements(std::vector<Achievement>& ach, const std::vector<Track>& tracks, int xp, int streak) {
    int totalDone = 0, tracksUnlocked = 0, tracksCompleted = 0;
    for (auto& tr : tracks) {
        if (!tr.locked) tracksUnlocked++;
        int done = 0;
        for (auto& st : tr.steps) if (st.completed) { done++; totalDone++; }
        if (done == (int)tr.steps.size() && !tr.steps.empty()) tracksCompleted++;
    }
    if (totalDone >= 1)       ach[0].unlocked = true;
    if (tracksCompleted >= 1) ach[1].unlocked = true;
    if (xp >= 300)            ach[2].unlocked = true;
    if (totalDone >= 5)       ach[3].unlocked = true;
    if (totalDone >= 10)      ach[4].unlocked = true;
    if (tracksUnlocked >= 3)  ach[5].unlocked = true;
    if (xp >= 600)            ach[6].unlocked = true;
    if (totalDone >= 15)      ach[7].unlocked = true;
    if (streak >= 7)          ach[8].unlocked = true;
}

// =============================================================================
// Save / Load  — saved per student ID: save_<ID>.txt
// =============================================================================
std::string getSaveFileName(const std::string& id) {
    return "save_" + id + ".txt";
}

void saveProgress(const std::string& name, const std::string& id,
    const std::string& univ, const std::string& year,
    int xp, int streak, const std::vector<Track>& tracks)
{
    std::ofstream f(getSaveFileName(id));
    if (!f) return;
    f << name << "\n" << id << "\n" << univ << "\n" << year << "\n" << xp << "\n" << streak << "\n";
    f << tracks.size() << "\n";
    for (auto& tr : tracks) {
        f << tr.locked << " " << tr.bossUnlocked << "\n";
        f << tr.steps.size() << "\n";
        for (auto& st : tr.steps)
            f << st.completed << " " << st.quizPassed << " " << st.linkWatched << "\n";
    }
}

bool loadProgress(const std::string& id,
    std::string& name, std::string& univ, std::string& year,
    int& xp, int& streak, std::vector<Track>& tracks)
{
    std::ifstream f(getSaveFileName(id));
    if (!f) return false;
    std::string loadedId;
    std::getline(f, name);
    std::getline(f, loadedId);
    std::getline(f, univ);
    std::getline(f, year);
    f >> xp >> streak;
    size_t nt; f >> nt;
    if (nt != tracks.size()) return false;
    for (auto& tr : tracks) {
        f >> tr.locked >> tr.bossUnlocked;
        size_t ns; f >> ns;
        if (ns != tr.steps.size()) return false;
        for (auto& st : tr.steps)
            f >> st.completed >> st.quizPassed >> st.linkWatched;
    }
    return true;
}

// reset tracks to default state
void resetTracks(std::vector<Track>& tracks) {
    tracks[0].locked = false;
    for (int i = 1; i < (int)tracks.size(); i++) tracks[i].locked = true;
    for (auto& tr : tracks) {
        tr.bossUnlocked = false;
        for (auto& st : tr.steps) {
            st.completed = false;
            st.quizPassed = false;
            st.linkWatched = false;
            st.correctAnswers = 0;
            st.questionsAsked = 0;
        }
    }
}

// =============================================================================
// Leaderboard
// =============================================================================
std::vector<LeaderEntry> loadLeaderboard() {
    std::vector<LeaderEntry> lb;
    std::ifstream f("leaderboard.txt");
    if (!f) return lb;
    int n; f >> n; f.ignore();
    for (int i = 0; i < n; i++) {
        LeaderEntry e;
        std::getline(f, e.name);
        f >> e.xp >> e.streak; f.ignore();
        lb.push_back(e);
    }
    return lb;
}

void saveLeaderboard(const std::vector<LeaderEntry>& lb) {
    std::ofstream f("leaderboard.txt");
    f << lb.size() << "\n";
    for (auto& e : lb) f << e.name << "\n" << e.xp << " " << e.streak << "\n";
}

void updateLeaderboard(const std::string& name, int xp, int streak) {
    auto lb = loadLeaderboard();
    bool found = false;
    for (auto& e : lb) { if (e.name == name) { e.xp = xp; e.streak = streak; found = true; break; } }
    if (!found) lb.push_back({ name, xp, streak });
    std::sort(lb.begin(), lb.end(), [](const LeaderEntry& a, const LeaderEntry& b) {return a.xp > b.xp;});
    if (lb.size() > 10) lb.resize(10);
    saveLeaderboard(lb);
}

// =============================================================================
// TRACK DATA  (13 tracks)
// =============================================================================
std::vector<Track> buildTracks() {
    std::vector<Track> T;

    auto step = [](const std::string& title, const std::string& desc,
        const std::string& link, const std::string& ytLink,
        std::vector<QuestionVariant> q)->RoadmapStep {
            RoadmapStep s; s.title = title; s.description = desc;
            s.link = link; s.ytLink = ytLink; s.questionPool = q; return s;
        };

    // ── 1. Front-End Dev
    {
        Track t; t.title = "Front-End Dev"; t.desc = "HTML / CSS / JavaScript";
        t.icon = "[FE]"; t.cost = 0; t.locked = false;
        t.steps.push_back(step("HTML Basics", "Web building blocks",
            "https://developer.mozilla.org/en-US/docs/Learn/HTML/Introduction_to_HTML",
            "https://www.youtube.com/watch?v=kUMe1FH4CHE", {
            {"What tag is used for hyperlinks?",{"<a>","<div>","<span>","<link>"},0,"Anchor tag starts with letter A"},
            {"Which tag creates the largest heading?",{"<h6>","<h1>","<big>","<header>"},1,"Lower number = bigger heading"},
            {"HTML stands for?",{"HyperText Markup Language","High Text Mode Language","Home Tool Markup","Hyperlink Text Model Language"},0,"Think: HyperText + Markup"},
            {"Which tag embeds an image?",{"<src>","<photo>","<img>","<pic>"},2,"Short for 'image'"},
            {"Which tag creates a paragraph?",{"<para>","<text>","<div>","<p>"},3,"Just one letter"},
            {"Correct HTML structure order?",{"<html><body><head>","<head><html><body>","<html><head><body>","<body><html><head>"},2,"Head before body"},
            }));
        t.steps.push_back(step("CSS Styling", "Colors, fonts, layouts",
            "https://developer.mozilla.org/en-US/docs/Learn/CSS/First_steps",
            "https://www.youtube.com/watch?v=1Rs2ND1ryYc", {
            {"CSS stands for?",{"Computer Style System","Cascading Style Sheets","Creative Styled Sheets","Color Sheet Syntax"},1,"Think: Cascading"},
            {"Which property changes text color?",{"font","style","color","text"},2,"Direct name of the property"},
            {"How do you select by class in CSS?",{"#class","*class","class",".class"},3,"Dot notation"},
            {"Which centers items with flexbox?",{"align:center","center-flex","middle","justify-content:center"},3,"justify + content"},
            {"Which property adds spacing inside?",{"margin","border","gap","padding"},3,"Inside = padding"},
            {"CSS Grid is best for?",{"1D row layouts","Animations","2D layouts","Colors"},2,"Two dimensions"},
            }));
        t.steps.push_back(step("JavaScript Basics", "Add interactivity",
            "https://javascript.info/first-steps",
            "https://www.youtube.com/watch?v=hdI2bqOjy3c", {
            {"How to declare a variable?",{"var:x","x=","int x","let x"},3,"Modern JS uses 'let'"},
            {"Which method adds to array end?",{"add()","append()","insert()","push()"},3,"Push to the end"},
            {"DOM stands for?",{"Data Object Method","Document Output Mode","Digital Object Map","Document Object Model"},3,"Document + Object"},
            {"How to log to console?",{"print()","log()","debug()","console.log()"},3,"console dot log"},
            {"Which keyword declares a constant?",{"static","final","let","const"},3,"const = constant"},
            {"What does === check in JS?",{"Value only","Type only","Nothing","Value and type"},3,"Triple equals = strict"},
            }));
        T.push_back(t);
    }

    // ── 2. Back-End Dev
    {
        Track t; t.title = "Back-End Dev"; t.desc = "Node.js / Express / SQL";
        t.icon = "[BE]"; t.cost = 20; t.locked = true;
        t.steps.push_back(step("Node.js Fundamentals", "Server-side apps",
            "https://nodejs.org/en/learn/getting-started/introduction-to-nodejs",
            "https://www.youtube.com/watch?v=TlB_eWDSMt4", {
            {"Node.js runs on which JS engine?",{"SpiderMonkey","Chakra","Node.js","V8"},3,"Google's engine"},
            {"Which built-in module handles HTTP?",{"net","server","web","http"},3,"Same name as protocol"},
            {"npm stands for?",{"New Page Mode","Node Program Method","None of above","Node Package Manager"},3,"Package Manager"},
            {"Which function reads a file async?",{"file.read","node.open","read.file","fs.readFile"},3,"fs = file system"},
            {"What is package.json for?",{"HTML template","CSS config","DB schema","Project metadata and deps"},3,"metadata + dependencies"},
            {"How to export in Node?",{"export default","exports.set","module.send","module.exports"},3,"module dot exports"},
            }));
        t.steps.push_back(step("Express & REST APIs", "REST with Express",
            "https://expressjs.com/en/starter/hello-world.html",
            "https://www.youtube.com/watch?v=L72fhGm1tfE", {
            {"Express is built on top of?",{"Python","PHP","Ruby","Node.js"},3,"Node.js framework"},
            {"Which method handles GET requests?",{"app.fetch()","app.read()","app.route()","app.get()"},3,"app.get"},
            {"REST stands for?",{"Remote Execution Standard","Resource Endpoint","None","Representational State Transfer"},3,"Representational State"},
            {"Status code for Not Found?",{"200","301","500","404"},3,"404 = Not Found"},
            {"Middleware in Express is?",{"HTML template","DB query","CSS rule","Function with req,res,next"},3,"req, res, next"},
            {"Status means Created?",{"200","400","500","201"},3,"201 = Created"},
            }));
        t.steps.push_back(step("Databases & SQL", "Store and query data",
            "https://www.w3schools.com/sql/sql_intro.asp",
            "https://www.youtube.com/watch?v=HXV3zeQKqGY", {
            {"SQL SELECT retrieves?",{"Files","Images","Users","Data"},3,"Data from tables"},
            {"Which SQL command inserts rows?",{"ADD","PUSH","PUT","INSERT"},3,"INSERT INTO"},
            {"PRIMARY KEY is?",{"Table name","Column type","Index name","Unique row identifier"},3,"Unique identifier"},
            {"JOIN combines?",{"Two columns","Two databases","Two keys","Two tables"},3,"Tables together"},
            {"Which clause filters rows?",{"FILTER","HAVING","LIMIT","WHERE"},3,"WHERE clause"},
            {"ORDER BY sorts by?",{"Row count","Table size","None","A column"},3,"Sorts by column"},
            }));
        T.push_back(t);
    }

    // ── 3. Mobile Apps
    {
        Track t; t.title = "Mobile Apps"; t.desc = "Flutter & Dart";
        t.icon = "[MA]"; t.cost = 30; t.locked = true;
        t.steps.push_back(step("Dart Language", "Learn Dart",
            "https://dart.dev/language",
            "https://www.youtube.com/watch?v=5xlVP04905w", {
            {"Dart was created by?",{"Apple","Meta","Microsoft","Google"},3,"Mountain View company"},
            {"Dart is mainly used for?",{"Websites","AI","Servers","Flutter apps"},3,"Cross-platform mobile"},
            {"Valid Dart data type?",{"integer","number","num32","int"},3,"int (lowercase)"},
            {"How do you print in Dart?",{"console.log()","echo()","write()","print()"},3,"print()"},
            {"Dart is which typed?",{"Weakly typed","No type system","Dynamic only","Strongly typed"},3,"Strongly typed"},
            {"Keyword defines Dart function?",{"func","def","function","void / return type"},3,"void or return type"},
            }));
        t.steps.push_back(step("Flutter Widgets", "Core widget patterns",
            "https://docs.flutter.dev/ui/widgets/basics",
            "https://www.youtube.com/watch?v=TSIhiZ5jRB0", {
            {"Flutter UI is built with?",{"Modules","Components","Elements","Widgets"},3,"Everything is a widget"},
            {"Which widget displays text?",{"Label","TextBox","String","Text"},3,"Text widget"},
            {"Scaffold in Flutter is?",{"A building tool","A test helper","None","App layout structure"},3,"Basic app structure"},
            {"StatefulWidget can?",{"Never change","Both same","Neither changes","Change over time"},3,"State changes"},
            {"Column widget arranges children?",{"Horizontally","Diagonally","In grid","Vertically"},3,"Vertical axis"},
            {"Container is similar to HTML?",{"A table","A form","A script","A div"},3,"div equivalent"},
            }));
        t.steps.push_back(step("Navigation & State", "Navigate and manage state",
            "https://docs.flutter.dev/ui/navigation",
            "https://www.youtube.com/watch?v=yvDCzhbjYWs", {
            {"Navigator.push() does what?",{"Closes screen","Refreshes","None","Opens a new screen"},3,"Push new route"},
            {"setState() triggers?",{"App restart","Data save","None","UI rebuild"},3,"Rebuilds widget"},
            {"Provider is used for?",{"Navigation","Styling","Testing","State management"},3,"State management"},
            {"Named routes defined in?",{"Scaffold","Widget build","main()","MaterialApp routes"},3,"MaterialApp"},
            {"Pop() in Navigator does?",{"Goes forward","Reloads","Exits app","Goes back"},3,"Goes back"},
            {"StreamBuilder listens to?",{"Static data","Network only","None","Async data streams"},3,"Async streams"},
            }));
        T.push_back(t);
    }

    // ── 4. Cyber Security
    {
        Track t; t.title = "Cyber Security"; t.desc = "Ethical Hacking & Pentesting";
        t.icon = "[CY]"; t.cost = 50; t.locked = true;
        t.steps.push_back(step("Networking Basics", "IP, TCP/IP, DNS, ports",
            "https://www.cloudflare.com/learning/network-layer/what-is-the-network-layer/",
            "https://www.youtube.com/watch?v=qiQR5rTSshw", {
            {"IP stands for?",{"Internal Process","Input Port","Index Page","Internet Protocol"},3,"Internet Protocol"},
            {"Port 80 is used for?",{"FTP","SSH","DNS","HTTP"},3,"Web traffic"},
            {"DNS resolves?",{"IP to domain","Name to port","URL to file","Domain to IP"},3,"Name to address"},
            {"TCP ensures?",{"Fast delivery","Encrypted data","None","Reliable delivery"},3,"Reliable = TCP"},
            {"Subnet mask defines?",{"Encrypts traffic","Routes packets","None","Network portion of IP"},3,"Network mask"},
            {"Which port is HTTPS?",{"80","22","21","443"},3,"443 = HTTPS"},
            }));
        t.steps.push_back(step("Linux & CLI", "Master the terminal",
            "https://linuxcommand.org/lc3_learning_the_shell.php",
            "https://www.youtube.com/watch?v=ZtqBQ68cfJc", {
            {"Command to list files?",{"dir","list","show","ls"},3,"ls = list"},
            {"chmod 777 means?",{"No permissions","Owner only","Read only","Full permissions for all"},3,"7+7+7 = all"},
            {"Most used OS in hacking?",{"Windows","macOS","Android","Kali Linux"},3,"Kali Linux"},
            {"ps aux shows?",{"Files","Network","Users","Running processes"},3,"Process status"},
            {"grep searches for?",{"Files by name","Running processes","Network packets","Patterns in files"},3,"Pattern search"},
            {"Command to show current user?",{"me","id -user","user","whoami"},3,"whoami"},
            }));
        t.steps.push_back(step("Penetration Testing", "Find and exploit vulns",
            "https://www.hacksplaining.com/lessons",
            "https://www.youtube.com/watch?v=3Kq1MIfTWCE", {
            {"Nmap is used for?",{"Encryption","Coding","Designing","Port scanning"},3,"Network mapper"},
            {"SQL injection targets?",{"Networks","Files","APIs","Databases"},3,"Database attack"},
            {"CVE is?",{"Virus","Encryption key","Protocol","Known vulnerability record"},3,"Common Vulnerabilities"},
            {"Burp Suite intercepts?",{"Network packets","System logs","Emails","HTTP traffic"},3,"HTTP proxy"},
            {"Zero-day means?",{"Old bug","Patch day","None","Unknown unpatched vulnerability"},3,"Not yet patched"},
            {"XSS stands for?",{"Cross-Server Sync","Extra Style Sheet","None","Cross-Site Scripting"},3,"Cross-Site Scripting"},
            }));
        T.push_back(t);
    }

    // ── 5. Data Science
    {
        Track t; t.title = "Data Science"; t.desc = "Python & Statistics";
        t.icon = "[DS]"; t.cost = 40; t.locked = true;
        t.steps.push_back(step("Python for Data", "Python basics for data",
            "https://www.kaggle.com/learn/python",
            "https://www.youtube.com/watch?v=LHBE6Q9XlzI", {
            {"Python list uses?",{"{}","()","<>","[]"},3,"Square brackets"},
            {"Pandas is used for?",{"Web dev","Gaming","AI training","Data analysis"},3,"Data analysis library"},
            {"How to import a library?",{"include","use","require","import"},3,"import keyword"},
            {"NumPy handles?",{"Images","Text","None","Arrays & math"},3,"Numerical Python"},
            {"How to read CSV in Pandas?",{"open.csv()","load.csv()","csv.read()","pd.read_csv()"},3,"pd.read_csv"},
            {"DataFrame is?",{"1D array","Graph","Database","2D labeled data structure"},3,"2D structure"},
            }));
        t.steps.push_back(step("Data Visualization", "Charts and visuals",
            "https://matplotlib.org/stable/tutorials/index.html",
            "https://www.youtube.com/watch?v=a9UrKTVEeZA", {
            {"Matplotlib is for?",{"Web pages","Databases","Security","Plotting charts"},3,"Plotting library"},
            {"Seaborn is built on?",{"Plotly","D3.js","Bokeh","Matplotlib"},3,"Built on matplotlib"},
            {"Which chart shows distribution?",{"Pie chart","Line chart","Bar chart","Histogram"},3,"Histogram"},
            {"plt.show() does what?",{"Saves the plot","Clears the plot","Exports PDF","Displays the plot"},3,"Show the plot"},
            {"Scatter plot shows?",{"Single variable","Time series","Counts","Relationship between 2 vars"},3,"Two variable relationship"},
            {"Seaborn plot for correlations?",{"lineplot","boxplot","barplot","heatmap"},3,"Heatmap"},
            }));
        t.steps.push_back(step("Machine Learning Basics", "Predictive models",
            "https://scikit-learn.org/stable/tutorial/basic/tutorial.html",
            "https://www.youtube.com/watch?v=7eh4d6sabA0", {
            {"Scikit-learn is for?",{"Web scraping","Image editing","Encryption","Machine learning"},3,"ML library"},
            {"Supervised learning uses?",{"Unlabeled data","Random data","No data","Labeled data"},3,"Labeled training data"},
            {"Train/test split is for?",{"Data cleaning","Visualization","Feature engineering","Model evaluation"},3,"Evaluate model"},
            {"Overfitting means?",{"Model is too simple","Data is wrong","None","Model memorized training data"},3,"Memorized not learned"},
            {"Which algo classifies spam?",{"K-means","PCA","DBSCAN","Naive Bayes"},3,"Naive Bayes"},
            {"Accuracy equals?",{"Wrong/Total","True Positive only","None","Correct/Total predictions"},3,"Correct divided by total"},
            }));
        T.push_back(t);
    }

    // ── 6. Artificial Intelligence
    {
        Track t; t.title = "Artificial Intel"; t.desc = "Neural Networks & Deep Learning";
        t.icon = "[AI]"; t.cost = 60; t.locked = true;
        t.steps.push_back(step("Math Foundations", "Linear algebra, calculus",
            "https://www.khanacademy.org/math/linear-algebra",
            "https://www.youtube.com/watch?v=fNk_zzaMoSs", {
            {"Neural networks inspired by?",{"Chips","Circuits","Transistors","Neurons"},3,"Brain neurons"},
            {"Gradient descent minimizes?",{"Data size","Layer count","None","Loss function"},3,"Minimizes loss"},
            {"Matrix multiplication used in?",{"File I/O","Sorting","None","Neural layers"},3,"Layer computation"},
            {"A scalar is?",{"1D array","2D matrix","None","Single number"},3,"Single number"},
            {"Derivative measures?",{"Area","Volume","Sum","Rate of change"},3,"Rate of change"},
            {"Dot product gives?",{"Vector","Matrix","Tensor","Scalar"},3,"Scalar result"},
            }));
        t.steps.push_back(step("Neural Networks", "Build and train NNs",
            "https://playground.tensorflow.org/",
            "https://www.youtube.com/watch?v=aircAruvnKk", {
            {"Activation functions introduce?",{"Speed","Memory","Color","Non-linearity"},3,"Non-linearity"},
            {"ReLU returns?",{"min(0,x)","x^2","1/x","max(0,x)"},3,"max of 0 and x"},
            {"Backpropagation updates?",{"Inputs","Layers","Outputs","Weights"},3,"Updates weights"},
            {"Hidden layer is?",{"The input","The output","None","Between input and output"},3,"Between layers"},
            {"Softmax output sums to?",{"0.0","100","Varies","1.0"},3,"Always sums to 1"},
            {"Loss function measures?",{"Speed","Memory","Layers","Error between pred and actual"},3,"Prediction error"},
            }));
        t.steps.push_back(step("Deep Learning & TF", "TensorFlow/Keras",
            "https://www.tensorflow.org/tutorials/quickstart/beginner",
            "https://www.youtube.com/watch?v=tPYj3fFJGjk", {
            {"Keras is an API for?",{"NumPy","Pandas","Flask","TensorFlow"},3,"TensorFlow API"},
            {"CNN is used for?",{"Text analysis","Audio","None","Image recognition"},3,"Convolutional = images"},
            {"Epochs in training means?",{"Batch size","Learning rate","None","Full dataset passes"},3,"Full passes"},
            {"Dropout layer prevents?",{"Underfitting","Loss","Errors","Overfitting"},3,"Prevents overfitting"},
            {"RNN is best for?",{"Images","Tabular data","None","Sequential/time data"},3,"Sequential data"},
            {"Transfer learning uses?",{"Random weights","No weights","None","Pretrained model weights"},3,"Pretrained weights"},
            }));
        T.push_back(t);
    }

    // ── 7. DevOps & Cloud
    {
        Track t; t.title = "DevOps & Cloud"; t.desc = "Docker, CI/CD, Cloud";
        t.icon = "[DO]"; t.cost = 70; t.locked = true;
        t.steps.push_back(step("Linux & Scripting", "Bash scripting",
            "https://www.learnshell.org/",
            "https://www.youtube.com/watch?v=v-F3YLd6oMw", {
            {"Bash scripts start with?",{"//bash","start:","run:","#!/bin/bash"},3,"Shebang line"},
            {"cron is used for?",{"Installing packages","Networking","None","Scheduling tasks"},3,"Task scheduler"},
            {"chmod +x does what?",{"Deletes file","Copies file","None","Makes file executable"},3,"Executable permission"},
            {"ssh connects to?",{"Local files","Databases","APIs","Remote servers"},3,"Secure Shell"},
            {"Command finds files by name?",{"locate","search","grep","find"},3,"find command"},
            {"Environment variables set with?",{"set VAR","env VAR","var=VAR","export VAR=val"},3,"export keyword"},
            }));
        t.steps.push_back(step("Docker & Containers", "Package apps",
            "https://docs.docker.com/get-started/workshop/",
            "https://www.youtube.com/watch?v=fqMOX6JJhGo", {
            {"Docker vs VM?",{"VMs share OS kernel","Both same","None","Containers share OS kernel"},3,"Shared kernel"},
            {"Dockerfile starts with?",{"START","INIT","RUN","FROM"},3,"FROM image"},
            {"docker-compose manages?",{"Single container","Images only","Volumes","Multi-container apps"},3,"Multi-container"},
            {"docker ps shows?",{"Images","Networks","Volumes","Running containers"},3,"Running containers"},
            {"Command to build image?",{"docker create","docker run","docker make","docker build"},3,"docker build"},
            {"Volume in Docker is for?",{"Networking","Security","Logs","Persistent data storage"},3,"Persistent storage"},
            }));
        t.steps.push_back(step("CI/CD & Cloud", "Automate deployments",
            "https://docs.github.com/en/actions/learn-github-actions/understanding-github-actions",
            "https://www.youtube.com/watch?v=R8_veQiYBjI", {
            {"CI/CD stands for?",{"Code Inspection/Deployment","None","Custom Integration","Continuous Integration/Delivery"},3,"Continuous Integration"},
            {"Biggest cloud provider?",{"Azure","GCP","DigitalOcean","AWS"},3,"Amazon Web Services"},
            {"GitHub Actions is for?",{"Code review","Database","Design","CI/CD pipelines"},3,"Automation pipelines"},
            {"IaC stands for?",{"Internet and Cloud","Input and Control","None","Infrastructure as Code"},3,"Infrastructure as Code"},
            {"Kubernetes orchestrates?",{"Single containers","VMs only","None","Container clusters"},3,"Container orchestration"},
            {"S3 in AWS is used for?",{"Compute","Database","Networking","Object storage"},3,"Object storage"},
            }));
        T.push_back(t);
    }

    // ── 8. Game Design
    {
        Track t; t.title = "Game Design"; t.desc = "C++ & Unreal Engine";
        t.icon = "[GD]"; t.cost = 55; t.locked = true;
        t.steps.push_back(step("C++ Basics", "Programming for games",
            "https://www.learncpp.com/",
            "https://www.youtube.com/watch?v=vLnPwxZdW4Y", {
            {"C++ is what type of language?",{"Interpreted","Scripted","None","Compiled"},3,"Compiled language"},
            {"cout is used for?",{"Input","Math","None","Output to console"},3,"Console output"},
            {"int main() is?",{"Class","Loop","Function","Entry point"},3,"Program entry"},
            {"Pointer stores?",{"Value","String","None","Memory address"},3,"Memory address"},
            {"Header for I/O?",{"<stdio>","<io>","<input>","<iostream>"},3,"iostream"},
            {"new keyword does?",{"Declares variable","Creates class","None","Allocates heap memory"},3,"Heap allocation"},
            }));
        t.steps.push_back(step("Game Math & Physics", "Vectors, collision",
            "https://www.youtube.com/playlist?list=PLlrATfBNZ98dC-V-N3m0Go4deliWHPFwT",
            "https://www.youtube.com/watch?v=sKCF8A3XGxQ", {
            {"Vector2 has?",{"X only","X Y Z","None","X and Y"},3,"2D = X and Y"},
            {"Collision detection checks?",{"Speed","Color","Sound","Object overlap"},3,"Overlap check"},
            {"Frame rate measured in?",{"KPH","MB","Hz","FPS"},3,"Frames Per Second"},
            {"Gravity in games is?",{"Upward force","Left force","None","Downward acceleration"},3,"Downward force"},
            {"Dot product gives?",{"Distance","Speed","Mass","Angle cosine"},3,"Cosine of angle"},
            {"Delta time is used to?",{"Increase FPS","Reduce memory","None","Make movement frame-rate independent"},3,"Frame independence"},
            }));
        t.steps.push_back(step("Unreal Engine", "Build 3D games",
            "https://www.unrealengine.com/en-US/learn",
            "https://www.youtube.com/watch?v=k-zMkzmduqI", {
            {"Unreal Engine language?",{"Python","Java","JavaScript","C++"},3,"C++ based"},
            {"Blueprint is?",{"Text editor","Database","None","Visual scripting"},3,"Visual scripting"},
            {"Actor in Unreal is?",{"Player only","Camera only","None","Any placeable object"},3,"Placeable object"},
            {"Level Editor places?",{"Code","Shaders","None","Objects in the world"},3,"World objects"},
            {"BeginPlay() is called?",{"Every frame","On collision","On input","Once at game start"},3,"Called once on start"},
            {"Tick() function runs?",{"Once at start","On input","On exit","Every frame"},3,"Every frame"},
            }));
        T.push_back(t);
    }

    // ── 9. Software QA
    {
        Track t; t.title = "Software QA"; t.desc = "Testing & Automation";
        t.icon = "[QA]"; t.cost = 25; t.locked = true;
        t.steps.push_back(step("Testing Fundamentals", "Types of testing",
            "https://www.guru99.com/software-testing-introduction-importance.html",
            "https://www.youtube.com/watch?v=oLc9gVM8FBM", {
            {"Primary QA goal?",{"Design UI","Write docs","Sales","Find bugs"},3,"Defect detection"},
            {"Unit test covers?",{"Whole system","Database","UI","Single function"},3,"One function"},
            {"Black-box testing uses?",{"Source code","Database","Network","No source code"},3,"No code access"},
            {"Regression testing checks?",{"New features","Performance","Security","Old bugs return"},3,"Old bugs"},
            {"Integration testing checks?",{"Single module","UI only","None","Modules working together"},3,"Module integration"},
            {"Test case includes?",{"Only steps","Only expected","None","Steps, input, expected output"},3,"All three"},
            }));
        t.steps.push_back(step("Test Automation", "Automate with Selenium",
            "https://www.selenium.dev/documentation/webdriver/getting_started/",
            "https://www.youtube.com/watch?v=j7VZsCCnptM", {
            {"Selenium automates?",{"Desktop apps","Mobile apps","APIs","Web browsers"},3,"Browser automation"},
            {"CI integration runs tests?",{"Manually","Weekly","Never","Automatically on commit"},3,"On every commit"},
            {"Test suite is?",{"Single test","Bug report","None","Collection of test cases"},3,"Collection of tests"},
            {"Assertion in testing checks?",{"Speed","Memory","None","Expected vs actual"},3,"Expected vs actual"},
            {"POM is?",{"DB schema","CSS pattern","None","Design pattern for test code"},3,"Page Object Model"},
            {"Headless browser means?",{"Slow tests","Manual testing","None","No visible UI"},3,"No visible UI"},
            }));
        t.steps.push_back(step("Performance Testing", "Ensure speed & security",
            "https://jmeter.apache.org/usermanual/get-started.html",
            "https://www.youtube.com/watch?v=M0UQoqy3Goc", {
            {"Load testing simulates?",{"Single user","No users","Crashes","Many users at once"},3,"Multiple users"},
            {"JMeter is for?",{"Unit testing","UI testing","Security","Performance testing"},3,"Performance tool"},
            {"XSS is a?",{"Test tool","Framework","Language","Security vulnerability"},3,"Security flaw"},
            {"HTTPS ensures?",{"Faster speed","Better UI","None","Encrypted communication"},3,"Encryption"},
            {"Stress testing finds?",{"Normal performance","UI bugs","None","Breaking point of the system"},3,"Breaking point"},
            {"Response time is?",{"Download speed","Memory used","None","Time server takes to reply"},3,"Server reply time"},
            }));
        T.push_back(t);
    }

    // ── 10. Data Analysis
    {
        Track t; t.title = "Data Analysis"; t.desc = "Excel, SQL & BI Tools";
        t.icon = "[DA]"; t.cost = 35; t.locked = true;
        t.steps.push_back(step("Excel & Spreadsheets", "Data analysis in Excel",
            "https://support.microsoft.com/en-us/office/excel-video-training-9bc05390-e94c-46af-a5b3-d7c22f6990bb",
            "https://www.youtube.com/watch?v=Vl0H-qTclOg", {
            {"VLOOKUP searches by?",{"Row number","Cell color","Formula","Value in first column"},3,"First column lookup"},
            {"Pivot Table summarizes?",{"Single column","Charts only","None","Large data sets"},3,"Summarizes data"},
            {"SUM() function does?",{"Averages","Counts","Multiplies","Adds numbers"},3,"Adds up values"},
            {"Conditional formatting applies?",{"Always same style","Deletes rows","None","Style based on value"},3,"Value-based style"},
            {"COUNTIF counts cells that?",{"Are empty","Have color","None","Meet a condition"},3,"Meet a condition"},
            {"INDEX/MATCH used instead of?",{"SUM","AVERAGE","COUNT","VLOOKUP"},3,"VLOOKUP alternative"},
            }));
        t.steps.push_back(step("SQL for Analysis", "Query and analyze data",
            "https://mode.com/sql-tutorial/introduction-to-sql/",
            "https://www.youtube.com/watch?v=p3qvj9hO_Bo", {
            {"GROUP BY groups by?",{"Row number","Table","None","A column value"},3,"Column values"},
            {"HAVING filters?",{"Rows before grouping","Columns","None","Groups after GROUP BY"},3,"After GROUP BY"},
            {"COUNT(*) returns?",{"Sum of values","Average","None","Number of rows"},3,"Row count"},
            {"Subquery is?",{"A table","A view","None","Query inside another query"},3,"Nested query"},
            {"AVG() computes?",{"Sum","Count","Max","Average of values"},3,"Average"},
            {"DISTINCT removes?",{"Empty rows","Null values","Indexes","Duplicate rows"},3,"Duplicates"},
            }));
        t.steps.push_back(step("BI & Dashboards", "Power BI / Tableau",
            "https://learn.microsoft.com/en-us/power-bi/fundamentals/power-bi-overview",
            "https://www.youtube.com/watch?v=AGrl-H87pRU", {
            {"Power BI is made by?",{"Google","Tableau","SAP","Microsoft"},3,"Microsoft product"},
            {"KPI stands for?",{"Key Process Input","Key Product Index","None","Key Performance Indicator"},3,"Performance Indicator"},
            {"Dashboard shows?",{"Raw data tables","Code","Emails","Visual summary of data"},3,"Visual summary"},
            {"DAX is used in?",{"Tableau","Python","SQL Server","Power BI / Excel"},3,"Power BI formula"},
            {"Drill-down in BI means?",{"Delete data","Filter out","None","View more detail"},3,"More detail"},
            {"Tableau connects to?",{"Only CSV","Only Excel","Only SQL","Multiple data sources"},3,"Multiple sources"},
            }));
        T.push_back(t);
    }

    // ── 11. IT Support
    {
        Track t; t.title = "IT Support"; t.desc = "Hardware, OS & Networking";
        t.icon = "[IT]"; t.cost = 15; t.locked = true;
        t.steps.push_back(step("Computer Hardware", "Components and repair",
            "https://www.professormesser.com/free-a-plus-training/220-1101/220-1101-video/220-1101-training-course/",
            "https://www.youtube.com/watch?v=ExxFxD4OSZ0", {
            {"CPU stands for?",{"Computer Power Unit","Central Program Unit","Core Processor Unit","Central Processing Unit"},3,"Central Processing"},
            {"RAM is what type of memory?",{"Non-volatile","Permanent","ROM","Volatile"},3,"Volatile memory"},
            {"SSD faster than HDD because?",{"Larger size","More cache","Higher voltage","No moving parts"},3,"No moving parts"},
            {"Motherboard connects?",{"Only CPU","Only RAM","Only GPU","All components"},3,"All components"},
            {"PSU stands for?",{"Processing Speed Unit","Program Storage Unit","None","Power Supply Unit"},3,"Power Supply"},
            {"GPU is used for?",{"Network routing","Storage","Audio","Graphics processing"},3,"Graphics"},
            }));
        t.steps.push_back(step("Operating Systems", "Windows, Linux basics",
            "https://www.comptia.org/training/by-certification/a",
            "https://www.youtube.com/watch?v=26QPDBe-NB8", {
            {"Task Manager shows?",{"Installed apps only","Network speed only","None","Running processes and resources"},3,"Processes & resources"},
            {"Registry in Windows stores?",{"User files","Temp files","None","System configuration"},3,"System config"},
            {"Safe Mode starts with?",{"All drivers","No OS","Only network","Minimal drivers"},3,"Minimal drivers"},
            {"Defragmentation improves?",{"RAM speed","CPU speed","None","HDD file access speed"},3,"HDD speed"},
            {"Device Manager manages?",{"Software apps","Network settings","None","Hardware drivers"},3,"Hardware drivers"},
            {"Event Viewer shows?",{"Running apps","Network traffic","None","System logs and errors"},3,"System logs"},
            }));
        t.steps.push_back(step("Networking & Troubleshoot", "Network skills",
            "https://www.networkchuck.com/blog/free-ccna-200-301-complete-course",
            "https://www.youtube.com/watch?v=H8W9oMNSuwo", {
            {"ping command tests?",{"File transfer","DNS resolution","Port status","Network connectivity"},3,"Connectivity test"},
            {"ipconfig shows?",{"Open ports","Running services","DNS cache","IP configuration"},3,"IP config"},
            {"DHCP assigns?",{"Domain names","Encryption keys","MAC addresses","IP addresses automatically"},3,"Auto IP assignment"},
            {"Firewall blocks?",{"Viruses only","Hardware failures","None","Unauthorized network traffic"},3,"Unauthorized traffic"},
            {"VPN provides?",{"Faster internet","Free Wi-Fi","None","Encrypted private tunnel"},3,"Encrypted tunnel"},
            {"tracert traces?",{"IP address","DNS name","Port number","Path packets take"},3,"Packet path"},
            }));
        T.push_back(t);
    }

    // ── 12. CS Fundamentals
    {
        Track t; t.title = "CS Fundamentals"; t.desc = "Algorithms, OS & Theory";
        t.icon = "[CS]"; t.cost = 45; t.locked = true;
        t.steps.push_back(step("Data Structures", "Arrays, lists, trees",
            "https://www.geeksforgeeks.org/data-structures/",
            "https://www.youtube.com/watch?v=RBSGKlAvoiM", {
            {"Stack follows?",{"FIFO","Random order","Sorted order","LIFO"},3,"Last In First Out"},
            {"Queue follows?",{"LIFO","Random order","None","FIFO"},3,"First In First Out"},
            {"Binary tree node has at most?",{"1 child","3 children","4 children","2 children"},3,"2 children max"},
            {"Hash table provides O(?) lookup?",{"O(n)","O(log n)","O(n^2)","O(1) average"},3,"Constant time avg"},
            {"Linked list advantage over array?",{"Faster access","Less memory","Sorted by default","Dynamic size"},3,"Dynamic size"},
            {"AVL tree is?",{"Unbalanced tree","Graph","Hash table","Self-balancing BST"},3,"Self-balancing"},
            }));
        t.steps.push_back(step("Algorithms", "Sorting, searching, complexity",
            "https://visualgo.net/en",
            "https://www.youtube.com/watch?v=8hly31xKli0", {
            {"Big O notation measures?",{"Code quality","Memory leaks","None","Time/space complexity"},3,"Complexity"},
            {"Binary search requires data to be?",{"Unsorted","Random","Linked","Sorted"},3,"Must be sorted"},
            {"Quicksort average case is?",{"O(n^2)","O(n)","O(log n)","O(n log n)"},3,"n log n"},
            {"Recursion requires?",{"Only base case","Only loop","None","Base case + recursive call"},3,"Both required"},
            {"Dijkstra's algorithm finds?",{"Minimum spanning tree","Sorted array","None","Shortest path in graph"},3,"Shortest path"},
            {"Dynamic programming solves by?",{"Brute force","Random selection","None","Overlapping subproblems"},3,"Subproblems"},
            }));
        t.steps.push_back(step("OS & Theory", "Operating systems concepts",
            "https://pages.cs.wisc.edu/~remzi/OSTEP/",
            "https://www.youtube.com/watch?v=9GDX-IyZ_C8", {
            {"Process vs Thread?",{"Process shares thread memory","Both same","None","Thread shares process memory"},3,"Thread shares"},
            {"Deadlock occurs when?",{"CPU is busy","RAM is full","None","Processes wait for each other indefinitely"},3,"Circular waiting"},
            {"Virtual memory allows?",{"Faster CPU","More cores","None","Using disk as extra RAM"},3,"Disk as RAM"},
            {"Scheduling determines?",{"Memory allocation","Network routing","None","Which process runs next"},3,"Next process"},
            {"Semaphore is used for?",{"Memory allocation","File reading","None","Process synchronization"},3,"Synchronization"},
            {"Page fault happens when?",{"CPU overheats","Disk is full","None","Needed page not in RAM"},3,"Page not in RAM"},
            }));
        T.push_back(t);
    }

    // ── 13. Info Systems
    {
        Track t; t.title = "Info Systems (IS)"; t.desc = "ERP, Databases & Business IT";
        t.icon = "[IS]"; t.cost = 30; t.locked = true;
        t.steps.push_back(step("Database Design", "ERD and normalization",
            "https://www.lucidchart.com/pages/er-diagrams",
            "https://www.youtube.com/watch?v=QpdhBUYk7Kk", {
            {"ERD stands for?",{"Error Report Data","Extended Relational Database","None","Entity Relationship Diagram"},3,"Entity Relationship"},
            {"Primary key uniquely identifies?",{"A column","A table","A database","A row/record"},3,"A single row"},
            {"Foreign key creates?",{"Index","Constraint check","None","Link between two tables"},3,"Table link"},
            {"Normalization removes?",{"Indexes","Foreign keys","Tables","Data redundancy"},3,"Redundancy"},
            {"1NF requires?",{"At least 3 tables","One primary key","None","Atomic values in each cell"},3,"Atomic values"},
            {"Many-to-Many needs?",{"Two tables only","Foreign key only","None","Junction/bridge table"},3,"Junction table"},
            }));
        t.steps.push_back(step("ERP Systems", "Business software systems",
            "https://www.sap.com/products/erp/what-is-erp.html",
            "https://www.youtube.com/watch?v=tnMjDzBU0S8", {
            {"ERP stands for?",{"Error Recovery Protocol","Extended Report Processing","None","Enterprise Resource Planning"},3,"Enterprise Resource"},
            {"SAP is an example of?",{"Programming language","OS","Database","ERP software"},3,"ERP software"},
            {"CRM manages?",{"Company resources","Financial reports","Employees","Customer relationships"},3,"Customer relationships"},
            {"ERP integrates?",{"Only finance","Only HR","Only sales","All business departments"},3,"All departments"},
            {"SCM stands for?",{"Software Code Management","System Control Module","None","Supply Chain Management"},3,"Supply Chain"},
            {"Business Process is?",{"A software app","A hardware device","None","Set of activities achieving a goal"},3,"Activities for a goal"},
            }));
        t.steps.push_back(step("IT Project Management", "Plan and deliver IT projects",
            "https://www.pmi.org/learning/library/agile-project-management-11514",
            "https://www.youtube.com/watch?v=8eVXTyIZ1Hs", {
            {"Agile methodology focuses on?",{"One big release","No planning","None","Iterative development"},3,"Iterations"},
            {"Scrum sprint lasts typically?",{"6 months","1 year","1 day","2-4 weeks"},3,"2 to 4 weeks"},
            {"Gantt chart shows?",{"Budget","Team roster","Code quality","Project timeline"},3,"Timeline"},
            {"Stakeholder is?",{"Only the manager","Only the client","The developer","Anyone affected by the project"},3,"Anyone affected"},
            {"Risk management aims to?",{"Increase risks","Ignore risks","None","Identify and mitigate risks"},3,"Identify & mitigate"},
            {"MVP stands for?",{"Most Valuable Player","Maximum Value Point","None","Minimum Viable Product"},3,"Minimum Viable Product"},
            }));
        T.push_back(t);
    }

    return T;
}

// =============================================================================
// Confetti
// =============================================================================
void spawnConfetti(std::vector<Confetti>& confetti, sf::Vector2f center) {
    const sf::Color colors[] = { C_GOLD,C_ACCENT,C_PRIMARY,sf::Color(255,100,180),sf::Color(100,255,180) };
    for (int i = 0; i < 80; i++) {
        Confetti c; c.pos = center;
        float angle = randF(0, 6.28f), speed = randF(100, 500);
        c.vel = { std::cos(angle) * speed, std::sin(angle) * speed - 200 };
        c.rot = randF(0, 360); c.rotSpeed = randF(-360, 360);
        c.size = randF(4, 10); c.maxLife = c.life = randF(0.8f, 2);
        c.color = colors[randInt(0, 4)]; confetti.push_back(c);
    }
}

// =============================================================================
// MAIN
// =============================================================================
int main() {
    sf::RenderWindow window(sf::VideoMode({ 1280u, 820u }), "Smart Academic Guide v4.2");
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.openFromFile("ariali.ttf")) { std::cerr << "Error: Could not load ariali.ttf\n"; return -1; }

    sf::SoundBuffer sbClick, sbCorrect, sbWrong;
    sf::Sound sndClick(sbClick), sndCorrect(sbCorrect), sndWrong(sbWrong);
    sbClick.loadFromFile("click.wav");
    sbCorrect.loadFromFile("correct.wav");
    sbWrong.loadFromFile("wrong.wav");

    bool soundOn = true;

    // Transition
    bool isTransitioning = false; float transAlpha = 0, transSpeed = 255; int nextStage = 0;
    sf::RectangleShape fadeRect({ 1280,820 }); fadeRect.setFillColor(sf::Color(0, 0, 0, 0));

    // ── App State ─────────────────────────────────────────────────────────────
    // loginStep: 0=Name, 1=ID, 2=AcademicYear, 3=University
    // stage: 0-3 = login steps, 4 = main
    std::string sName, sID, sUniv, sYear;
    int xp = 100, maxXP = 800;
    int streak = 0;
    int stage = 0;   // ALWAYS start at 0 (login) — never skip!
    int sel = -1, activeStep = -1;
    bool inputErr = false;
    std::string inputErrMsg;
    bool showProfile = false;
    bool showLeaderboard = false;

    // Quiz state
    bool quizActive = false, showResult = false, lastCorrect = false, quizDone = false;
    bool bossMode = false;
    bool bossWon = false;
    int bossQCount = 0, bossCorrect = 0;
    int currentQIdx = 0, lastQIdx = -1, xpGained = 0;
    ShuffledQuestion currentShuffled;
    bool hintUsed = false;

    // Timer
    float questionTimer = 30.f;
    bool timerActive = false;

    bool linkViewActive = false;
    int hoveredNode = -1;
    std::vector<Confetti> confetti;
    std::vector<FloatText> floatTexts;
    std::vector<Achievement> achievements = buildAchievements();

    sf::Clock resultClock, animClock, deltaClock, timerClock;
    std::vector<Track> tracks = buildTracks();

    // DO NOT auto-load save here — always show login first

    const float rpx = 335, rpy = 88, rpw = 945, rph = 732;
    for (auto& tr : tracks) computeTreeLayout(tr.steps, rpx, rpw);

    // ── Background particles (main screen) ───────────────────────────────────
    const sf::Color partColors[3] = { C_PRIMARY, C_ACCENT, C_GOLD };
    std::vector<Particle> parts(180);
    for (auto& p : parts) {
        p.pos = { (float)(rand() % 1280), (float)(rand() % 820) };
        p.vel = { ((float)(rand() % 10) - 5) * 0.15f, ((float)(rand() % 10) - 5) * 0.15f };
        p.size = 1.5f + (float)(rand() % 3) * 0.5f;
        p.phase = (float)(rand() % 628) / 100.f; p.colorIdx = rand() % 3;
    }

    // ── Login background: glowing orbs ───────────────────────────────────────
    const sf::Color orbColors[5] = {
        sf::Color(0, 185, 255), sf::Color(57, 255, 20),
        sf::Color(180, 100, 255), sf::Color(255, 210, 0), sf::Color(255, 60, 180)
    };
    std::vector<GlowOrb> loginOrbs(8);
    for (int i = 0; i < 8; i++) {
        loginOrbs[i].pos = { randF(100, 1180), randF(100, 720) };
        float speed = randF(20, 60);
        float angle = randF(0, 6.28f);
        loginOrbs[i].vel = { std::cos(angle) * speed, std::sin(angle) * speed };
        loginOrbs[i].radius = randF(80, 200);
        loginOrbs[i].phase = randF(0, 6.28f);
        loginOrbs[i].speed = randF(0.4f, 1.2f);
        loginOrbs[i].color = orbColors[i % 5];
    }

    std::vector<Particle> loginParticles(120);
    for (auto& p : loginParticles) {
        p.pos = { (float)(rand() % 1280), (float)(rand() % 820) };
        p.vel = { ((float)(rand() % 10) - 5) * 0.08f, ((float)(rand() % 10) - 5) * 0.08f };
        p.size = 1.f + (float)(rand() % 2) * 0.5f;
        p.phase = (float)(rand() % 628) / 100.f; p.colorIdx = rand() % 3;
    }

    auto playSound = [&](sf::Sound& s) { if (soundOn) s.play(); };
    auto spawnFloat = [&](sf::Vector2f pos, const std::string& txt, sf::Color col) {
        FloatText ft; ft.pos = pos; ft.txt = txt; ft.life = ft.maxLife = 1.8f; ft.color = col;
        floatTexts.push_back(ft);
        };

    // Helper: reset to login (Switch User)
    auto switchUser = [&]() {
        // Save current progress before switching
        if (!sName.empty() && !sID.empty())
            saveProgress(sName, sID, sUniv, sYear, xp, streak, tracks);

        // Clear inputs
        sName = ""; sID = ""; sUniv = ""; sYear = "";
        inputErr = false; inputErrMsg = "";

        // Reset game state
        xp = 100; streak = 0; sel = -1; activeStep = -1;
        quizActive = false; showResult = false; quizDone = false;
        bossMode = false; bossWon = false; linkViewActive = false;
        showProfile = false; showLeaderboard = false;
        floatTexts.clear(); confetti.clear();

        // Reset tracks
        tracks = buildTracks();
        for (auto& tr : tracks) computeTreeLayout(tr.steps, rpx, rpw);
        achievements = buildAchievements();

        // Go back to login
        isTransitioning = true; nextStage = 0; transAlpha = 0; transSpeed = 255;
        };

    // ─────────────────────────────────────────────────────────────────────────
    // MAIN LOOP
    // ─────────────────────────────────────────────────────────────────────────
    while (window.isOpen()) {
        float animTime = animClock.getElapsedTime().asSeconds();
        sf::Vector2f m = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        float dt = deltaClock.restart().asSeconds();

        // Transition
        if (isTransitioning) {
            transAlpha += transSpeed * dt;
            if (transAlpha >= 255) {
                transAlpha = 255; stage = nextStage; transSpeed = -transSpeed;
                // When landing on main screen (stage 4), try to load progress for this ID
                if (stage == 4 && !sID.empty()) {
                    std::string ln, lu, ly; int lxp = 100, ls = 0;
                    if (loadProgress(sID, ln, lu, ly, lxp, ls, tracks)) {
                        // Only load if name matches (same student)
                        if (ln == sName) {
                            sUniv = lu; sYear = ly;
                            xp = lxp; streak = ls;
                        }
                    }
                    for (auto& tr : tracks) computeTreeLayout(tr.steps, rpx, rpw);
                    checkAchievements(achievements, tracks, xp, streak);
                }
            }
            else if (transAlpha <= 0) { transAlpha = 0; isTransitioning = false; transSpeed = std::abs(transSpeed); }
            fadeRect.setFillColor(sf::Color(0, 0, 0, (uint8_t)transAlpha));
        }

        for (auto& c : confetti) c.update(dt);
        confetti.erase(std::remove_if(confetti.begin(), confetti.end(), [](const Confetti& c) {return !c.alive();}), confetti.end());
        for (auto& ft : floatTexts) ft.update(dt);
        floatTexts.erase(std::remove_if(floatTexts.begin(), floatTexts.end(), [](const FloatText& f) {return !f.alive();}), floatTexts.end());

        // Update login background
        if (stage < 4) {
            for (auto& orb : loginOrbs) orb.update(dt);
            for (auto& p : loginParticles) p.update(dt);
        }

        // Timer countdown
        if (timerActive && quizActive && !showResult) {
            questionTimer -= dt;
            if (questionTimer <= 0) {
                questionTimer = 30.f;
                playSound(sndWrong);
                spawnFloat({ 640,300 }, "TIME'S UP! -0 XP", C_DANGER);
                showResult = true; lastCorrect = false;
                resultClock.restart();
                if (sel != -1 && activeStep != -1) {
                    auto& st = tracks[sel].steps[activeStep];
                    st.questionsAsked++;
                }
            }
        }

        // Auto advance after result
        if (showResult && resultClock.getElapsedTime().asSeconds() > 1.3f) {
            showResult = false;
            if (bossMode) {
                if (lastCorrect) bossCorrect++;
                bossQCount++;
                if (bossQCount >= 10) {
                    quizActive = false; quizDone = true; bossMode = false;
                    if (bossCorrect >= 7) {
                        bossWon = true;
                        int bonus = 200; xp += bonus;
                        spawnFloat({ 640,300 }, "+200 XP BOSS CLEARED!", C_GOLD);
                        spawnConfetti(confetti, { 640,400 });
                        checkAchievements(achievements, tracks, xp, streak);
                    }
                }
                else {
                    lastQIdx = currentQIdx;
                    if (sel != -1 && activeStep != -1) {
                        currentQIdx = pickQuestion(tracks[sel].steps[activeStep].questionPool, lastQIdx);
                        currentShuffled = shuffleQuestion(tracks[sel].steps[activeStep].questionPool[currentQIdx]);
                    }
                    questionTimer = 30.f;
                }
            }
            else if (lastCorrect) {
                auto& st = tracks[sel].steps[activeStep];
                st.correctAnswers++; st.questionsAsked++;
                if (st.correctAnswers >= 3) {
                    st.quizPassed = true; st.completed = true;
                    quizActive = false; quizDone = true;
                    spawnConfetti(confetti, { 640,400 });
                    bool allDone = true;
                    for (auto& s2 : tracks[sel].steps) if (!s2.completed) { allDone = false; break; }
                    if (allDone) tracks[sel].bossUnlocked = true;
                    checkAchievements(achievements, tracks, xp, streak);
                    saveProgress(sName, sID, sUniv, sYear, xp, streak, tracks);
                    updateLeaderboard(sName, xp, streak);
                }
                else {
                    lastQIdx = currentQIdx;
                    currentQIdx = pickQuestion(st.questionPool, lastQIdx);
                    currentShuffled = shuffleQuestion(st.questionPool[currentQIdx]);
                    questionTimer = 30.f; hintUsed = false;
                }
            }
            else {
                auto& st = tracks[sel].steps[activeStep];
                st.questionsAsked++;
                lastQIdx = currentQIdx;
                currentQIdx = pickQuestion(st.questionPool, lastQIdx);
                currentShuffled = shuffleQuestion(st.questionPool[currentQIdx]);
                questionTimer = 30.f; hintUsed = false;
            }
        }

        // Hovered node
        hoveredNode = -1;
        if (stage == 4 && sel != -1 && !quizActive && !quizDone && !linkViewActive && !showProfile && !showLeaderboard) {
            for (int s = 0; s < (int)tracks[sel].steps.size(); s++) {
                float nx = tracks[sel].steps[s].treeX, ny = tracks[sel].steps[s].treeY;
                float dx = m.x - nx, dy = m.y - ny;
                if (dx * dx + dy * dy < 32.f * 32.f) { hoveredNode = s; break; }
            }
        }

        // ── Events ────────────────────────────────────────────────────────────
        while (const std::optional ev = window.pollEvent()) {
            if (ev->is<sf::Event::Closed>()) window.close();
            if (isTransitioning) continue;

            // ── Login text input (stages 0-3) ──────────────────────────────
            if (stage < 4 && ev->is<sf::Event::TextEntered>()) {
                const auto* te = ev->getIf<sf::Event::TextEntered>();
                if (!te) continue;

                if (te->unicode == 13u) {
                    inputErr = false;
                    if (stage == 0) {
                        if (sName.empty()) { inputErr = true; inputErrMsg = "Name cannot be empty!"; playSound(sndWrong); }
                        else if (!isLettersOnly(sName)) { inputErr = true; inputErrMsg = "Name: letters only!"; playSound(sndWrong); }
                        else { playSound(sndClick); stage++; }
                    }
                    else if (stage == 1) {
                        if (sID.empty()) { inputErr = true; inputErrMsg = "ID cannot be empty!"; playSound(sndWrong); }
                        else if (!isDigitsOnly(sID)) { inputErr = true; inputErrMsg = "ID: digits only!"; playSound(sndWrong); }
                        else { playSound(sndClick); stage++; }
                    }
                    else if (stage == 2) {
                        if (sYear.empty()) { inputErr = true; inputErrMsg = "Year cannot be empty!"; playSound(sndWrong); }
                        else if (!isDigitsOnly(sYear)) { inputErr = true; inputErrMsg = "Year: digits only!"; playSound(sndWrong); }
                        else if (sYear.size() > 1) { inputErr = true; inputErrMsg = "Year: enter 1 digit (1-5)!"; playSound(sndWrong); }
                        else if (sYear[0] < '1' || sYear[0] > '5') { inputErr = true; inputErrMsg = "Year must be between 1 and 5!"; playSound(sndWrong); }
                        else { playSound(sndClick); stage++; }
                    }
                    else if (stage == 3) {
                        if (sUniv.empty()) { inputErr = true; inputErrMsg = "University cannot be empty!"; playSound(sndWrong); }
                        else if (!isLettersOnly(sUniv)) { inputErr = true; inputErrMsg = "University: letters only!"; playSound(sndWrong); }
                        else {
                            playSound(sndClick);
                            // Reset tracks before loading (fresh state)
                            tracks = buildTracks();
                            xp = 100; streak = 0;
                            isTransitioning = true; nextStage = 4;
                        }
                    }
                }
                else if (te->unicode == 8u) {
                    inputErr = false;
                    if (stage == 0 && !sName.empty())  sName.pop_back();
                    else if (stage == 1 && !sID.empty())   sID.pop_back();
                    else if (stage == 2 && !sYear.empty()) sYear.pop_back();
                    else if (stage == 3 && !sUniv.empty()) sUniv.pop_back();
                }
                else if (te->unicode >= 32u && te->unicode < 128u) {
                    char c = (char)te->unicode; inputErr = false;
                    if (stage == 0) {
                        if (std::isalpha((unsigned char)c) || c == ' ') sName += c;
                        else { inputErr = true; inputErrMsg = "Name: letters only!"; playSound(sndWrong); }
                    }
                    else if (stage == 1) {
                        if (std::isdigit((unsigned char)c) && sID.size() < 12) sID += c;
                        else { inputErr = true; inputErrMsg = "ID: digits only!"; playSound(sndWrong); }
                    }
                    else if (stage == 2) {
                        if (std::isdigit((unsigned char)c) && sYear.empty()) sYear += c;
                        else if (!std::isdigit((unsigned char)c)) { inputErr = true; inputErrMsg = "Year: digits only!"; playSound(sndWrong); }
                        else { inputErr = true; inputErrMsg = "Year must be a single digit (1-5)!"; playSound(sndWrong); }
                    }
                    else if (stage == 3) {
                        if (std::isalpha((unsigned char)c) || c == ' ') sUniv += c;
                        else { inputErr = true; inputErrMsg = "University: letters only!"; playSound(sndWrong); }
                    }
                }
            }

            // ── Main stage mouse events ────────────────────────────────────
            if (stage == 4 && ev->is<sf::Event::MouseButtonPressed>()) {
                const auto* mb = ev->getIf<sf::Event::MouseButtonPressed>();
                if (!mb || mb->button != sf::Mouse::Button::Left) continue;

                // Sound Toggle
                sf::FloatRect soundBtn({ 8,8 }, { 54,54 });
                if (soundBtn.contains(m) && !quizActive && !quizDone && !linkViewActive) {
                    soundOn = !soundOn; continue;
                }

                // Switch User button
                sf::FloatRect switchBtn({ 68,8 }, { 120,54 });
                if (switchBtn.contains(m) && !quizActive && !quizDone && !linkViewActive && !showProfile && !showLeaderboard) {
                    playSound(sndClick);
                    switchUser();
                    continue;
                }

                // Profile button
                sf::FloatRect profileBtn({ 1000,10 }, { 120,54 });
                if (profileBtn.contains(m) && !quizActive && !quizDone && !linkViewActive && !showLeaderboard) {
                    playSound(sndClick); showProfile = !showProfile; continue;
                }

                // Leaderboard button
                sf::FloatRect lbBtn({ 1125,10 }, { 98,54 });
                if (lbBtn.contains(m) && !quizActive && !quizDone && !linkViewActive && !showProfile) {
                    playSound(sndClick); showLeaderboard = !showLeaderboard; continue;
                }

                // Close Profile
                if (showProfile) {
                    sf::FloatRect closeBtn({ 1082,88 }, { 40,40 });
                    if (closeBtn.contains(m)) { playSound(sndClick); showProfile = false; }
                    continue;
                }

                // Close Leaderboard
                if (showLeaderboard) {
                    sf::FloatRect closeBtn({ 1082,88 }, { 40,40 });
                    if (closeBtn.contains(m)) { playSound(sndClick); showLeaderboard = false; }
                    continue;
                }

                // Link view
                if (linkViewActive && sel != -1 && activeStep != -1) {
                    float cx = rpx + rpw / 2;
                    sf::FloatRect openBtn({ cx - 170,430 }, { 340,52 });
                    if (openBtn.contains(m)) { playSound(sndClick); openURL(tracks[sel].steps[activeStep].link); }
                    sf::FloatRect ytBtn({ cx - 170,495 }, { 340,52 });
                    if (ytBtn.contains(m)) { playSound(sndClick); openURL(tracks[sel].steps[activeStep].ytLink); }
                    sf::FloatRect watchBtn({ cx - 170,570 }, { 340,52 });
                    if (watchBtn.contains(m)) {
                        playSound(sndClick);
                        tracks[sel].steps[activeStep].linkWatched = true;
                        tracks[sel].steps[activeStep].correctAnswers = 0;
                        tracks[sel].steps[activeStep].questionsAsked = 0;
                        linkViewActive = false; lastQIdx = -1; hintUsed = false;
                        currentQIdx = pickQuestion(tracks[sel].steps[activeStep].questionPool, -1);
                        currentShuffled = shuffleQuestion(tracks[sel].steps[activeStep].questionPool[currentQIdx]);
                        questionTimer = 30.f; timerActive = true;
                        xpGained = 0; quizActive = true; quizDone = false;
                    }
                    sf::FloatRect backBtn({ rpx + 20,575 }, { 130,50 });
                    if (backBtn.contains(m)) { playSound(sndClick); linkViewActive = false; }
                    continue;
                }

                // Quiz active
                if (quizActive && !showResult) {
                    for (int a = 0; a < 4; a++) {
                        sf::FloatRect ab({ rpx + rpw / 2 - 220.f + (float)(a % 2) * 240.f,
                                          480.f + (float)(a / 2) * 72.f }, { 220,58 });
                        if (ab.contains(m)) {
                            playSound(sndClick);
                            bool correct = (a == currentShuffled.correctDisplayIdx);
                            lastCorrect = correct; showResult = true; resultClock.restart();
                            timerActive = false;
                            if (correct) {
                                int gain = hintUsed ? 15 : 25;
                                xp += gain; xpGained += gain;
                                playSound(sndCorrect);
                                spawnFloat(m, "+" + std::to_string(gain) + " XP", C_ACCENT);
                                if (bossMode) spawnFloat({ 640,280 }, "CORRECT! +" + std::to_string(gain) + " XP", C_ACCENT);
                            }
                            else {
                                playSound(sndWrong);
                                spawnFloat(m, "Wrong!", C_DANGER);
                            }
                            break;
                        }
                    }
                    if (!hintUsed && xp >= 5) {
                        sf::FloatRect hintBtn({ rpx + rpw - 160,745 }, { 150,38 });
                        if (hintBtn.contains(m)) {
                            playSound(sndClick); hintUsed = true; xp -= 5;
                            spawnFloat({ 640,350 }, "Hint used! -5 XP", C_WATCH);
                        }
                    }
                    continue;
                }

                // Quiz done screen
                if (quizDone) {
                    float cx = rpx + rpw / 2;
                    if (sel != -1 && tracks[sel].bossUnlocked && !bossMode) {
                        sf::FloatRect bossBtn({ cx - 160,520 }, { 320,55 });
                        if (bossBtn.contains(m)) {
                            playSound(sndClick);
                            bossMode = true; bossQCount = 0; bossCorrect = 0; bossWon = false;
                            quizDone = false; quizActive = true; hintUsed = false;
                            lastQIdx = -1; questionTimer = 20.f; timerActive = true;
                            currentQIdx = pickQuestion(tracks[sel].steps[activeStep].questionPool, -1);
                            currentShuffled = shuffleQuestion(tracks[sel].steps[activeStep].questionPool[currentQIdx]);
                        }
                    }
                    sf::FloatRect backBtn({ cx - 120,590 }, { 240,50 });
                    if (backBtn.contains(m)) { playSound(sndClick); quizDone = false; activeStep = -1; }
                    continue;
                }

                // Track list
                for (int i = 0; i < (int)tracks.size(); i++) {
                    sf::FloatRect rb({ 15,100 + (float)i * 55 }, { 310,46 });
                    if (rb.contains(m)) {
                        playSound(sndClick);
                        if (tracks[i].locked) {
                            if (xp >= tracks[i].cost) {
                                xp -= tracks[i].cost; tracks[i].locked = false;
                                spawnFloat({ 170,100 + (float)i * 55 }, "Unlocked! -" + std::to_string(tracks[i].cost) + " XP", C_ACCENT);
                                checkAchievements(achievements, tracks, xp, streak);
                                saveProgress(sName, sID, sUniv, sYear, xp, streak, tracks);
                            }
                            else {
                                playSound(sndWrong);
                                spawnFloat({ 170,100 + (float)i * 55 }, "Need " + std::to_string(tracks[i].cost) + " XP", C_DANGER);
                            }
                        }
                        else {
                            if (sel != i) { sel = i; activeStep = -1; computeTreeLayout(tracks[i].steps, rpx, rpw); }
                        }
                        break;
                    }
                }

                // Node click
                if (sel != -1 && !quizActive && !quizDone) {
                    for (int s = 0; s < (int)tracks[sel].steps.size(); s++) {
                        float nx = tracks[sel].steps[s].treeX, ny = tracks[sel].steps[s].treeY;
                        float dx = m.x - nx, dy = m.y - ny;
                        if (dx * dx + dy * dy < 32.f * 32.f) {
                            bool prevDone = (s == 0) || (tracks[sel].steps[s - 1].completed);
                            if (prevDone) {
                                playSound(sndClick);
                                activeStep = s;
                                if (!tracks[sel].steps[s].linkWatched)
                                    linkViewActive = true;
                                else if (!tracks[sel].steps[s].completed) {
                                    tracks[sel].steps[s].correctAnswers = 0;
                                    tracks[sel].steps[s].questionsAsked = 0;
                                    lastQIdx = -1; hintUsed = false;
                                    currentQIdx = pickQuestion(tracks[sel].steps[s].questionPool, -1);
                                    currentShuffled = shuffleQuestion(tracks[sel].steps[s].questionPool[currentQIdx]);
                                    questionTimer = 30.f; timerActive = true;
                                    xpGained = 0; quizActive = true; quizDone = false;
                                }
                            }
                            break;
                        }
                    }
                }
            }
        } // end events

        // ── Draw ──────────────────────────────────────────────────────────────
        window.clear(C_BG);

        // ── Login screens (stages 0-3) ────────────────────────────────────────
        if (stage < 4) {
            drawLoginBackground(window, font, loginOrbs, loginParticles, animTime);

            float panelW = 660, panelH = 580;
            float panelX = 640 - panelW / 2.f, panelY = 100;

            sf::RectangleShape shadow({ panelW + 20, panelH + 20 });
            shadow.setPosition({ panelX - 10, panelY - 10 });
            shadow.setFillColor(sf::Color(0, 0, 0, 80));
            window.draw(shadow);

            float borderPulse = 0.6f + 0.4f * std::sin(animTime * 2.f);
            for (int g = 4; g >= 1; g--) {
                sf::RectangleShape gl({ panelW + (float)g * 8, panelH + (float)g * 8 });
                gl.setPosition({ panelX - (float)g * 4, panelY - (float)g * 4 });
                gl.setFillColor(sf::Color::Transparent);
                gl.setOutlineThickness((float)g * 1.5f);
                uint8_t ga = (uint8_t)(15 * (5 - g) * borderPulse);
                gl.setOutlineColor(sf::Color(C_PRIMARY.r, C_PRIMARY.g, C_PRIMARY.b, ga));
                window.draw(gl);
            }

            sf::RectangleShape panel({ panelW, panelH });
            panel.setPosition({ panelX, panelY });
            panel.setFillColor(sf::Color(10, 16, 28, 235));
            panel.setOutlineThickness(2.f);
            panel.setOutlineColor(sf::Color(C_PRIMARY.r, C_PRIMARY.g, C_PRIMARY.b, (uint8_t)(120 * borderPulse)));
            window.draw(panel);

            sf::RectangleShape shine({ panelW, 4 });
            shine.setPosition({ panelX, panelY });
            shine.setFillColor(sf::Color(C_PRIMARY.r, C_PRIMARY.g, C_PRIMARY.b, (uint8_t)(60 * borderPulse)));
            window.draw(shine);

            sf::Text title(font, "SMART ACADEMIC GUIDE", 30);
            auto tb = title.getLocalBounds();
            title.setOrigin({ tb.size.x / 2, tb.size.y / 2 });
            title.setPosition({ 640, panelY + 38 });
            title.setFillColor(C_PRIMARY);
            window.draw(title);

            sf::Text version(font, "v4.2", 14);
            version.setPosition({ 640 + tb.size.x / 2 + 8, panelY + 26 });
            version.setFillColor(C_TEXT_DIM);
            window.draw(version);

            float divY = panelY + 68;
            drawThickLine(window, { panelX + 30, divY }, { panelX + panelW - 30, divY },
                sf::Color(C_PRIMARY.r, C_PRIMARY.g, C_PRIMARY.b, 60), 1.f);

            const char* stepTitles[4] = {
                "What is your name?",
                "Enter your Student ID",
                "What academic year are you in?",
                "Which university do you attend?"
            };
            const char* stepSubs[4] = {
                "Letters only  (e.g. Ahmed Mohamed)",
                "Digits only  (e.g. 20220123)",
                "Enter a number from 1 to 5",
                "Letters only  (e.g. Cairo University)"
            };

            sf::Text stepTitle(font, stepTitles[stage], 22);
            auto stb = stepTitle.getLocalBounds();
            stepTitle.setOrigin({ stb.size.x / 2, stb.size.y / 2 });
            stepTitle.setPosition({ 640, panelY + 110 });
            stepTitle.setFillColor(sf::Color::White);
            window.draw(stepTitle);

            sf::Text stepSub(font, stepSubs[stage], 14);
            auto ssb = stepSub.getLocalBounds();
            stepSub.setOrigin({ ssb.size.x / 2, ssb.size.y / 2 });
            stepSub.setPosition({ 640, panelY + 145 });
            stepSub.setFillColor(C_TEXT_DIM);
            window.draw(stepSub);

            const char* fieldLabels[4] = { "FULL NAME", "STUDENT ID", "ACADEMIC YEAR", "UNIVERSITY" };
            std::string fieldVals[4] = { sName, sID, sYear, sUniv };

            drawInputField(window, font, { 640, panelY + 240 },
                fieldLabels[stage], fieldVals[stage], true, inputErr);

            if (!inputErr) {
                std::string hint2 = "";
                if (stage == 1) hint2 = "Digits only — no letters or spaces";
                else if (stage == 2) hint2 = "Enter a single digit: 1, 2, 3, 4, or 5";
                if (!hint2.empty()) {
                    sf::Text ch(font, hint2, 13);
                    auto chb = ch.getLocalBounds(); ch.setOrigin({ chb.size.x / 2, chb.size.y / 2 });
                    ch.setPosition({ 640, panelY + 290 });
                    ch.setFillColor(sf::Color(C_GOLD.r, C_GOLD.g, C_GOLD.b, 180));
                    window.draw(ch);
                }
            }

            if (inputErr) {
                sf::Text err(font, inputErrMsg, 16);
                auto eb = err.getLocalBounds();
                err.setOrigin({ eb.size.x / 2, eb.size.y / 2 });
                err.setPosition({ 640, panelY + 290 });
                err.setFillColor(C_DANGER);
                window.draw(err);
            }

            float enterAlpha = 140.f + 115.f * std::sin(animTime * 2.5f);
            sf::Text enterHint(font, "Press  ENTER  to continue", 15);
            auto ehb = enterHint.getLocalBounds();
            enterHint.setOrigin({ ehb.size.x / 2, ehb.size.y / 2 });
            enterHint.setPosition({ 640, panelY + 330 });
            enterHint.setFillColor(sf::Color(C_TEXT_DIM.r, C_TEXT_DIM.g, C_TEXT_DIM.b, (uint8_t)enterAlpha));
            window.draw(enterHint);

            drawLoginStepBar(window, font, stage, animTime);
        }

        // ── Main stage ────────────────────────────────────────────────────────
        if (stage == 4) {
            for (auto& p : parts) {
                p.update(dt);
                float alpha = 100 + 80 * std::sin(p.phase);
                sf::CircleShape cs(p.size);
                sf::Color pc = partColors[p.colorIdx];
                cs.setFillColor(sf::Color(pc.r, pc.g, pc.b, (uint8_t)alpha));
                cs.setPosition(p.pos); window.draw(cs);
            }

            // Top bar
            drawFancyRect(window, { 0,0 }, { 1280,74 }, sf::Color(8, 12, 20, 240), sf::Color(0, 185, 255, 40), 1.5f);

            // Sound toggle
            {
                sf::Color sc = soundOn ? C_ACCENT : C_DANGER;
                drawButton(window, font, { 8,8 }, { 54,54 }, soundOn ? "SND" : "MUT", sc, sf::FloatRect({ 8,8 }, { 54,54 }).contains(m));
            }

            // ── Switch User button ────────────────────────────────────────
            {
                bool hov = sf::FloatRect({ 68,8 }, { 120,54 }).contains(m) && !quizActive && !quizDone && !linkViewActive && !showProfile && !showLeaderboard;
                drawButton(window, font, { 68,8 }, { 120,54 }, "SWITCH USER", sf::Color(100, 50, 160), hov);
            }

            sf::Text title(font, "SMART ACADEMIC GUIDE", 20);
            title.setPosition({ 200,18 }); title.setFillColor(C_PRIMARY); window.draw(title);

            sf::Text streakTxt(font, "Streak: " + std::to_string(streak) + " days", 13);
            streakTxt.setPosition({ 200,42 }); streakTxt.setFillColor(sf::Color(255, 160, 0)); window.draw(streakTxt);

            drawXPBar(window, font, xp, maxXP, animTime);

            drawButton(window, font, { 1000,10 }, { 120,54 }, "PROFILE", C_VIOLET, sf::FloatRect({ 1000,10 }, { 120,54 }).contains(m));
            drawButton(window, font, { 1125,10 }, { 98,54 }, "TOP 10", C_GOLD, sf::FloatRect({ 1125,10 }, { 98,54 }).contains(m));

            // Left panel
            drawFancyRect(window, { 0,74 }, { 330,746 }, C_PANEL, C_BORDER);
            {
                // Show current student info at top of left panel
                sf::Text uinfo(font, sName + " | Year " + sYear, 13);
                uinfo.setPosition({ 15,78 }); uinfo.setFillColor(C_ACCENT); window.draw(uinfo);
                sf::Text h(font, "TRACKS", 14);
                h.setPosition({ 15,94 }); h.setFillColor(C_PRIMARY); window.draw(h);
            }
            for (int i = 0; i < (int)tracks.size(); i++) {
                bool hov = sf::FloatRect({ 15,108 + (float)i * 55 }, { 310,46 }).contains(m) && !quizActive && !quizDone && !linkViewActive;
                sf::Color fc = tracks[i].locked ? C_LOCKED : (i == sel ? sf::Color(0, 80, 130) : C_PANEL2);
                sf::Color bc = tracks[i].locked ? C_LOCKED_BD : (i == sel ? C_PRIMARY : C_BORDER);
                drawFancyRect(window, { 15,108 + (float)i * 55 }, { 310,46 }, hov ? sf::Color(20, 50, 80) : fc, bc);

                if (!tracks[i].locked) {
                    int done = 0;
                    for (auto& st : tracks[i].steps) if (st.completed) done++;
                    float pct = (float)done / tracks[i].steps.size();
                    sf::Vector2f rc = { 285,131 + (float)i * 55 };
                    drawProgressRing(window, rc, 14, pct, BRANCH_COLORS[i % 5], animTime);
                }

                sf::Text txt(font, tracks[i].icon + " " + tracks[i].title, 13);
                txt.setPosition({ 22,120 + (float)i * 55 });
                txt.setFillColor(tracks[i].locked ? C_TEXT_DIM : sf::Color::White);
                window.draw(txt);
                if (tracks[i].locked) {
                    sf::Text cost(font, std::to_string(tracks[i].cost) + " XP", 12);
                    cost.setPosition({ 200,122 + (float)i * 55 }); cost.setFillColor(C_GOLD); window.draw(cost);
                }
                if (tracks[i].bossUnlocked) {
                    sf::Text boss(font, "BOSS!", 11);
                    boss.setPosition({ 248,122 + (float)i * 55 }); boss.setFillColor(C_BOSS); window.draw(boss);
                }
            }

            // Right panel
            drawFancyRect(window, { rpx,rpy }, { rpw,rph }, C_PANEL, C_BORDER);

            if (sel == -1) {
                sf::Text welcome(font, "Select a track to begin your journey", 24);
                auto wb = welcome.getLocalBounds();
                welcome.setOrigin({ wb.size.x / 2, wb.size.y / 2 });
                welcome.setPosition({ rpx + rpw / 2, 420 }); welcome.setFillColor(C_TEXT_DIM); window.draw(welcome);
                sf::Text sub(font, "Welcome back, " + sName + "!", 20);
                auto sb2 = sub.getLocalBounds();
                sub.setOrigin({ sb2.size.x / 2, sb2.size.y / 2 });
                sub.setPosition({ rpx + rpw / 2, 465 }); sub.setFillColor(C_PRIMARY); window.draw(sub);
                sf::Text sub2(font, "Year " + sYear + "  |  " + sUniv, 16);
                auto sb3 = sub2.getLocalBounds();
                sub2.setOrigin({ sb3.size.x / 2, sb3.size.y / 2 });
                sub2.setPosition({ rpx + rpw / 2, 500 }); sub2.setFillColor(C_TEXT_DIM); window.draw(sub2);
            }

            // Link view
            if (linkViewActive && sel != -1 && activeStep != -1 && !showProfile && !showLeaderboard) {
                auto& st = tracks[sel].steps[activeStep];
                float cx = rpx + rpw / 2;

                sf::Text t1(font, "LEARNING RESOURCE", 20);
                auto tb1 = t1.getLocalBounds(); t1.setOrigin({ tb1.size.x / 2, tb1.size.y / 2 });
                t1.setPosition({ cx,140 }); t1.setFillColor(C_PRIMARY); window.draw(t1);

                sf::Text t2(font, st.title, 30);
                auto tb2 = t2.getLocalBounds(); t2.setOrigin({ tb2.size.x / 2, tb2.size.y / 2 });
                t2.setPosition({ cx,200 }); t2.setFillColor(sf::Color::White); window.draw(t2);

                sf::Text t3(font, st.description, 18);
                auto tb3 = t3.getLocalBounds(); t3.setOrigin({ tb3.size.x / 2, tb3.size.y / 2 });
                t3.setPosition({ cx,260 }); t3.setFillColor(C_TEXT_DIM); window.draw(t3);

                sf::Text t4(font, "Step " + std::to_string(activeStep + 1) + " of " + std::to_string((int)tracks[sel].steps.size()), 16);
                auto tb4 = t4.getLocalBounds(); t4.setOrigin({ tb4.size.x / 2, tb4.size.y / 2 });
                t4.setPosition({ cx,320 }); t4.setFillColor(C_GOLD); window.draw(t4);

                drawThickLine(window, { cx - 350,360 }, { cx + 350,360 }, C_BORDER, 1.5f);

                sf::Text t5(font, "Recommended reading & video:", 15);
                auto tb5 = t5.getLocalBounds(); t5.setOrigin({ tb5.size.x / 2, tb5.size.y / 2 });
                t5.setPosition({ cx,395 }); t5.setFillColor(C_TEXT_DIM); window.draw(t5);

                bool h1 = sf::FloatRect({ cx - 170,430 }, { 340,52 }).contains(m);
                drawButton(window, font, { cx - 170,430 }, { 340,52 }, "Open Documentation", C_PRIMARY, h1);
                bool h2 = sf::FloatRect({ cx - 170,495 }, { 340,52 }).contains(m);
                drawButton(window, font, { cx - 170,495 }, { 340,52 }, "Watch YouTube Video", sf::Color(180, 30, 30), h2);
                sf::Text ytNote(font, "YouTube: " + st.ytLink.substr(0, 50) + "...", 11);
                ytNote.setPosition({ cx - 170,552 }); ytNote.setFillColor(C_TEXT_DIM); window.draw(ytNote);
                bool h3 = sf::FloatRect({ cx - 170,570 }, { 340,52 }).contains(m);
                drawButton(window, font, { cx - 170,570 }, { 340,52 }, "I've Studied! Start Quiz ->", C_ACCENT, h3);
                bool hb = sf::FloatRect({ rpx + 20,575 }, { 130,50 }).contains(m);
                drawButton(window, font, { rpx + 20,575 }, { 130,50 }, "< Back", C_PANEL2, hb);
            }

            // Tree view
            if (sel != -1 && !linkViewActive && !quizActive && !quizDone && !showProfile && !showLeaderboard) {
                auto& tr = tracks[sel];
                sf::Color tcol = BRANCH_COLORS[sel % 5];

                sf::Text th(font, tr.title + " - " + tr.desc, 20);
                th.setPosition({ rpx + 20,rpy + 8 }); th.setFillColor(tcol); window.draw(th);
                float ulw = th.getLocalBounds().size.x;
                float ulPulse = 0.7f + 0.3f * std::sin(animTime * 2.5f);
                drawThickLine(window, { rpx + 20,rpy + 34 }, { rpx + 20 + ulw * ulPulse,rpy + 34 },
                    sf::Color(tcol.r, tcol.g, tcol.b, 160), 2);

                {
                    int done = 0; for (auto& st : tr.steps) if (st.completed) done++;
                    float pct = (float)done / (int)tr.steps.size();
                    drawProgressRing(window, { rpx + rpw - 70,rpy + 50 }, 40, pct, tcol, animTime);
                    sf::Text pg(font, std::to_string(done) + "/" + std::to_string((int)tr.steps.size()), 15);
                    auto pgb = pg.getLocalBounds(); pg.setOrigin({ pgb.size.x / 2, pgb.size.y / 2 });
                    pg.setPosition({ rpx + rpw - 70,rpy + 50 }); pg.setFillColor(sf::Color::White); window.draw(pg);
                }

                auto project3D = [&](float x, float y, float bob)->sf::Vector2f {
                    float depth = (y - 200.f) / 600.f;
                    float perspX = x + depth * 18.f;
                    float scaleY = 0.97f + 0.03f * (1.f - depth);
                    return { perspX, y * scaleY + bob };
                    };

                for (int s = 0; s < (int)tr.steps.size(); s++) {
                    auto& st = tr.steps[s];
                    float bob = std::sin(animTime * 1.8f + st.animPhase) * 6.f;
                    sf::Vector2f np = project3D(st.treeX, st.treeY, bob);
                    float shadowScale = 0.7f + 0.3f * std::sin(animTime * 1.8f + st.animPhase + 1.5f);
                    sf::CircleShape shadow(22.f * shadowScale, 20);
                    shadow.setScale({ 1.8f,0.35f });
                    shadow.setOrigin({ 22.f * shadowScale,22.f * shadowScale });
                    shadow.setPosition({ np.x,np.y + 30.f });
                    shadow.setFillColor(sf::Color(0, 0, 0, 60));
                    window.draw(shadow);
                }

                for (int s = 1; s < (int)tr.steps.size(); s++) {
                    auto& a = tr.steps[s - 1]; auto& b = tr.steps[s];
                    float bobA = std::sin(animTime * 1.8f + a.animPhase) * 6.f;
                    float bobB = std::sin(animTime * 1.8f + b.animPhase) * 6.f;
                    sf::Vector2f p0 = project3D(a.treeX, a.treeY, bobA);
                    sf::Vector2f p3 = project3D(b.treeX, b.treeY, bobB);
                    sf::Vector2f p1 = { p0.x + (p3.x - p0.x) * 0.3f, p0.y + (p3.y - p0.y) * 0.5f };
                    sf::Vector2f p2 = { p3.x - (p3.x - p0.x) * 0.3f, p3.y - (p3.y - p0.y) * 0.5f };
                    bool aDone = a.completed;
                    sf::Color base = aDone ? tcol : sf::Color(45, 55, 75);
                    drawBezierBranch(window, p0, p1, p2, p3, sf::Color(base.r, base.g, base.b, 40), 14, 24);
                    drawBezierBranch(window, p0, p1, p2, p3, sf::Color(base.r, base.g, base.b, 90), 6, 24);
                    drawBezierBranch(window, p0, p1, p2, p3, sf::Color(base.r, base.g, base.b, 200), 2, 24);
                    if (aDone) {
                        float pulse = std::fmod(animTime * 0.6f + (float)s * 0.3f, 1.f);
                        float u = 1.f - pulse, t2 = pulse;
                        sf::Vector2f pp = u * u * u * p0 + 3 * u * u * t2 * p1 + 3 * u * t2 * t2 * p2 + t2 * t2 * t2 * p3;
                        for (int g = 3; g >= 1; g--) {
                            sf::CircleShape orb(5.f + (float)g * 2.f);
                            orb.setOrigin({ 5.f + (float)g * 2.f,5.f + (float)g * 2.f });
                            orb.setPosition(pp);
                            orb.setFillColor(sf::Color(tcol.r, tcol.g, tcol.b, (uint8_t)(60 * (4 - g))));
                            window.draw(orb);
                        }
                        sf::CircleShape orb(4); orb.setOrigin({ 4,4 }); orb.setPosition(pp);
                        orb.setFillColor(sf::Color::White); window.draw(orb);
                    }
                }

                for (int s = 0; s < (int)tr.steps.size(); s++) {
                    auto& st = tr.steps[s];
                    bool prevDone = (s == 0) || (tr.steps[s - 1].completed);
                    bool hov = (hoveredNode == s);
                    float bob = std::sin(animTime * 1.8f + st.animPhase) * 6.f;
                    float pulse = 0.5f + 0.5f * std::sin(animTime * 3.f + st.animPhase);
                    sf::Vector2f npos = project3D(st.treeX, st.treeY, bob);
                    float R = hov && prevDone ? 34.f : 28.f;

                    if (prevDone) {
                        int glowLayers = hov ? 5 : 3;
                        for (int g = glowLayers; g >= 1; g--) {
                            float gr = R + (float)g * 7.f;
                            sf::CircleShape glow(gr);
                            glow.setOrigin({ gr,gr }); glow.setPosition(npos);
                            uint8_t galpha = (uint8_t)((hov ? 35 : 18) * (glowLayers + 1 - g) * pulse);
                            sf::Color gc = st.completed ? C_DONE_BD : (hov ? tcol : sf::Color(tcol.r, tcol.g, tcol.b, 50));
                            glow.setFillColor(sf::Color(gc.r, gc.g, gc.b, galpha));
                            window.draw(glow);
                        }
                    }

                    {
                        float depth3d = 8.f * (hov ? 1.3f : 1.f);
                        sf::Color sideCol = st.completed ? sf::Color(0, 80, 50) :
                            (!prevDone ? sf::Color(18, 25, 40) :
                                sf::Color((uint8_t)(tcol.r * 0.35f), (uint8_t)(tcol.g * 0.35f), (uint8_t)(tcol.b * 0.35f)));
                        sf::CircleShape bot(R - 2.f, 32);
                        bot.setScale({ 1.f,0.35f });
                        bot.setOrigin({ R - 2.f,R - 2.f });
                        bot.setPosition({ npos.x,npos.y + depth3d });
                        bot.setFillColor(sideCol);
                        window.draw(bot);
                        sf::RectangleShape sideL({ 3.f,depth3d });
                        sideL.setPosition({ npos.x - R + 2.f,npos.y });
                        sideL.setFillColor(sideCol); window.draw(sideL);
                        sf::RectangleShape sideR({ 3.f,depth3d });
                        sideR.setPosition({ npos.x + R - 5.f,npos.y });
                        sideR.setFillColor(sideCol); window.draw(sideR);
                    }

                    sf::Color nc = st.completed ? sf::Color((uint8_t)(C_DONE.r * 0.7f), (uint8_t)(C_DONE.g * 0.7f), (uint8_t)(C_DONE.b * 0.7f))
                        : (!prevDone ? C_LOCKED : (hov ? sf::Color(0, 70, 120) : C_PANEL2));
                    sf::Color bc = st.completed ? C_DONE_BD
                        : (!prevDone ? C_LOCKED_BD : (hov ? tcol : sf::Color(tcol.r, tcol.g, tcol.b, 120)));
                    sf::CircleShape circ(R, 48);
                    circ.setOrigin({ R,R }); circ.setPosition(npos);
                    circ.setFillColor(nc);
                    circ.setOutlineThickness(hov ? 3.f : 2.f);
                    circ.setOutlineColor(bc);
                    window.draw(circ);

                    if (prevDone) {
                        sf::CircleShape shine(R * 0.55f, 32);
                        shine.setOrigin({ R * 0.55f,R * 0.55f });
                        shine.setPosition({ npos.x - R * 0.28f, npos.y - R * 0.28f });
                        shine.setFillColor(sf::Color(255, 255, 255, (uint8_t)(hov ? 55 : 30)));
                        window.draw(shine);
                    }

                    if (hov && prevDone && !st.completed) {
                        int orbitCount = 8;
                        for (int o = 0; o < orbitCount; o++) {
                            float angle = animTime * 2.5f + (float)o * (6.2832f / orbitCount);
                            sf::Vector2f opos = { npos.x + std::cos(angle) * (R + 12.f),
                                               npos.y + std::sin(angle) * (R + 12.f) * 0.4f };
                            float osize = 2.5f + 1.5f * std::sin(animTime * 4.f + (float)o);
                            sf::CircleShape orb(osize); orb.setOrigin({ osize,osize });
                            orb.setPosition(opos);
                            orb.setFillColor(sf::Color(tcol.r, tcol.g, tcol.b, 180));
                            window.draw(orb);
                        }
                    }

                    if (st.completed) {
                        int starCount = 6;
                        for (int o = 0; o < starCount; o++) {
                            float angle = animTime * 1.2f + (float)o * (6.2832f / starCount);
                            sf::Vector2f opos = { npos.x + std::cos(angle) * (R + 10.f),
                                               npos.y + std::sin(angle) * (R + 10.f) * 0.38f };
                            float osize = 3.f;
                            sf::CircleShape orb(osize, 4); orb.setOrigin({ osize,osize });
                            orb.setPosition(opos);
                            orb.setFillColor(C_GOLD);
                            orb.setRotation(sf::degrees(animTime * 120.f));
                            window.draw(orb);
                        }
                    }

                    if (st.completed) {
                        sf::Text ck(font, "OK", 15);
                        auto ckb = ck.getLocalBounds(); ck.setOrigin({ ckb.size.x / 2, ckb.size.y / 2 });
                        ck.setPosition(npos); ck.setFillColor(C_DONE_BD); window.draw(ck);
                    }
                    else {
                        sf::Text num(font, std::to_string(s + 1), 18);
                        auto nb = num.getLocalBounds(); num.setOrigin({ nb.size.x / 2, nb.size.y / 2 });
                        num.setPosition(npos);
                        num.setFillColor(prevDone ? sf::Color::White : C_TEXT_DIM);
                        window.draw(num);
                    }

                    {
                        sf::Text lbl(font, st.title, 13);
                        auto lb2 = lbl.getLocalBounds();
                        float cardW = lb2.size.x + 20.f;
                        float cardH = 24.f;
                        float lx = st.treeX + (s % 2 == 0 ? -24.f - cardW : 32.f);
                        float ly = npos.y - cardH / 2.f - 2.f;
                        sf::RectangleShape cardSh({ cardW,cardH });
                        cardSh.setPosition({ lx + 3.f,ly + 3.f });
                        cardSh.setFillColor(sf::Color(0, 0, 0, 80));
                        window.draw(cardSh);
                        sf::RectangleShape card({ cardW,cardH });
                        card.setPosition({ lx,ly });
                        sf::Color cardFill = st.completed ? sf::Color(0, 60, 40, 220) :
                            (!prevDone ? sf::Color(20, 28, 44, 200) : sf::Color(10, 30, 55, 220));
                        card.setFillColor(cardFill);
                        card.setOutlineThickness(1.f);
                        card.setOutlineColor(st.completed ? C_DONE_BD : (prevDone ? sf::Color(tcol.r, tcol.g, tcol.b, 150) : C_BORDER));
                        window.draw(card);
                        sf::RectangleShape cshine({ cardW,cardH * 0.4f });
                        cshine.setPosition({ lx,ly });
                        cshine.setFillColor(sf::Color(255, 255, 255, prevDone ? 12 : 5));
                        window.draw(cshine);
                        lbl.setPosition({ lx + 10.f,ly + 4.f });
                        lbl.setFillColor(st.completed ? C_DONE_BD : (prevDone ? sf::Color::White : C_TEXT_DIM));
                        window.draw(lbl);
                        float connX = (s % 2 == 0) ? lx + cardW : lx;
                        drawThickLine(window, { connX,ly + cardH / 2.f }, { npos.x + (s % 2 == 0 ? -R : R),npos.y },
                            sf::Color(tcol.r, tcol.g, tcol.b, prevDone ? 80 : 30), 1.f);
                    }

                    if (!st.ytLink.empty() && prevDone && !st.completed) {
                        sf::RectangleShape ytbg({ 28,16 });
                        ytbg.setPosition({ npos.x + R - 6.f,npos.y - R - 10.f });
                        ytbg.setFillColor(sf::Color(180, 20, 20, 220));
                        window.draw(ytbg);
                        sf::Text yt(font, "YT", 10);
                        yt.setPosition({ npos.x + R - 3.f,npos.y - R - 10.f });
                        yt.setFillColor(sf::Color::White); window.draw(yt);
                    }

                    if (hov && prevDone) {
                        float tx = npos.x, ty = npos.y - R - 55.f;
                        sf::RectangleShape tip({ 220,42 });
                        tip.setOrigin({ 110,0 }); tip.setPosition({ tx,ty });
                        tip.setFillColor(sf::Color(8, 15, 30, 230));
                        tip.setOutlineThickness(1.5f); tip.setOutlineColor(tcol);
                        window.draw(tip);
                        sf::Text tiptxt(font, st.completed ? "COMPLETED - Click to retry" :
                            st.linkWatched ? "Click to retake quiz" : "Click to learn!", 12);
                        auto ttb = tiptxt.getLocalBounds(); tiptxt.setOrigin({ ttb.size.x / 2, ttb.size.y / 2 });
                        tiptxt.setPosition({ tx,ty + 20 }); tiptxt.setFillColor(tcol); window.draw(tiptxt);
                    }
                }

                if (tr.bossUnlocked) {
                    float bpulse = 0.5f + 0.5f * std::sin(animTime * 4.f);
                    bool hb = sf::FloatRect({ rpx + rpw / 2 - 130,730 }, { 260,48 }).contains(m);
                    for (int g = 3; g >= 1; g--) {
                        sf::RectangleShape bg2({ 260.f + (float)g * 8,48.f + (float)g * 8 });
                        bg2.setOrigin({ 130.f + (float)g * 4,24.f + (float)g * 4 });
                        bg2.setPosition({ rpx + rpw / 2,754 });
                        bg2.setFillColor(sf::Color(C_BOSS.r, C_BOSS.g, C_BOSS.b, (uint8_t)(25 * (4 - g) * bpulse)));
                        window.draw(bg2);
                    }
                    drawButton(window, font, { rpx + rpw / 2 - 130,730 }, { 260,48 }, "  BOSS QUIZ  ", C_BOSS, hb);
                }
            }

            // Quiz overlay
            if (quizActive && sel != -1 && activeStep != -1 && !showProfile && !showLeaderboard) {
                sf::RectangleShape dim({ rpw,rph }); dim.setPosition({ rpx,rpy });
                dim.setFillColor(sf::Color(0, 0, 0, 180)); window.draw(dim);
                float cx = rpx + rpw / 2;
                sf::Color qcol = bossMode ? C_BOSS : C_PRIMARY;

                sf::Text mode(font, bossMode ? "  BOSS QUIZ MODE" : "QUIZ", 18);
                auto mb2 = mode.getLocalBounds(); mode.setOrigin({ mb2.size.x / 2, mb2.size.y / 2 });
                mode.setPosition({ cx,110 }); mode.setFillColor(qcol); window.draw(mode);

                if (bossMode) {
                    sf::Text bc2(font, "Q " + std::to_string(bossQCount + 1) + "/10   Correct: " + std::to_string(bossCorrect), 15);
                    auto bcb = bc2.getLocalBounds(); bc2.setOrigin({ bcb.size.x / 2, bcb.size.y / 2 });
                    bc2.setPosition({ cx,145 }); bc2.setFillColor(C_GOLD); window.draw(bc2);
                }
                else {
                    auto& st = tracks[sel].steps[activeStep];
                    sf::Text prog(font, "Correct: " + std::to_string(st.correctAnswers) + "/3  Asked: " + std::to_string(st.questionsAsked), 15);
                    auto pb2 = prog.getLocalBounds(); prog.setOrigin({ pb2.size.x / 2, pb2.size.y / 2 });
                    prog.setPosition({ cx,145 }); prog.setFillColor(C_GOLD); window.draw(prog);
                }

                {
                    float maxT = bossMode ? 20.f : 30.f;
                    float tw = 700 * (questionTimer / maxT);
                    sf::RectangleShape tbg({ 700,12 }); tbg.setPosition({ cx - 350,165 });
                    tbg.setFillColor(sf::Color(30, 40, 60)); window.draw(tbg);
                    sf::Color tc2 = (questionTimer > 10 ? C_ACCENT : (questionTimer > 5 ? C_WATCH : C_DANGER));
                    sf::RectangleShape tfill({ tw,12 }); tfill.setPosition({ cx - 350,165 });
                    tfill.setFillColor(tc2); window.draw(tfill);
                    sf::Text tt(font, std::to_string((int)questionTimer) + "s", 14);
                    tt.setPosition({ cx + 358,162 }); tt.setFillColor(tc2); window.draw(tt);
                }

                {
                    std::string qtxt = currentShuffled.txt;
                    sf::Text q(font, qtxt, 20);
                    q.setPosition({ cx - 340,210 });
                    q.setFillColor(sf::Color::White);
                    while (q.getLocalBounds().size.x > 680) {
                        size_t mid = qtxt.size() / 2;
                        size_t sp = qtxt.rfind(' ', mid);
                        if (sp == std::string::npos) break;
                        qtxt = qtxt.substr(0, sp) + "\n" + qtxt.substr(sp + 1);
                        q.setString(qtxt);
                    }
                    window.draw(q);
                }

                if (hintUsed) {
                    sf::Text ht(font, "Hint: " + currentShuffled.hint, 15);
                    auto htb = ht.getLocalBounds(); ht.setOrigin({ htb.size.x / 2, htb.size.y / 2 });
                    ht.setPosition({ cx,395 }); ht.setFillColor(C_WATCH); window.draw(ht);
                }

                const sf::Color ansColors[4] = {
                    sf::Color(0,90,180), sf::Color(0,130,80),
                    sf::Color(160,80,0), sf::Color(130,0,130)
                };
                for (int a = 0; a < 4; a++) {
                    sf::Vector2f ap = { cx - 220 + (float)(a % 2) * 240,(float)(a / 2) * 72 + 480 };
                    bool hov = sf::FloatRect(ap, { 220,58 }).contains(m);
                    if (showResult) {
                        sf::Color rc2;
                        if (a == currentShuffled.correctDisplayIdx) rc2 = C_DONE;
                        else if (!lastCorrect) rc2 = C_DANGER;
                        else rc2 = ansColors[a];
                        drawButton(window, font, ap, { 220,58 }, currentShuffled.displayOpts[a], rc2, false);
                    }
                    else {
                        drawButton(window, font, ap, { 220,58 }, currentShuffled.displayOpts[a], ansColors[a], hov);
                    }
                }

                if (showResult) {
                    sf::Text res(font, lastCorrect ? "CORRECT! +XP" : "WRONG!", 30);
                    auto rb2 = res.getLocalBounds(); res.setOrigin({ rb2.size.x / 2, rb2.size.y / 2 });
                    res.setPosition({ cx,430 }); res.setFillColor(lastCorrect ? C_ACCENT : C_DANGER);
                    window.draw(res);
                }

                if (!hintUsed && !showResult) {
                    bool hh = sf::FloatRect({ rpx + rpw - 160,745 }, { 150,38 }).contains(m);
                    drawButton(window, font, { rpx + rpw - 160,745 }, { 150,38 }, "HINT (-5 XP)", C_WATCH, hh);
                }
            }

            // Quiz done screen
            if (quizDone && !showProfile && !showLeaderboard) {
                sf::RectangleShape dim({ rpw,rph }); dim.setPosition({ rpx,rpy });
                dim.setFillColor(sf::Color(0, 0, 0, 200)); window.draw(dim);
                float cx = rpx + rpw / 2;

                if (bossWon) {
                    sf::Text bt(font, "BOSS DEFEATED!", 36);
                    auto bb = bt.getLocalBounds(); bt.setOrigin({ bb.size.x / 2, bb.size.y / 2 });
                    bt.setPosition({ cx,280 }); bt.setFillColor(C_BOSS); window.draw(bt);
                    sf::Text bs(font, "Score: " + std::to_string(bossCorrect) + "/10 | +200 XP", 22);
                    auto bsb = bs.getLocalBounds(); bs.setOrigin({ bsb.size.x / 2, bsb.size.y / 2 });
                    bs.setPosition({ cx,340 }); bs.setFillColor(C_GOLD); window.draw(bs);
                }
                else {
                    sf::Text dt2(font, "STEP COMPLETE!", 36);
                    auto db = dt2.getLocalBounds(); dt2.setOrigin({ db.size.x / 2, db.size.y / 2 });
                    dt2.setPosition({ cx,280 }); dt2.setFillColor(C_ACCENT); window.draw(dt2);
                    sf::Text xpt(font, "XP Gained this session: +" + std::to_string(xpGained), 20);
                    auto xb = xpt.getLocalBounds(); xpt.setOrigin({ xb.size.x / 2, xb.size.y / 2 });
                    xpt.setPosition({ cx,340 }); xpt.setFillColor(C_GOLD); window.draw(xpt);
                }

                if (sel != -1 && tracks[sel].bossUnlocked) {
                    bool hb = sf::FloatRect({ cx - 160,520 }, { 320,55 }).contains(m);
                    drawButton(window, font, { cx - 160,520 }, { 320,55 }, "ENTER BOSS QUIZ", C_BOSS, hb);
                }
                bool hb = sf::FloatRect({ cx - 120,590 }, { 240,50 }).contains(m);
                drawButton(window, font, { cx - 120,590 }, { 240,50 }, "Back to Roadmap", C_PRIMARY, hb);
            }

            // Profile overlay
            if (showProfile) {
                sf::RectangleShape overlay({ 1280,820 });
                overlay.setFillColor(sf::Color(0, 0, 0, 200)); window.draw(overlay);
                float px = 170, py = 80, pw = 940, ph = 660;
                drawFancyRect(window, { px,py }, { pw,ph }, C_PANEL, C_VIOLET, 2);

                sf::Text ptitle(font, "STUDENT PROFILE", 26);
                ptitle.setPosition({ px + 20,py + 15 }); ptitle.setFillColor(C_VIOLET); window.draw(ptitle);

                sf::Color xc = sf::FloatRect({ px + pw - 50,py + 8 }, { 40,40 }).contains(m) ? C_DANGER : sf::Color(180, 30, 30);
                drawButton(window, font, { px + pw - 50,py + 8 }, { 40,40 }, "X", xc, sf::FloatRect({ px + pw - 50,py + 8 }, { 40,40 }).contains(m));

                drawThickLine(window, { px + 10,py + 60 }, { px + pw - 10,py + 60 }, C_BORDER, 1);

                sf::Text info(font, "Name: " + sName + "   |   ID: " + sID + "   |   Year: " + sYear + "   |   " + sUniv, 16);
                info.setPosition({ px + 20,py + 72 }); info.setFillColor(sf::Color::White); window.draw(info);
                sf::Text xpinfo(font, "Total XP: " + std::to_string(xp) + "   |   Streak: " + std::to_string(streak) + " days", 16);
                xpinfo.setPosition({ px + 20,py + 100 }); xpinfo.setFillColor(C_GOLD); window.draw(xpinfo);

                int totalDone = 0, totalSteps = 0;
                for (auto& tr : tracks) { for (auto& st : tr.steps) { totalSteps++; if (st.completed)totalDone++; } }
                float overallPct = (totalSteps > 0) ? (float)totalDone / totalSteps : 0;
                drawProgressRing(window, { px + pw - 80,py + 160 }, 55, overallPct, C_PRIMARY, animTime);
                sf::Text op(font, std::to_string(totalDone) + "/" + std::to_string(totalSteps), 16);
                auto opb = op.getLocalBounds(); op.setOrigin({ opb.size.x / 2, opb.size.y / 2 });
                op.setPosition({ px + pw - 80,py + 160 }); op.setFillColor(sf::Color::White); window.draw(op);

                drawThickLine(window, { px + 10,py + 130 }, { px + pw - 160,py + 130 }, C_BORDER, 1);

                sf::Text aht(font, "ACHIEVEMENTS", 16);
                aht.setPosition({ px + 20,py + 140 }); aht.setFillColor(C_GOLD); window.draw(aht);

                for (int i = 0; i < (int)achievements.size(); i++) {
                    float ax = px + 20 + (float)(i % 5) * 182;
                    float ay = py + 170 + (float)(i / 5) * 130;
                    sf::Color ac = achievements[i].unlocked ? achievements[i].color : sf::Color(35, 45, 65);
                    drawFancyRect(window, { ax,ay }, { 175,115 }, ac, achievements[i].unlocked ? sf::Color::White : C_BORDER);
                    sf::Text icon(font, achievements[i].icon, 20);
                    icon.setPosition({ ax + 8,ay + 8 }); icon.setFillColor(sf::Color::White); window.draw(icon);
                    sf::Text at2(font, achievements[i].title, 13);
                    at2.setPosition({ ax + 8,ay + 40 }); at2.setFillColor(sf::Color::White); window.draw(at2);
                    sf::Text ad(font, achievements[i].desc, 10);
                    ad.setPosition({ ax + 8,ay + 62 }); ad.setFillColor(sf::Color(200, 220, 240)); window.draw(ad);
                    sf::Text au(font, achievements[i].unlocked ? "UNLOCKED" : "LOCKED", 11);
                    au.setPosition({ ax + 8,ay + 95 }); au.setFillColor(achievements[i].unlocked ? C_ACCENT : C_TEXT_DIM);
                    window.draw(au);
                }
            }

            // Leaderboard overlay
            if (showLeaderboard) {
                sf::RectangleShape overlay({ 1280,820 });
                overlay.setFillColor(sf::Color(0, 0, 0, 200)); window.draw(overlay);
                float px = 300, py = 80, pw = 680, ph = 660;
                drawFancyRect(window, { px,py }, { pw,ph }, C_PANEL, C_GOLD, 2);

                sf::Text lt(font, "TOP 10 LEADERBOARD", 24);
                lt.setPosition({ px + 20,py + 15 }); lt.setFillColor(C_GOLD); window.draw(lt);

                sf::Color xc = sf::FloatRect({ px + pw - 50,py + 8 }, { 40,40 }).contains(m) ? C_DANGER : sf::Color(180, 30, 30);
                drawButton(window, font, { px + pw - 50,py + 8 }, { 40,40 }, "X", xc, sf::FloatRect({ px + pw - 50,py + 8 }, { 40,40 }).contains(m));

                drawThickLine(window, { px + 10,py + 58 }, { px + pw - 10,py + 58 }, C_BORDER, 1);

                auto lb = loadLeaderboard();
                for (int i = 0; i < (int)lb.size() && i < 10; i++) {
                    float ly = py + 70 + (float)i * 55;
                    sf::Color rc = i == 0 ? C_GOLD : i == 1 ? C_TEXT_DIM : i == 2 ? sf::Color(180, 100, 40) : C_PANEL2;
                    drawFancyRect(window, { px + 20,ly }, { pw - 40,48 }, rc, i == 0 ? C_GOLD : C_BORDER);
                    sf::Text rank(font, std::to_string(i + 1) + ".", 18);
                    rank.setPosition({ px + 30,ly + 12 }); rank.setFillColor(sf::Color::White); window.draw(rank);
                    sf::Text nm(font, lb[i].name, 17);
                    nm.setPosition({ px + 70,ly + 14 }); nm.setFillColor(sf::Color::White); window.draw(nm);
                    sf::Text xpt(font, std::to_string(lb[i].xp) + " XP", 16);
                    xpt.setPosition({ px + pw - 160,ly + 14 }); xpt.setFillColor(C_GOLD); window.draw(xpt);
                    sf::Text st2(font, "Streak: " + std::to_string(lb[i].streak), 13);
                    st2.setPosition({ px + pw - 260,ly + 18 }); st2.setFillColor(sf::Color(255, 160, 0)); window.draw(st2);
                }

                if (lb.empty()) {
                    sf::Text empty(font, "No entries yet. Complete steps to appear here!", 18);
                    auto eb = empty.getLocalBounds(); empty.setOrigin({ eb.size.x / 2, eb.size.y / 2 });
                    empty.setPosition({ px + pw / 2,py + ph / 2 }); empty.setFillColor(C_TEXT_DIM); window.draw(empty);
                }
            }
        } // end stage == 4

        // Confetti
        for (auto& c : confetti) {
            float alpha = c.life / c.maxLife;
            sf::RectangleShape r({ c.size,c.size }); r.setPosition(c.pos); r.setRotation(sf::degrees(c.rot));
            r.setFillColor(sf::Color(c.color.r, c.color.g, c.color.b, (uint8_t)(255 * alpha)));
            window.draw(r);
        }

        // Float texts
        for (auto& ft : floatTexts) {
            float alpha = ft.life / ft.maxLife;
            sf::Text t(font, ft.txt, 18);
            auto tb2 = t.getLocalBounds(); t.setOrigin({ tb2.size.x / 2, tb2.size.y / 2 });
            t.setPosition(ft.pos);
            t.setFillColor(sf::Color(ft.color.r, ft.color.g, ft.color.b, (uint8_t)(255 * alpha)));
            window.draw(t);
        }

        if (isTransitioning) window.draw(fadeRect);
        window.display();

    } // end main loop

    // Save on exit
    if (!sName.empty() && !sID.empty())
        saveProgress(sName, sID, sUniv, sYear, xp, streak, tracks);

    return 0;
}