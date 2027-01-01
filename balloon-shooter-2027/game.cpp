#include "game.h"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

static const Level LEVELS[] = {
    { 15, { { 800, 0, 143, 0, Kind::Normal, false } } },
    { 25, { { 700, 0, 171, 0, Kind::Normal, false }, { 800, 0, 229, 0, Kind::Normal, false } } },
};
const Level& levelInfo(int level) { return LEVELS[level == 2 ? 1 : 0]; }

static float randomUpTo(float top) { return top * rand() / RAND_MAX; }
static float clamp(float v, float low, float high) { return std::max(low, std::min(high, v)); }
static std::wstring withSign(int n) { wchar_t s[16]; wsprintfW(s, n < 0 ? L"%d" : L"+%d", n); return s; }

float balloonSize(Kind kind) { return kind == Kind::Gold ? 0.72f : 1; }
static float speedOf(Kind kind) { return kind == Kind::Gold ? 1.45f : kind == Kind::Bomb ? 1.5f : 1; }

// How often each kind appears, out of 100.
static Kind randomKind() {
    int n = rand() % 100;
    if (n < 12) return Kind::Gold;
    if (n < 26) return Kind::Bomb;
    if (n < 34) return Kind::Ammo;
    if (n < 43) return Kind::Armour;
    if (n < 52) return Kind::Slow;
    return Kind::Normal;
}

void Game::sendToBottom(Balloon& b) {
    Kind before = b.kind;
    b.y = -60;
    b.colour = rand() % 4;
    b.cracked = false;
    b.kind = randomKind();
    // Never the same special twice running, and never two bombs on screen.
    if (b.kind == before) b.kind = Kind::Normal;
    for (const Balloon& other : balloons)
        if (&other != &b && other.kind == Kind::Bomb && b.kind == Kind::Bomb) b.kind = Kind::Normal;
}

int Game::combo() const { return std::min(streak + 1, MAX_COMBO); }

Game::Game(const std::wstring& scoreFile) : file(scoreFile) { loadScores(); }

void Game::show(Screen next) {
    screen = next;
    screenTime = 0;
    up = down = false;
    shooterSpeed = 0;
    hint.clear();
}

void Game::startLevel(int which) {
    level = which == 2 ? 2 : 1;
    points = streak = bestStreak = popped = 0;
    slowLeft = shake = 0;
    bulletsLeft = levelInfo(level).bullets;
    shooterY = 300;
    recoil = 0;
    endTimer = 0.7f;
    bullets.clear();
    effects.clear();
    balloons = levelInfo(level).balloons;
    for (Balloon& b : balloons) { b.y = -60; b.colour = rand() % 4; }   // a round always opens with normal balloons
    show(Screen::Play);
}

void Game::shoot() {
    if (screen != Screen::Play || bulletsLeft <= 0) return;
    bulletsLeft--;
    recoil = 1;
    bullets.push_back({ SHOOTER_X + 50, shooterY + 55, rand() % 255, rand() % 255, rand() % 255 });
}

void Game::update(float dt) {
    screenTime += dt;
    if (screen != Screen::Play) return;

    // Ease towards the wanted speed, so the shooter glides instead of jumping.
    float wanted = (up - down) * SHOOTER_SPEED;
    shooterSpeed += (wanted - shooterSpeed) * (1 - std::exp(-18 * dt));
    shooterY += shooterSpeed * dt;
    if (shooterY < 0 || shooterY > SHOOTER_MAX) { shooterY = clamp(shooterY, 0, SHOOTER_MAX); shooterSpeed = 0; }
    recoil *= std::exp(-14 * dt);

    shake *= std::exp(-7 * dt);
    slowLeft = std::max(0.f, slowLeft - dt);

    // Slow motion only slows the balloons. You and your bullets keep full speed.
    float pace = slowLeft > 0 ? SLOW_AMOUNT : 1;
    for (Balloon& b : balloons) {
        b.y += b.speed * speedOf(b.kind) * pace * dt;
        if (b.y > VIEW_H) sendToBottom(b);
    }

    for (size_t i = 0; i < bullets.size();) {
        Bullet& shot = bullets[i];
        float from = shot.x;
        shot.x += BULLET_SPEED * dt;
        bool gone = shot.x > FIELD_W + 10;
        if (gone) streak = 0;                                   // a miss ends the combo
        for (Balloon& b : balloons) {
            // Test the whole path since the last frame, so a fast bullet can't skip a balloon.
            float size = balloonSize(b.kind), left = b.x + 25 * (1 - size);
            if (shot.x >= left && from <= left + 40 * size && shot.y > b.y && shot.y < b.y + 50 * size) {
                hit(b);
                gone = true;
                break;
            }
        }
        if (gone) bullets.erase(bullets.begin() + i); else i++;
    }

    for (Particle& e : effects) {
        e.age += dt;
        if (e.type != EffectType::Shard) continue;
        e.vy += 520 * dt;
        e.x += e.vx * dt;
        e.y += e.vy * dt;
        e.turn += 500 * dt;
    }
    effects.erase(std::remove_if(effects.begin(), effects.end(), [](const Particle& e) { return e.age >= e.life; }), effects.end());

    // The last bullet gets to land before the round ends.
    if (bulletsLeft == 0 && bullets.empty() && (endTimer -= dt) <= 0) show(Screen::Over);
    if (bulletsLeft > 0) endTimer = 0.7f;
}

