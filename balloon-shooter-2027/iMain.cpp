// Balloon Shooter, made with iGraphics.
//
// iGraphics.h  the original library, not changed
// iSmooth.h    extra iGraphics-style functions for sharp pictures, round boxes and nicer text
// game.cpp     the rules: moving, hitting, combos, scores
// iMain.cpp    this file: drawing, mouse and keyboard

#include "game.h"
#include "iGraphics.h"
#include "iSmooth.h"
#include <mmsystem.h>

#define screenwidth 1200
#define screenheight 600
#define MIDDLE 600

// pictures: the first four are the normal balloons, in the same order as the colours in game.h
enum { RED, BLUE, GREEN, YELLOW, SHOOTER, GOLD, BOMB, AMMO, ARMOUR, CRACKED, CLOCK, SKY, PICTURES };
const char *pictureFiles[PICTURES] = { "r.png", "b.png", "g.png", "y.png", "pro.png", "gold.png", "bomb.png",
                                       "ammo.png", "armour.png", "cracked.png", "slow.png", "sky.jpg" };
int pic[PICTURES];
int titleFont, bodyFont;

Game game(L"scores.txt");
double seconds = 0;                                 // time since the game opened, for things that bob and sway

// where the picture sits inside the window, in real pixels
int viewX = 0, viewY = 0, viewW = screenwidth, viewH = screenheight;

// ---------------------------------------------------------------- colours

void cream(double a = 1)  { iSetColorA(255, 255, 204, a); }
void sand(double a = 1)   { iSetColorA(249, 231, 159, a); }
void ink()                { iSetColorA(26, 16, 40, 1); }
void plum(double a = 1)   { iSetColorA(42, 23, 70, a); }
void violet(double a = 1) { iSetColorA(67, 36, 107, a); }

// burst colours: red, blue, green, yellow, gold, bomb, ammo, armour, clock
void burstColor(int colour, double a)
{
    static int c[][3] = { {255,74,64}, {92,184,255}, {63,213,82}, {255,233,74}, {255,194,26}, {255,110,40}, {60,220,210}, {190,200,214}, {190,130,255} };
    iSetColorA(c[colour][0], c[colour][1], c[colour][2], a);
}

// ---------------------------------------------------------------- buttons

enum Action { GO_HOME, GO_START, GO_HELP, GO_CREDITS, GO_SCORES, LEVEL_1, LEVEL_2, PAUSE, RESUME, SAVE, SOUND, FULLSCREEN, QUIT };
enum Style { MAIN, PLAIN, SIDE, CARD };

// The same list is used for drawing and for clicking, so a button's position is only written once.
struct Button { double x, y, w, h; const char *text; Action action; Style style; };
int hoverButton = -1, pressedButton = -1, chosenButton = -1;

std::vector<Button> buttonList()
{
    switch(game.screen)
    {
    case Screen::Start: return {
        { 495, 250, 210, 50, "Play now", GO_HOME, MAIN },
        { 495, 186, 210, 50, "Instructions", GO_HELP, PLAIN },
        { 495, 122, 210, 50, "Credits", GO_CREDITS, PLAIN },
        { 495,  58, 210, 50, "Quit", QUIT, PLAIN } };
    case Screen::Home: return {
        { 290, 210, 302, 230, "Level 1", LEVEL_1, CARD },
        { 608, 210, 302, 230, "Level 2", LEVEL_2, CARD },
        { 290, 140, 302, 50, "Scores", GO_SCORES, PLAIN },
        { 608, 140, 302, 50, "Back to start", GO_START, PLAIN } };
    case Screen::Help:
    case Screen::Credits: return {
        { 495, 64, 210, 50, "Back to start", GO_START, MAIN } };
    case Screen::Play: return {
        { 1036, 538, 148, 44, "Pause", PAUSE, SIDE },
        { 1036,  22, 148, 44, game.sound ? "Sound on" : "Sound off", SOUND, SIDE } };
    case Screen::Paused: return {
        { 495, 280, 210, 50, "Resume", RESUME, MAIN },
        { 495, 216, 210, 50, "Full screen", FULLSCREEN, PLAIN },
        { 495, 152, 210, 50, "Quit to levels", GO_HOME, PLAIN } };
    case Screen::Over: return {
        { 430, 140, 200, 50, "Save score", SAVE, MAIN },
        { 646, 140, 124, 50, "Skip", GO_HOME, PLAIN } };
    case Screen::Scores: return {
        { 495, 40, 210, 50, "Back to levels", GO_HOME, MAIN } };
    }
    return {};
}

