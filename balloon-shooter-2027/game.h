// Balloon Shooter: the rules of the game. Nothing in here draws or opens windows.
#pragma once
#include <string>
#include <vector>

// The whole game area is 1200 x 600: 1020 of sky plus a 180 wide side panel.
// Like iGraphics, heights in the game rules count UP from the bottom.
const float VIEW_W = 1200, VIEW_H = 600, FIELD_W = 1020;
const float SHOOTER_X = 170, SHOOTER_SPEED = 430, SHOOTER_MAX = 515;
const float BULLET_SPEED = 1300;

// Easy things to change:
const int POINTS_NORMAL = 10, POINTS_GOLD = 50, POINTS_ARMOUR = 30, BOMB_PENALTY = 20;
const int AMMO_BONUS = 3, MAX_COMBO = 4;
const float SLOW_SECONDS = 4, SLOW_AMOUNT = 0.4f;               // balloons move at 40% speed in slow motion
const size_t MAX_NAME = 20, MAX_SCORES = 10;

enum class Screen { Start, Home, Help, Credits, Play, Paused, Over, Scores };

enum class Kind { Normal, Gold, Bomb, Ammo, Armour, Slow };
struct Balloon { float x, y, speed; int colour; Kind kind; bool cracked; };   // colour: 0 red, 1 blue, 2 green, 3 yellow
float balloonSize(Kind kind);                                   // 1 is full size

struct Bullet  { float x, y; int r, g, b; };
struct Level   { int bullets; std::vector<Balloon> balloons; };
struct Score   { std::wstring name; int points, level; };
enum class EffectType { Shard, Ring, Label };
struct Particle { EffectType type; float x, y, vx, vy, size, turn, age, life; int colour; std::wstring text; };

const Level& levelInfo(int level);                              // level is 1 or 2

class Game {
public:
    Screen screen = Screen::Start;
    int level = 1, points = 0, bulletsLeft = 15;
    int streak = 0, bestStreak = 0, popped = 0;                 // streak is hits in a row
    float slowLeft = 0, shake = 0;                              // slow motion seconds left; screen shake from 1 to 0
    float shooterY = 300, shooterSpeed = 0, recoil = 0;
    bool up = false, down = false, sound = true;
    std::vector<Balloon> balloons;
    std::vector<Bullet> bullets;
    std::vector<Particle> effects;
    std::wstring name, hint;                                    // used on the "You scored" screen
    std::vector<Score> scores;                                  // best first, at most MAX_SCORES
    void (*onPop)() = nullptr;                                  // called when a balloon pops

    explicit Game(const std::wstring& scoreFile);
    void show(Screen next);
    void startLevel(int which);
    void shoot();
    void update(float dt);                                      // dt is seconds since the last frame
    void typeLetter(wchar_t c);
    void saveScore();
    int combo() const;                                          // what the next balloon is multiplied by: 1 to MAX_COMBO
    int best(int which) const;                                  // -1 if that level has no score yet

private:
    std::wstring file;
    float endTimer = 0, screenTime = 0;
    void loadScores();
    void sendToBottom(Balloon& b);
    void hit(Balloon& b);
    void burst(const Balloon& b, const std::wstring& label, int shards);
};