void Game::hit(Balloon& b) {
    if (onPop) onPop();
    if (b.kind == Kind::Bomb) {
        points = std::max(0, points - BOMB_PENALTY);
        streak = 0;
        shake = 1;
        burst(b, withSign(-BOMB_PENALTY), 26);
        sendToBottom(b);
        return;
    }
    if (b.kind == Kind::Armour && !b.cracked) {                 // the first hit only cracks it
        b.cracked = true;
        burst(b, L"Crack!", 5);
        return;
    }
    int value = b.kind == Kind::Gold ? POINTS_GOLD : b.kind == Kind::Armour ? POINTS_ARMOUR : POINTS_NORMAL;
    value *= combo();
    points += value;
    popped++;
    streak++;
    bestStreak = std::max(bestStreak, streak);

    std::wstring label = withSign(value);
    if (b.kind == Kind::Ammo) { bulletsLeft += AMMO_BONUS; label += L"  " + withSign(AMMO_BONUS) + L" bullets"; }
    if (b.kind == Kind::Slow) { slowLeft = SLOW_SECONDS; label += L"  Slow!"; }
    burst(b, label, b.kind == Kind::Gold ? 26 : 16);
    sendToBottom(b);
}

void Game::burst(const Balloon& b, const std::wstring& label, int shards) {
    float x = b.x + 26, y = VIEW_H - b.y - 30;
    // Colours 0 to 3 are the normal balloons, then one for each special kind.
    int colour = b.kind == Kind::Normal ? b.colour : 3 + (int)b.kind;
    effects.push_back({ EffectType::Label, x, y, 0, 0, 0, 0, 0, 1.0f, colour, label });
    effects.push_back({ EffectType::Ring, x, y, 0, 0, 0, 0, 0, 0.3f, colour, L"" });
    for (int i = 0; i < shards; i++) {
        float angle = i / (float)shards * 6.2832f + randomUpTo(0.4f), push = 120 + randomUpTo(220);
        effects.push_back({ EffectType::Shard, x, y, std::cos(angle) * push, std::sin(angle) * push,
                            3 + randomUpTo(5), angle * 57.3f, 0, 0.45f + randomUpTo(0.3f), colour, L"" });
    }
}

// ---------- Names and scores ----------

void Game::typeLetter(wchar_t c) {
    if (screen != Screen::Over) return;
    if (c == L'\b') { if (!name.empty()) name.pop_back(); }
    else if (c < 32 || c == 127) return;                        // Enter, Esc and so on are not letters
    else if (name.size() < MAX_NAME) name += c;
    hint.clear();
}

int Game::best(int which) const {
    int top = -1;
    for (const Score& s : scores) if (s.level == which) top = std::max(top, s.points);
    return top;
}

static void sortAndTrim(std::vector<Score>& scores) {
    std::stable_sort(scores.begin(), scores.end(), [](const Score& a, const Score& b) { return a.points > b.points; });
    if (scores.size() > MAX_SCORES) scores.resize(MAX_SCORES);
}

// Each line of the file is: points, level, name. The name is last, so it can contain spaces.
// Lines that make no sense are skipped, so a damaged file can't crash the game.
void Game::loadScores() {
    FILE* f = _wfopen(file.c_str(), L"rb");
    if (!f) return;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        int points, level, nameAt = 0;
        if (sscanf(line, "%d %d %n", &points, &level, &nameAt) < 2 || !nameAt) continue;
        if (points < 0 || level < 1 || level > 2) continue;
        wchar_t wide[256];
        int n = MultiByteToWideChar(CP_UTF8, 0, line + nameAt, -1, wide, 256);
        std::wstring who = n ? wide : L"";
        while (!who.empty() && who.back() < 32) who.pop_back();
        if (who.size() > MAX_NAME) who.resize(MAX_NAME);
        if (who.empty()) continue;
        scores.push_back({ who, points, level });
    }
    fclose(f);
    sortAndTrim(scores);
}

void Game::saveScore() {
    if (screen != Screen::Over || screenTime < 0.6f) return;    // ignore Enter taps left over from the game
    size_t a = name.find_first_not_of(L' ');
    if (a == std::wstring::npos) { hint = L"Type a name to save your score."; return; }
    name = name.substr(a, name.find_last_not_of(L' ') - a + 1);
    scores.push_back({ name, points, level });
    sortAndTrim(scores);

    FILE* f = _wfopen(file.c_str(), L"wb");
    bool saved = f != nullptr;
    if (f) {
        for (const Score& s : scores) {
            char text[128] = "";
            WideCharToMultiByte(CP_UTF8, 0, s.name.c_str(), -1, text, sizeof text, nullptr, nullptr);
            fprintf(f, "%d %d %s\n", s.points, s.level, text);
        }
        saved = !ferror(f);
        if (fclose(f) != 0) saved = false;
    }
    show(Screen::Scores);
    if (!saved) hint = L"Your score could not be written to scores.txt.";
}