HWND gameWindow() { return WindowFromDC(wglGetCurrentDC()); }

void toggleFullscreen()
{
    static WINDOWPLACEMENT before = { sizeof(WINDOWPLACEMENT) };
    HWND w = gameWindow();
    LONG style = GetWindowLong(w, GWL_STYLE);
    if(style & WS_CAPTION)
    {
        MONITORINFO m = { sizeof(MONITORINFO) };
        GetWindowPlacement(w, &before);
        GetMonitorInfo(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &m);
        SetWindowLong(w, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
        SetWindowPos(w, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left,
                     m.rcMonitor.bottom - m.rcMonitor.top, SWP_FRAMECHANGED);
    }
    else
    {
        SetWindowLong(w, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(w, &before);
        SetWindowPos(w, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
}

void doAction(Action action)
{
    hoverButton = pressedButton = chosenButton = -1;
    switch(action)
    {
    case GO_HOME:    game.show(Screen::Home); break;
    case GO_START:   game.show(Screen::Start); break;
    case GO_HELP:    game.show(Screen::Help); break;
    case GO_CREDITS: game.show(Screen::Credits); break;
    case GO_SCORES:  game.show(Screen::Scores); break;
    case LEVEL_1:    game.startLevel(1); break;
    case LEVEL_2:    game.startLevel(2); break;
    case PAUSE:      game.show(Screen::Paused); break;
    case RESUME:     game.show(Screen::Play); break;
    case SAVE:       game.saveScore(); break;
    case SOUND:      game.sound = !game.sound; break;
    case FULLSCREEN: toggleFullscreen(); break;
    case QUIT:       exit(0);
    }
}

// ---------------------------------------------------------------- drawing

void heading(const char *text, double y, double size)
{
    violet();
    iFancyText(titleFont, MIDDLE, y - size * 0.06, size, text, 0);
    cream();
    iFancyText(titleFont, MIDDLE, y, size, text, 0);
}

// Every picture is 50 wide. Balloons are 56 high and the shooter is 92 high.
void sprite(int which, double x, double y, double size = 1, double tilt = 0)
{
    double w = 50 * size, h = (which == SHOOTER ? 92 : 56) * size;
    iRotate(x + w / 2, y + h / 2, tilt);
    iPicture(pic[which], x, y, w, h);
    iUnRotate();
}

void drawButton(const Button &b, bool hover, bool pressed, bool chosen)
{
    static int face[][3] = { {255,81,69}, {204,255,204}, {133,193,233}, {67,36,107} };
    static int edge[][3] = { {161,29,34}, {127,181,134}, {75,138,179}, {34,16,60} };
    int *f = face[b.style], *e = edge[b.style];
    double y = b.y + (pressed ? -4 : hover ? 2 : 0), mid = b.x + b.w / 2;
    if(chosen)
    {
        iSetColorA(255, 255, 255, 1);
        iRoundBox(b.x - 5, y - 9, b.w + 10, b.h + 14, 16);
        ink();
        iRoundBox(b.x - 2, y - 6, b.w + 4, b.h + 8, 14);
    }
    if(!pressed) { iSetColorA(e[0], e[1], e[2], 1); iRoundBox(b.x, y - 4, b.w, b.h, 12); }
    iSetColorA(f[0], f[1], f[2], 1);
    iRoundBox(b.x, y, b.w, b.h, 12);
    if(hover) { iSetColorA(255, 255, 255, 0.11); iRoundBox(b.x, y, b.w, b.h, 12); }

    if(b.style != CARD)
    {
        ink();
        iFancyText(bodyFont, mid, y + b.h / 2 - 7, 20, b.text, 0);
        return;
    }
    char line[60];
    int level = b.action == LEVEL_2 ? 2 : 1, best = game.best(level);
    if(level == 1) sprite(YELLOW, mid - 46, y + 112, 1.85);
    else { sprite(BLUE, mid - 98, y + 112, 1.85); sprite(GREEN, mid + 4, y + 112, 1.85); }
    cream();
    iFancyText(titleFont, mid, y + 76, 32, b.text, 0);
    sprintf(line, level == 1 ? "1 balloon, %d bullets" : "2 faster balloons, %d bullets", levelInfo(level).bullets);
    iFancyText(bodyFont, mid, y + 49, 17, line, 0);
    if(best < 0) sprintf(line, "Not played yet"); else sprintf(line, "Best %d", best);
    sand();
    iFancyText(bodyFont, mid, y + 22, 17, line, 0);
}

void drawBalloon(const Balloon &b)
{
    int which = b.colour;
    if(b.kind == Kind::Gold) which = GOLD;
    if(b.kind == Kind::Bomb) which = BOMB;
    if(b.kind == Kind::Ammo) which = AMMO;
    if(b.kind == Kind::Armour) which = b.cracked ? CRACKED : ARMOUR;
    if(b.kind == Kind::Slow) which = CLOCK;
    double size = balloonSize(b.kind);
    sprite(which, b.x + 25 * (1 - size), b.y, size, -4 * sin(seconds * 2.2 + b.x));
}

void drawParticle(const Particle &p)
{
    double t = p.age / p.life, alpha = 1 - t * t, y = screenheight - p.y;
    burstColor(p.colour, alpha);
    if(p.type == EffectType::Ring) iSmoothRing(p.x, y, 18 + 34 * t, 5 * (1 - t));
    else if(p.type == EffectType::Shard)
    {
        iRotate(p.x, y, -p.turn);
        iPicturePart(iDisc(), p.x - p.size, y - p.size * 0.45, p.size * 2, p.size * 0.9, 0, 0, 1, 1);
        iUnRotate();
    }
    else
    {
        std::string text(p.text.begin(), p.text.end());
        double rise = 50 * (1 - pow(1 - t, 3));
        if(p.colour != 5) cream(alpha);
        iFancyText(titleFont, p.x > 890 ? 890 : p.x, y + rise > 530 ? 530 : y + rise, 30, text.c_str(), 0);
    }
}

void drawField()
{
    if(game.slowLeft > 0)                           // purple tint and a bar that runs out
    {
        double strength = game.slowLeft > 0.5 ? 1 : game.slowLeft * 2;
        iSetColorA(150, 90, 255, 0.24 * strength);
        iFilledRectangle(0, 0, FIELD_W, screenheight);
        cream(strength);
        iFancyText(titleFont, FIELD_W / 2, 571, 20, "Slow motion", 0);
        iSetColorA(255, 255, 255, 0.43);
        iRoundBox(FIELD_W / 2 - 110, 554, 220, 8, 4);
        burstColor(8, 1);
        if(game.slowLeft > 0.2) iRoundBox(FIELD_W / 2 - 110, 554, 220 * game.slowLeft / SLOW_SECONDS, 8, 4);
    }

    glPushMatrix();
    glTranslatef(sin(seconds * 95) * 9 * game.shake, cos(seconds * 78) * 7 * game.shake, 0);    // a bomb shakes the screen
    for(const Bullet &b : game.bullets)
    {
        double tail = b.x - 46 > SHOOTER_X + 50 ? b.x - 46 : SHOOTER_X + 50;
        iSetColorA(b.r, b.g, b.b, 0.35);
        iRoundBox(tail - 3, b.y - 3, b.x - tail + 6, 6, 3);
        iSetColorA(b.r, b.g, b.b, 1);
        iSmoothCircle(b.x, b.y, 5);
    }
    for(const Balloon &b : game.balloons) drawBalloon(b);

    sprite(SHOOTER, SHOOTER_X - game.recoil * 7, game.shooterY, 1, game.shooterSpeed / SHOOTER_SPEED * 3.4);
    if(game.recoil > 0.35)                          // the flash at the end of the gun
    {
        double cx = SHOOTER_X + 54, cy = game.shooterY + 55;
        iSetColorA(255, 243, 168, 1);
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for(int i = 0; i <= 10; i++)
        {
            double a = i * 0.628318, d = game.recoil * (i % 2 ? 6 : 15);
            glVertex2f(cx + d * cos(a), cy + d * sin(a));
        }
        glEnd();
    }
    for(const Particle &p : game.effects) drawParticle(p);
    glPopMatrix();
}

void drawPanel()
{
    static int heat[][3] = { {148,139,137}, {249,231,159}, {255,176,60}, {255,104,84} };
    char s[20];
    const double mid = FIELD_W + 90;
    plum();
    iFilledRectangle(FIELD_W, 0, screenwidth - FIELD_W, screenheight);
    cream();
    iFancyText(bodyFont, mid, 482, 19, "Points", 0);
    iFancyText(bodyFont, mid, 350, 19, "Bullets", 0);
    iFancyText(bodyFont, mid, 152, 19, "Combo", 0);
    sand();
    sprintf(s, "%d", game.points);
    iFancyText(titleFont, mid, 430, 56, s, 0);
    sprintf(s, "%d", game.bulletsLeft);
    iFancyText(titleFont, mid, 298, 56, s, 0);
    int slots = levelInfo(game.level).bullets;
    if(game.bulletsLeft > slots) slots = game.bulletsLeft;
    for(int i = 0; i < slots && i < 30; i++)
    {
        sand(i < game.bulletsLeft ? 1 : 0.18);
        iRoundBox(1036 + i % 10 * 15, 253 - i / 10 * 22, 11, 17, 3);
    }
    int c = game.combo();
    sprintf(s, "x%d", c);
    iSetColor(heat[c - 1][0], heat[c - 1][1], heat[c - 1][2]);
    iFancyText(titleFont, mid, 98, 28 + c * 7, s, 0);
}

void drawStart()
{
    static double spot[][3] = { {GREEN,742,481}, {YELLOW,1034,475}, {RED,866,355}, {BLUE,1058,319}, {YELLOW,772,221}, {GREEN,970,163}, {BLUE,756,57}, {RED,984,45} };
    for(int i = 0; i < 8; i++) sprite((int)spot[i][0], spot[i][1], spot[i][2] + 7 * sin(seconds * 1.5 + i), 1.3);
    sprite(SHOOTER, 60, 62, 4);
    heading("Balloon", 438, 88);
    heading("Shooter", 350, 88);
}

void drawHelp()
{
    heading("Instructions", 514, 54);
    plum(0.85);
    iRoundBox(110, 140, 400, 340, 16);
    iRoundBox(530, 140, 560, 340, 16);
    sand();
    iFancyText(titleFont, 136, 438, 26, "Controls");
    iFancyText(titleFont, 136, 256, 26, "Combos");
    iFancyText(titleFont, 556, 438, 26, "Balloons");
    cream();
    const char *keys[][2] = { {"Up / Down","move"}, {"Enter / Space","shoot"}, {"P / Esc","pause"}, {"F11","full screen"} };
    for(int i = 0; i < 4; i++)
    {
        iFancyText(bodyFont, 136, 402 - i * 30, 19, keys[i][0]);
        iFancyText(bodyFont, 300, 402 - i * 30, 19, keys[i][1]);
    }
    iFancyText(bodyFont, 136, 222, 19, "Hits in a row are worth x2, x3,");
    iFancyText(bodyFont, 136, 196, 19, "then x4. A miss or a bomb");
    iFancyText(bodyFont, 136, 170, 19, "takes you back to x1.");

    int pictures[] = { BLUE, GOLD, ARMOUR, CLOCK, AMMO, BOMB };
    char line[6][80];
    sprintf(line[0], "Normal: %d points", POINTS_NORMAL);
    sprintf(line[1], "Gold: small and fast, %d points", POINTS_GOLD);
    sprintf(line[2], "Armoured: takes two hits, %d points", POINTS_ARMOUR);
    sprintf(line[3], "Clock: slows the balloons for %d seconds", (int)SLOW_SECONDS);
    sprintf(line[4], "Ammo: %d extra bullets", AMMO_BONUS);
    sprintf(line[5], "Bomb: don't shoot it! Costs %d points", BOMB_PENALTY);
    for(int i = 0; i < 6; i++)
    {
        sprite(pictures[i], 556, 381 - i * 46, 0.76);
        cream();
        iFancyText(bodyFont, 612, 397 - i * 46, 19, line[i]);
    }
}

void drawCredits()
{
    heading("Credits", 470, 58);
    plum(0.85);
    iRoundBox(280, 185, 640, 240, 16);
    sand();
    iFancyText(titleFont, MIDDLE, 358, 34, "Anika Morshed", 0);
    cream();
    iFancyText(bodyFont, MIDDLE, 310, 21, "First made with iGraphics in 2023.", 0);
    iFancyText(bodyFont, MIDDLE, 274, 21, "Supervisor: Pritom Saha Arko", 0);
    iFancyText(bodyFont, MIDDLE, 238, 21, "Improved with Claude Code in 2027, still in iGraphics.", 0);
}

void drawOver()
{
    char s[120];
    sprintf(s, "You scored %d", game.points);
    heading(s, 426, 64);
    int n = sprintf(s, "%d %s popped.", game.popped, game.popped == 1 ? "balloon" : "balloons");
    if(game.bestStreak > 1) n += sprintf(s + n, " Longest streak: %d.", game.bestStreak);
    if(game.points > 0 && game.points > game.best(game.level)) sprintf(s + n, " Best yet on level %d!", game.level);
    cream();
    iFancyText(bodyFont, MIDDLE, 378, 21, s, 0);
    iFancyText(bodyFont, 430, 322, 19, "Your name");
    iSetColorA(255, 255, 255, 1);
    iRoundBox(427, 253, 346, 58, 14);
    cream();
    iRoundBox(430, 256, 340, 52, 12);
    std::string name(game.name.begin(), game.name.end());
    double size = 22;                               // a long name shrinks to fit the box
    while(size > 12 && iTextWidth(bodyFont, size, name.c_str()) > 300) size -= 0.5;
    ink();
    iFancyText(bodyFont, 446, 275, size, name.c_str());
    if(fmod(seconds, 1) < 0.55) iFilledRectangle(448 + iTextWidth(bodyFont, size, name.c_str()), 270, 2, 24);
    sand();
    iFancyText(bodyFont, 430, 222, 18, std::string(game.hint.begin(), game.hint.end()).c_str());
}

void drawScores()
{
    char s[60];
    heading("High scores", 512, 54);
    cream();
    if(game.scores.empty()) iFancyText(bodyFont, MIDDLE, 340, 21, "No scores yet. Play a level to set the first one.", 0);
    for(int i = 0; i < (int)game.scores.size(); i++)
    {
        const Score &score = game.scores[i];
        double y = 442 - i * 36, size = 19;
        if(i % 2 == 0) { violet(0.75); iRoundBox(340, y, 520, 34, 8); }
        std::string name(score.name.begin(), score.name.end());
        while(size > 11 && iTextWidth(bodyFont, size, name.c_str()) > 270) size -= 0.5;
        cream();
        sprintf(s, "%d.", i + 1);
        iFancyText(bodyFont, 354, y + 11, 19, s);
        iFancyText(bodyFont, 394, y + 11, size, name.c_str());
        sprintf(s, "Level %d", score.level);
        iFancyText(bodyFont, 750, y + 11, 16, s, 1);
        sand();
        sprintf(s, "%d", score.points);
        iFancyText(bodyFont, 844, y + 11, 19, s, 1);
    }
    sand();
    iFancyText(bodyFont, MIDDLE, 100, 17, std::string(game.hint.begin(), game.hint.end()).c_str(), 0);
}

// ---------------------------------------------------------------- window

// Keeps the 2:1 shape when the window changes size, with dark bars if it doesn't fit.
void windowResized(int w, int h)
{
    if(w < 1 || h < 1) return;
    iScreenWidth = w;
    iScreenHeight = h;                              // iGraphics uses this to turn the mouse position the right way up
    viewW = w < h * 2 ? w : h * 2;
    viewH = viewW / 2;
    viewX = (w - viewW) / 2;
    viewY = (h - viewH) / 2;
    glViewport(viewX, viewY, viewW, viewH);
    glScissor(viewX, viewY, viewW, viewH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, screenwidth, 0, screenheight, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

void specialKeyReleased(int key, int, int)
{
    if(key == GLUT_KEY_UP) game.up = false;
    if(key == GLUT_KEY_DOWN) game.down = false;
}

int buttonAt(int mx, int my)
{
    double x = (mx - viewX) * (double)screenwidth / viewW, y = (my - viewY) * (double)screenheight / viewH;
    std::vector<Button> list = buttonList();
    for(int i = 0; i < (int)list.size(); i++)
        if(x >= list[i].x && x <= list[i].x + list[i].w && y >= list[i].y && y <= list[i].y + list[i].h) return i;
    return -1;
}

void mouseHover(int mx, int my) { hoverButton = buttonAt(mx, iScreenHeight - my); }

// Runs ten times a second: pauses if you switch to another window, and rests while minimised.
void checkWindow()
{
    static bool wasActive = false;
    HWND w = gameWindow();
    if(!w) return;
    bool active = GetForegroundWindow() == w;
    if(wasActive && !active && game.screen == Screen::Play) doAction(PAUSE);
    wasActive = active;
    glutIdleFunc(IsIconic(w) ? NULL : animFF);
}

void playPop() { if(game.sound) PlaySoundA("assets/pop.wav", NULL, SND_ASYNC | SND_FILENAME | SND_NODEFAULT); }

// iInitialize() never returns, so this runs at the start of the first iDraw().
void setup()
{
    iSmoothSetup();
    for(int i = 0; i < PICTURES; i++) pic[i] = iLoadPicture((std::string("assets/") + pictureFiles[i]).c_str());
    titleFont = iLoadFont("assets/font_title");
    bodyFont = iLoadFont("assets/font_body");

    glutReshapeFunc(windowResized);
    glutSpecialUpFunc(specialKeyReleased);
    glutPassiveMotionFunc(mouseHover);
    windowResized(glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));

    // draw once per screen refresh, which makes movement smooth
    typedef BOOL (WINAPI *SwapInterval)(int);
    SwapInterval swapInterval = (SwapInterval)(void *)wglGetProcAddress("wglSwapIntervalEXT");
    if(swapInterval) swapInterval(1);

    HWND w = gameWindow();
    HICON icon = LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(1));
    SendMessage(w, WM_SETICON, ICON_BIG, (LPARAM)icon);
    SendMessage(w, WM_SETICON, ICON_SMALL, (LPARAM)icon);
    iSetTimer(100, checkWindow);
}

// ---------------------------------------------------------------- iGraphics functions

void iDraw()
{
    static bool ready = false;
    static LARGE_INTEGER rate, last;
    if(!ready)
    {
        ready = true;
        setup();
        QueryPerformanceFrequency(&rate);
        QueryPerformanceCounter(&last);
    }

    // Move everything by the time that really passed, so the speed is the same on every computer.
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    double dt = (double)(now.QuadPart - last.QuadPart) / rate.QuadPart;
    last = now;
    if(dt > 0.05) dt = 0.05;
    seconds += dt;
    game.update(dt);

    glDisable(GL_SCISSOR_TEST);
    iClear();
    glEnable(GL_SCISSOR_TEST);
    iPicture(pic[SKY], 0, 0, screenwidth, screenheight);

    switch(game.screen)
    {
    case Screen::Start:   drawStart(); break;
    case Screen::Home:    heading("Choose a level", 476, 58); break;
    case Screen::Help:    drawHelp(); break;
    case Screen::Credits: drawCredits(); break;
    case Screen::Over:    drawOver(); break;
    case Screen::Scores:  drawScores(); break;
    case Screen::Play:    drawField(); drawPanel(); break;
    case Screen::Paused:
        drawField();
        drawPanel();
        iSetColorA(21, 12, 36, 0.84);
        iFilledRectangle(0, 0, screenwidth, screenheight);
        heading("Paused", 374, 64);
        break;
    }

    std::vector<Button> list = buttonList();
    for(int i = 0; i < (int)list.size(); i++) drawButton(list[i], i == hoverButton, i == hoverButton && i == pressedButton, i == chosenButton);

    // Holding Enter shouldn't fire like a machine gun, but holding Backspace should work.
    glutIgnoreKeyRepeat(game.screen != Screen::Over);
}

void iMouseMove(int mx, int my)
{
    hoverButton = buttonAt(mx, my);
}

void iMouse(int button, int state, int mx, int my)
{
    if(button != GLUT_LEFT_BUTTON) return;
    hoverButton = buttonAt(mx, my);
    if(state == GLUT_DOWN) pressedButton = hoverButton;
    else
    {
        int hit = pressedButton == hoverButton ? hoverButton : -1;
        pressedButton = -1;
        if(hit >= 0) doAction(buttonList()[hit].action);
    }
}

void chooseButton(int step)
{
    int count = buttonList().size();
    if(chosenButton < 0) chosenButton = step > 0 ? 0 : count - 1;
    else chosenButton = (chosenButton + step + count) % count;
}

void iKeyboard(unsigned char key)
{
    bool pauseKey = key == 'p' || key == 'P' || key == 27;
    if(game.screen == Screen::Play)
    {
        if(key == '\r' || key == ' ') game.shoot();
        if(pauseKey) doAction(PAUSE);
    }
    else if(game.screen == Screen::Paused && pauseKey) doAction(RESUME);
    else if(key == '\t') chooseButton(1);
    else if(key == '\r') doAction(buttonList()[chosenButton < 0 ? 0 : chosenButton].action);
    else if(key < 127) game.typeLetter(key);        // only does something on the "Your name" screen
}

void iSpecialKeyboard(unsigned char key)
{
    if(key == GLUT_KEY_F11) { toggleFullscreen(); return; }
    if(game.screen == Screen::Play)
    {
        if(key == GLUT_KEY_UP) game.up = true;
        if(key == GLUT_KEY_DOWN) game.down = true;
    }
    else if(key == GLUT_KEY_UP || key == GLUT_KEY_LEFT) chooseButton(-1);
    else if(key == GLUT_KEY_DOWN || key == GLUT_KEY_RIGHT) chooseButton(1);
}

int main()
{
    // Work from the game's own folder, so double-clicking it finds the assets.
    char path[1000];
    GetModuleFileNameA(NULL, path, sizeof path);
    *strrchr(path, '\\') = '\0';
    SetCurrentDirectoryA(path);

    // Without this, Windows stretches the picture and blurs it.
    typedef BOOL (WINAPI *DpiAware)();
    DpiAware dpiAware = (DpiAware)(void *)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDPIAware");
    if(dpiAware) dpiAware();

    srand(time(NULL));
    game.onPop = playPop;

    // open at about 85% of the screen
    int w = GetSystemMetrics(SM_CXSCREEN) * 85 / 100, h = GetSystemMetrics(SM_CYSCREEN) * 80 / 100;
    if(w > h * 2) w = h * 2;
    iInitialize(w, w / 2, (char *)"Balloon Shooter");
    return 0;
}
