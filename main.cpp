/*
 * ============================================================================
 *  NEON TANK ARENA — 2D OpenGL / freeglut Game Project
 * ============================================================================
 *  Course:   Computer Graphics (C++ with OpenGL & freeglut/GLUT)
 *  Pipeline: Fixed-Function OpenGL (glBegin / glEnd, gluOrtho2D, Double Buffer)
 *  Window:   800 x 600 (Fixed Size)
 *
 *  TEAM DIVISION (Section 8 — Mandatory Requirements):
 *    - Student 1: Requirements 1 & 2 (Drawing Shapes & Colors, Object Movement & Animation)
 *    - Student 2: Requirements 3 & 4 (Keyboard Control, Obstacles & Collision Detection)
 *    - Student 3: Requirements 5, 6, 7 & 8 (Display Text, Score System, Game States, Complete Game)
 *    - Bonus:     Non-blocking Sound Effects (Windows Beep API, no external libraries)
 *
 *  CONTROLS:
 *    - W / S or UP / DOWN    : Move tank forward / backward
 *    - A / D or LEFT / RIGHT : Rotate tank left / right
 *    - SPACE                 : Fire bouncing laser bolt (also Start from Menu)
 *    - ENTER                 : Start game (Menu) / Restart (Game Over)
 *    - P                     : Pause / Resume during gameplay
 *    - R                     : Restart game (Game Over / Paused)
 *    - M                     : Toggle Sound ON / OFF
 *    - ESC                   : Return to Menu (from Pause/Game Over) or Exit (from Menu)
 * ============================================================================
 */

#ifdef _WIN32
    #include <windows.h>
#endif

#ifdef __APPLE__
    #include <GLUT/glut.h>
#else
    #include <GL/glut.h>
#endif

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

// ============================================================================
//  CONSTANTS & SHARED DATA STRUCTURES
// ============================================================================

const int WINDOW_WIDTH  = 800;
const int WINDOW_HEIGHT = 600;
const int HUD_HEIGHT    = 52;       // Top bar reserved for Score, Wave, Lives
const float PI          = 3.14159265f;
const float DEG_TO_RAD  = PI / 180.0f;
const int TIMER_MS      = 16;       // ~60 FPS

// Game States (Student 3 — Requirement 7)
enum GameState {
    STATE_MENU,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAME_OVER
};

// Player Tank
struct Tank {
    float x, y;
    float angle;            // Degrees (0 = facing right)
    float radius;
    float speed;
    float turnSpeed;
    float treadOffset;      // For animated tank treads
    float recoil;           // Barrel kickback animation on shot
    int fireCooldown;       // Frames until next shot
    int invulnTimer;        // Invulnerability frames after taking damage
};

// Bouncing Laser Bolt
struct Laser {
    float x, y;
    float vx, vy;
    float radius;
    int bouncesLeft;        // Can bounce off arena walls & obstacles!
    bool hasBounced;        // Awards Ricochet Bonus if true
    bool active;
};

// Enemy Drone
struct Drone {
    float x, y;
    float vx, vy;
    float radius;
    float rotAngle;         // Spinning animation angle
    int hp;
    int maxHp;
    bool isHeavy;           // Heavy drones appear from Wave 2+ (2 HP)
    bool active;
};

// Collectible Energy Orb
struct EnergyOrb {
    float x, y;
    float radius;
    float pulsePhase;
    bool active;
};

// Rectangular Obstacle Wall
struct Obstacle {
    float x, y;             // Bottom-left corner
    float w, h;
};

// Explosion Particle
struct Particle {
    float x, y;
    float vx, vy;
    float r, g, b;
    float size;
    int life;
    int maxLife;
};

// Floating Score Popup Text
struct FloatingText {
    float x, y;
    std::string text;
    float r, g, b;
    int life;
};

// ============================================================================
//  GLOBAL GAME STATE VARIABLES
// ============================================================================

GameState currentState = STATE_MENU;

Tank player;
std::vector<Laser> lasers;
std::vector<Drone> drones;
std::vector<EnergyOrb> orbs;
std::vector<Obstacle> obstacles;
std::vector<Particle> particles;
std::vector<FloatingText> popups;

// Keyboard state arrays (Student 2 — Requirement 3)
bool keyDown[256]        = { false };
bool specialKeyDown[256] = { false };

// Score & Progression (Student 3 — Requirement 6)
int score           = 0;
int highScore       = 0;
int lives           = 3;
int wave            = 1;
int dronesDestroyed = 0;

// Animation timers
float globalTime     = 0.0f;
float screenShake    = 0.0f;
int waveBannerTimer  = 0;
int orbSpawnTimer    = 240;

// Bonus: Sound Toggle
bool soundEnabled = true;

// ============================================================================
//  BONUS FEATURE: NON-BLOCKING SOUND EFFECTS (Windows API — No External Libs)
// ============================================================================

#ifdef _WIN32
struct SoundParams {
    DWORD freq;
    DWORD duration;
};

DWORD WINAPI playBeepThread(LPVOID param) {
    SoundParams* sp = (SoundParams*)param;
    Beep(sp->freq, sp->duration);
    delete sp;
    return 0;
}

void playSoundEffect(int freq, int durationMs) {
    if (!soundEnabled) return;
    SoundParams* sp = new SoundParams;
    sp->freq = (DWORD)freq;
    sp->duration = (DWORD)durationMs;
    HANDLE hThread = CreateThread(NULL, 0, playBeepThread, sp, 0, NULL);
    if (hThread) {
        CloseHandle(hThread);
    } else {
        delete sp;
    }
}
#else
void playSoundEffect(int freq, int durationMs) {
    (void)freq;
    (void)durationMs;
    // Sound uses Windows Beep API; safe no-op on non-Windows platforms.
}
#endif

// Forward declarations so sections can call each other cleanly
void resetGame();
void spawnWave(int waveNum);
void spawnExplosion(float x, float y, float r, float g, float b, int count);
void addFloatingText(float x, float y, const std::string& msg, float r, float g, float b);
void addScore(int points);

// ============================================================================
//  STUDENT 1: DRAWING SHAPES & COLORS (Req 1) + MOVEMENT & ANIMATION (Req 2)
// ============================================================================

// Helper: Draw a filled circle using GL_TRIANGLE_FAN
void drawFilledCircle(float cx, float cy, float radius, int segments) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segments; ++i) {
        float theta = 2.0f * PI * i / segments;
        glVertex2f(cx + radius * cosf(theta), cy + radius * sinf(theta));
    }
    glEnd();
}

// Helper: Draw a circle outline using GL_LINE_LOOP
void drawCircleOutline(float cx, float cy, float radius, int segments) {
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segments; ++i) {
        float theta = 2.0f * PI * i / segments;
        glVertex2f(cx + radius * cosf(theta), cy + radius * sinf(theta));
    }
    glEnd();
}

// Helper: Draw a heart icon for Lives HUD using GL_TRIANGLE_FAN & GL_TRIANGLES
void drawHeartIcon(float cx, float cy, float size, bool filled) {
    if (filled) {
        glColor3f(1.0f, 0.22f, 0.38f);
    } else {
        glColor3f(0.28f, 0.16f, 0.22f);
    }
    float r = size * 0.32f;
    drawFilledCircle(cx - r * 0.85f, cy + r * 0.5f, r, 14);
    drawFilledCircle(cx + r * 0.85f, cy + r * 0.5f, r, 14);
    glBegin(GL_TRIANGLES);
        glVertex2f(cx - size * 0.58f, cy + r * 0.25f);
        glVertex2f(cx + size * 0.58f, cy + r * 0.25f);
        glVertex2f(cx, cy - size * 0.65f);
    glEnd();
}

// Req 1: Draw animated neon cyber-grid background & arena borders
void drawArenaBackground() {
    float arenaTop = (float)(WINDOW_HEIGHT - HUD_HEIGHT);
    float pulse = 0.03f * sinf(globalTime * 2.5f);

    // Subtle dark-blue grid lines
    glLineWidth(1.0f);
    glColor3f(0.08f + pulse, 0.14f + pulse, 0.24f + pulse);
    glBegin(GL_LINES);
    for (int x = 40; x < WINDOW_WIDTH; x += 40) {
        glVertex2f((float)x, 0.0f);
        glVertex2f((float)x, arenaTop);
    }
    for (int y = 40; y < (int)arenaTop; y += 40) {
        glVertex2f(0.0f, (float)y);
        glVertex2f((float)WINDOW_WIDTH, (float)y);
    }
    glEnd();

    // Glowing arena boundary frame
    glLineWidth(3.0f);
    glColor3f(0.0f, 0.85f, 1.0f);
    glBegin(GL_LINE_LOOP);
        glVertex2f(6.0f, 6.0f);
        glVertex2f((float)WINDOW_WIDTH - 6.0f, 6.0f);
        glVertex2f((float)WINDOW_WIDTH - 6.0f, arenaTop - 6.0f);
        glVertex2f(6.0f, arenaTop - 6.0f);
    glEnd();
    glLineWidth(1.0f);
}

// Req 1: Draw geometric neon obstacle walls with bevels & hazard lines
void drawObstacles() {
    for (size_t i = 0; i < obstacles.size(); ++i) {
        const Obstacle& ob = obstacles[i];

        // Main dark metallic body
        glColor3f(0.11f, 0.17f, 0.28f);
        glBegin(GL_QUADS);
            glVertex2f(ob.x, ob.y);
            glVertex2f(ob.x + ob.w, ob.y);
            glVertex2f(ob.x + ob.w, ob.y + ob.h);
            glVertex2f(ob.x, ob.y + ob.h);
        glEnd();

        // Diagonal accent stripes inside obstacle
        glColor3f(0.16f, 0.28f, 0.45f);
        glBegin(GL_LINES);
            glVertex2f(ob.x + 4, ob.y + 4);
            glVertex2f(ob.x + ob.w - 4, ob.y + ob.h - 4);
            glVertex2f(ob.x + ob.w - 4, ob.y + 4);
            glVertex2f(ob.x + 4, ob.y + ob.h - 4);
        glEnd();

        // Bright cyan neon border
        glLineWidth(2.0f);
        glColor3f(0.0f, 0.85f, 0.95f);
        glBegin(GL_LINE_LOOP);
            glVertex2f(ob.x, ob.y);
            glVertex2f(ob.x + ob.w, ob.y);
            glVertex2f(ob.x + ob.w, ob.y + ob.h);
            glVertex2f(ob.x, ob.y + ob.h);
        glEnd();
        glLineWidth(1.0f);
    }
}

// Req 1 & 2: Draw Player Tank with animated treads, rotating turret & recoil
void drawPlayerTank(const Tank& t) {
    // Blink during invulnerability frames
    if (t.invulnTimer > 0 && (t.invulnTimer / 5) % 2 == 0) {
        return;
    }

    glPushMatrix();
    glTranslatef(t.x, t.y, 0.0f);
    glRotatef(t.angle, 0.0f, 0.0f, 1.0f);

    // Invulnerability shield ring
    if (t.invulnTimer > 0) {
        glColor3f(0.3f, 0.95f, 1.0f);
        glLineWidth(2.0f);
        drawCircleOutline(0.0f, 0.0f, t.radius + 9.0f, 24);
        glLineWidth(1.0f);
    }

    // Left & Right Tank Treads
    glColor3f(0.14f, 0.20f, 0.26f);
    glBegin(GL_QUADS);
        // Bottom tread
        glVertex2f(-18.0f, -16.0f); glVertex2f(18.0f, -16.0f);
        glVertex2f(18.0f, -10.0f);  glVertex2f(-18.0f, -10.0f);
        // Top tread
        glVertex2f(-18.0f, 10.0f);  glVertex2f(18.0f, 10.0f);
        glVertex2f(18.0f, 16.0f);   glVertex2f(-18.0f, 16.0f);
    glEnd();

    // Animated tread notches (shift as tank moves)
    glColor3f(0.0f, 0.75f, 0.65f);
    glBegin(GL_LINES);
    float shift = fmodf(t.treadOffset, 6.0f);
    if (shift < 0.0f) shift += 6.0f;
    for (float tx = -16.0f + shift; tx <= 16.0f; tx += 6.0f) {
        glVertex2f(tx, -16.0f); glVertex2f(tx, -10.0f);
        glVertex2f(tx, 10.0f);  glVertex2f(tx, 16.0f);
    }
    glEnd();

    // Main Tank Chassis
    glColor3f(0.05f, 0.55f, 0.48f);
    glBegin(GL_QUADS);
        glVertex2f(-16.0f, -11.0f);
        glVertex2f(16.0f, -11.0f);
        glVertex2f(16.0f, 11.0f);
        glVertex2f(-16.0f, 11.0f);
    glEnd();

    // Chassis neon outline
    glLineWidth(2.0f);
    glColor3f(0.1f, 1.0f, 0.85f);
    glBegin(GL_LINE_LOOP);
        glVertex2f(-16.0f, -11.0f);
        glVertex2f(16.0f, -11.0f);
        glVertex2f(16.0f, 11.0f);
        glVertex2f(-16.0f, 11.0f);
    glEnd();
    glLineWidth(1.0f);

    // Cannon Barrel (with recoil animation)
    float bx = -t.recoil;
    glColor3f(0.15f, 0.95f, 0.85f);
    glBegin(GL_QUADS);
        glVertex2f(4.0f + bx, -3.5f);
        glVertex2f(25.0f + bx, -3.5f);
        glVertex2f(25.0f + bx, 3.5f);
        glVertex2f(4.0f + bx, 3.5f);
    glEnd();

    // Muzzle tip glow
    glColor3f(0.85f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
        glVertex2f(23.0f + bx, -4.5f);
        glVertex2f(27.0f + bx, -4.5f);
        glVertex2f(27.0f + bx, 4.5f);
        glVertex2f(23.0f + bx, 4.5f);
    glEnd();

    // Octagonal Turret Dome
    glColor3f(0.08f, 0.72f, 0.65f);
    drawFilledCircle(0.0f, 0.0f, 9.0f, 8);
    glColor3f(0.5f, 1.0f, 0.95f);
    drawCircleOutline(0.0f, 0.0f, 9.0f, 8);

    // Glowing Energy Core in Center
    glColor3f(0.8f, 1.0f, 1.0f);
    drawFilledCircle(0.0f, 0.0f, 3.5f, 10);

    glPopMatrix();
}

// Req 1 & 2: Draw Animated Enemy Drones (Scout & Heavy)
void drawDrones() {
    for (size_t i = 0; i < drones.size(); ++i) {
        const Drone& d = drones[i];
        if (!d.active) continue;

        glPushMatrix();
        glTranslatef(d.x, d.y, 0.0f);
        glRotatef(d.rotAngle, 0.0f, 0.0f, 1.0f);

        if (d.isHeavy) {
            // Heavy Drone: Orange/Purple Armored Hexagon + Spinning Blades
            glColor3f(0.75f, 0.25f, 0.95f);
            glBegin(GL_TRIANGLES);
            for (int k = 0; k < 4; ++k) {
                float a = k * 90.0f * DEG_TO_RAD;
                glVertex2f(cosf(a) * (d.radius + 6.0f), sinf(a) * (d.radius + 6.0f));
                glVertex2f(cosf(a + 0.35f) * (d.radius - 2.0f), sinf(a + 0.35f) * (d.radius - 2.0f));
                glVertex2f(cosf(a - 0.35f) * (d.radius - 2.0f), sinf(a - 0.35f) * (d.radius - 2.0f));
            }
            glEnd();

            glColor3f(0.45f, 0.12f, 0.65f);
            drawFilledCircle(0.0f, 0.0f, d.radius, 6);

            glLineWidth(2.0f);
            glColor3f(1.0f, 0.45f, 0.95f);
            drawCircleOutline(0.0f, 0.0f, d.radius, 6);
            glLineWidth(1.0f);

            // Outer shield ring if still at full 2 HP
            if (d.hp > 1) {
                glColor3f(1.0f, 0.85f, 0.2f);
                drawCircleOutline(0.0f, 0.0f, d.radius + 4.0f, 16);
            }

            // Pulsing eye
            float eyeSize = 4.5f + 1.5f * sinf(globalTime * 8.0f);
            glColor3f(1.0f, 0.9f, 0.3f);
            drawFilledCircle(0.0f, 0.0f, eyeSize, 12);
        } else {
            // Scout Drone: Crimson Diamond + Rotating Outer Ring
            glColor3f(0.85f, 0.12f, 0.28f);
            glBegin(GL_POLYGON);
                glVertex2f(0.0f, d.radius);
                glVertex2f(d.radius, 0.0f);
                glVertex2f(0.0f, -d.radius);
                glVertex2f(-d.radius, 0.0f);
            glEnd();

            glLineWidth(2.0f);
            glColor3f(1.0f, 0.45f, 0.55f);
            glBegin(GL_LINE_LOOP);
                glVertex2f(0.0f, d.radius);
                glVertex2f(d.radius, 0.0f);
                glVertex2f(0.0f, -d.radius);
                glVertex2f(-d.radius, 0.0f);
            glEnd();
            glLineWidth(1.0f);

            // Inner glowing core
            float eyeSize = 4.0f + 1.2f * sinf(globalTime * 10.0f);
            glColor3f(1.0f, 0.95f, 0.6f);
            drawFilledCircle(0.0f, 0.0f, eyeSize, 10);
        }

        glPopMatrix();
    }
}

// Req 1 & 2: Draw Bouncing Laser Bolts
void drawLasers() {
    for (size_t i = 0; i < lasers.size(); ++i) {
        const Laser& l = lasers[i];
        if (!l.active) continue;

        // Color changes from Cyan to Bright Gold after bouncing off a wall!
        if (l.hasBounced) {
            glColor3f(1.0f, 0.85f, 0.15f);
        } else {
            glColor3f(0.15f, 0.95f, 1.0f);
        }
        drawFilledCircle(l.x, l.y, l.radius + 2.0f, 12);

        glColor3f(1.0f, 1.0f, 1.0f);
        drawFilledCircle(l.x, l.y, l.radius * 0.6f, 10);
    }
}

// Req 1 & 2: Draw Collectible Animated Energy Orbs
void drawEnergyOrbs() {
    for (size_t i = 0; i < orbs.size(); ++i) {
        const EnergyOrb& o = orbs[i];
        if (!o.active) continue;

        float pulse = 2.5f * sinf(globalTime * 5.0f + o.pulsePhase);

        glPushMatrix();
        glTranslatef(o.x, o.y, 0.0f);
        glRotatef(globalTime * 90.0f, 0.0f, 0.0f, 1.0f);

        // Pulsing halo ring
        glColor3f(0.2f, 1.0f, 0.45f);
        drawCircleOutline(0.0f, 0.0f, o.radius + 3.0f + pulse, 16);

        // Rotating green crystal
        glColor3f(0.15f, 0.9f, 0.45f);
        glBegin(GL_POLYGON);
            glVertex2f(0.0f, o.radius);
            glVertex2f(o.radius * 0.7f, 0.0f);
            glVertex2f(0.0f, -o.radius);
            glVertex2f(-o.radius * 0.7f, 0.0f);
        glEnd();

        glColor3f(0.85f, 1.0f, 0.9f);
        drawFilledCircle(0.0f, 0.0f, 3.0f, 8);

        glPopMatrix();
    }
}

// Req 1 & 2: Draw Explosion Particles
void drawParticles() {
    for (size_t i = 0; i < particles.size(); ++i) {
        const Particle& p = particles[i];
        float ratio = (float)p.life / (float)p.maxLife;
        glColor3f(p.r * ratio, p.g * ratio, p.b * ratio);
        float s = p.size * ratio;
        glBegin(GL_QUADS);
            glVertex2f(p.x - s, p.y - s);
            glVertex2f(p.x + s, p.y - s);
            glVertex2f(p.x + s, p.y + s);
            glVertex2f(p.x - s, p.y + s);
        glEnd();
    }
}

// Req 2: Spawn explosion particles at a point
void spawnExplosion(float x, float y, float r, float g, float b, int count) {
    for (int i = 0; i < count; ++i) {
        Particle p;
        float angle = ((float)(rand() % 360)) * DEG_TO_RAD;
        float speed = 1.2f + ((float)(rand() % 35)) / 10.0f;
        p.x = x;
        p.y = y;
        p.vx = cosf(angle) * speed;
        p.vy = sinf(angle) * speed;
        p.r = r;
        p.g = g;
        p.b = b;
        p.size = 2.5f + ((float)(rand() % 30)) / 10.0f;
        p.maxLife = 18 + (rand() % 18);
        p.life = p.maxLife;
        particles.push_back(p);
    }
}

// Req 2: Update all object animations (particles, popups, recoil, timers)
void updateAnimations() {
    globalTime += 0.016f;

    if (player.recoil > 0.0f) {
        player.recoil -= 0.7f;
        if (player.recoil < 0.0f) player.recoil = 0.0f;
    }
    if (player.fireCooldown > 0) player.fireCooldown--;
    if (player.invulnTimer > 0)  player.invulnTimer--;
    if (waveBannerTimer > 0)     waveBannerTimer--;

    if (screenShake > 0.0f) {
        screenShake *= 0.85f;
        if (screenShake < 0.3f) screenShake = 0.0f;
    }

    // Update particles
    for (size_t i = 0; i < particles.size(); ) {
        particles[i].x += particles[i].vx;
        particles[i].y += particles[i].vy;
        particles[i].vx *= 0.96f;
        particles[i].vy *= 0.96f;
        particles[i].life--;
        if (particles[i].life <= 0) {
            particles.erase(particles.begin() + i);
        } else {
            ++i;
        }
    }

    // Update floating score popups
    for (size_t i = 0; i < popups.size(); ) {
        popups[i].y += 0.8f;
        popups[i].life--;
        if (popups[i].life <= 0) {
            popups.erase(popups.begin() + i);
        } else {
            ++i;
        }
    }
}

// ============================================================================
//  STUDENT 2: KEYBOARD CONTROL (Req 3) + OBSTACLES & COLLISION DETECTION (Req 4)
// ============================================================================

// Req 4: Initialize symmetric geometric cover obstacles in the arena
void initObstacles() {
    obstacles.clear();
    // 4 symmetric cover pillars leaving wide navigable corridors
    Obstacle o1 = { 170.0f, 355.0f, 110.0f, 32.0f }; // Top-left horizontal
    Obstacle o2 = { 520.0f, 355.0f, 110.0f, 32.0f }; // Top-right horizontal
    Obstacle o3 = { 170.0f, 155.0f, 110.0f, 32.0f }; // Bottom-left horizontal
    Obstacle o4 = { 520.0f, 155.0f, 110.0f, 32.0f }; // Bottom-right horizontal
    obstacles.push_back(o1);
    obstacles.push_back(o2);
    obstacles.push_back(o3);
    obstacles.push_back(o4);
}

// Req 4: Circle-vs-Circle Collision Detection
bool checkCircleCircleCollision(float x1, float y1, float r1,
                                float x2, float y2, float r2) {
    float dx = x1 - x2;
    float dy = y1 - y2;
    float rSum = r1 + r2;
    return (dx * dx + dy * dy) <= (rSum * rSum);
}

// Req 4: Circle-vs-Rectangle (AABB) Collision Detection
bool checkCircleRectCollision(float cx, float cy, float cr, const Obstacle& rect) {
    float closestX = cx;
    if (cx < rect.x) closestX = rect.x;
    else if (cx > rect.x + rect.w) closestX = rect.x + rect.w;

    float closestY = cy;
    if (cy < rect.y) closestY = rect.y;
    else if (cy > rect.y + rect.h) closestY = rect.y + rect.h;

    float dx = cx - closestX;
    float dy = cy - closestY;
    return (dx * dx + dy * dy) < (cr * cr);
}

// Helper: Check if a circle overlaps any obstacle
bool hitsAnyObstacle(float cx, float cy, float cr) {
    for (size_t i = 0; i < obstacles.size(); ++i) {
        if (checkCircleRectCollision(cx, cy, cr, obstacles[i])) {
            return true;
        }
    }
    return false;
}

// Req 3: Fire a neon laser bolt from the tank's cannon tip
void firePlayerLaser() {
    if (player.fireCooldown > 0) return;

    float rad = player.angle * DEG_TO_RAD;
    Laser l;
    l.x = player.x + cosf(rad) * 26.0f;
    l.y = player.y + sinf(rad) * 26.0f;
    l.vx = cosf(rad) * 8.5f;
    l.vy = sinf(rad) * 8.5f;
    l.radius = 4.5f;
    l.bouncesLeft = 2;
    l.hasBounced = false;
    l.active = true;

    lasers.push_back(l);
    player.fireCooldown = 14;
    player.recoil = 5.5f;
    playSoundEffect(920, 35);
}

// Req 3 & 4: Process continuous keyboard movement & resolve wall collisions
void updatePlayerMovement() {
    float moveDir = 0.0f;
    if (keyDown['w'] || keyDown['W'] || specialKeyDown[GLUT_KEY_UP])    moveDir += 1.0f;
    if (keyDown['s'] || keyDown['S'] || specialKeyDown[GLUT_KEY_DOWN])  moveDir -= 1.0f;

    if (keyDown['a'] || keyDown['A'] || specialKeyDown[GLUT_KEY_LEFT])  player.angle += player.turnSpeed;
    if (keyDown['d'] || keyDown['D'] || specialKeyDown[GLUT_KEY_RIGHT]) player.angle -= player.turnSpeed;

    if (keyDown[' ']) {
        firePlayerLaser();
    }

    if (moveDir != 0.0f) {
        float rad = player.angle * DEG_TO_RAD;
        float dx = cosf(rad) * player.speed * moveDir;
        float dy = sinf(rad) * player.speed * moveDir;
        float arenaTop = (float)(WINDOW_HEIGHT - HUD_HEIGHT);
        float margin = player.radius + 8.0f;

        // Resolve X movement separately so tank slides smoothly along walls
        float nextX = player.x + dx;
        if (nextX >= margin && nextX <= WINDOW_WIDTH - margin &&
            !hitsAnyObstacle(nextX, player.y, player.radius)) {
            player.x = nextX;
        }

        // Resolve Y movement separately
        float nextY = player.y + dy;
        if (nextY >= margin && nextY <= arenaTop - margin &&
            !hitsAnyObstacle(player.x, nextY, player.radius)) {
            player.y = nextY;
        }

        player.treadOffset += moveDir * 1.4f;
    }
}

// Req 4: Update lasers with wall ricochet & drone hit collision detection
void updateLasersAndCollisions() {
    float arenaTop = (float)(WINDOW_HEIGHT - HUD_HEIGHT);

    for (size_t i = 0; i < lasers.size(); ++i) {
        Laser& l = lasers[i];
        if (!l.active) continue;

        // Move X and test wall/obstacle ricochet
        float nextX = l.x + l.vx;
        bool bouncedX = false;
        if (nextX - l.radius < 8.0f || nextX + l.radius > WINDOW_WIDTH - 8.0f ||
            hitsAnyObstacle(nextX, l.y, l.radius)) {
            bouncedX = true;
        }

        if (bouncedX) {
            if (l.bouncesLeft > 0) {
                l.vx = -l.vx;
                l.bouncesLeft--;
                l.hasBounced = true;
                spawnExplosion(l.x, l.y, 1.0f, 0.85f, 0.2f, 5);
                playSoundEffect(620, 22);
            } else {
                l.active = false;
                spawnExplosion(l.x, l.y, 0.2f, 0.9f, 1.0f, 6);
                continue;
            }
        } else {
            l.x = nextX;
        }

        // Move Y and test wall/obstacle ricochet
        float nextY = l.y + l.vy;
        bool bouncedY = false;
        if (nextY - l.radius < 8.0f || nextY + l.radius > arenaTop - 8.0f ||
            hitsAnyObstacle(l.x, nextY, l.radius)) {
            bouncedY = true;
        }

        if (bouncedY) {
            if (l.bouncesLeft > 0) {
                l.vy = -l.vy;
                l.bouncesLeft--;
                l.hasBounced = true;
                spawnExplosion(l.x, l.y, 1.0f, 0.85f, 0.2f, 5);
                playSoundEffect(620, 22);
            } else {
                l.active = false;
                spawnExplosion(l.x, l.y, 0.2f, 0.9f, 1.0f, 6);
                continue;
            }
        } else {
            l.y = nextY;
        }

        // Laser vs Drone collision
        for (size_t j = 0; j < drones.size(); ++j) {
            Drone& d = drones[j];
            if (!d.active) continue;

            if (checkCircleCircleCollision(l.x, l.y, l.radius, d.x, d.y, d.radius)) {
                l.active = false;
                d.hp--;

                if (d.hp <= 0) {
                    d.active = false;
                    dronesDestroyed++;
                    int pts = d.isHeavy ? 150 : 100;
                    if (l.hasBounced) {
                        pts += 50;
                        addFloatingText(d.x, d.y + 10.0f, "+150 RICOCHET!", 1.0f, 0.9f, 0.2f);
                    } else {
                        char buf[32];
                        sprintf(buf, "+%d", pts);
                        addFloatingText(d.x, d.y + 10.0f, buf, 0.2f, 1.0f, 0.85f);
                    }
                    addScore(pts);
                    spawnExplosion(d.x, d.y, d.isHeavy ? 0.9f : 1.0f, 0.25f, d.isHeavy ? 1.0f : 0.35f, 18);
                    playSoundEffect(380, 65);
                } else {
                    // Heavy drone shield broken
                    spawnExplosion(l.x, l.y, 1.0f, 0.85f, 0.2f, 10);
                    addFloatingText(d.x, d.y + 14.0f, "SHIELD HIT!", 1.0f, 0.8f, 0.2f);
                    playSoundEffect(500, 40);
                }
                break;
            }
        }
    }

    // Remove inactive lasers
    for (size_t i = 0; i < lasers.size(); ) {
        if (!lasers[i].active) lasers.erase(lasers.begin() + i);
        else ++i;
    }
}

// Req 4: Update Drones (movement, wall bounce, and Tank collision)
void updateDronesAndCollisions() {
    float arenaTop = (float)(WINDOW_HEIGHT - HUD_HEIGHT);
    int aliveCount = 0;

    for (size_t i = 0; i < drones.size(); ++i) {
        Drone& d = drones[i];
        if (!d.active) continue;
        aliveCount++;

        d.rotAngle += d.isHeavy ? 2.2f : 3.8f;

        // Subtle homing pull toward player so arena stays exciting
        float toPlayerX = player.x - d.x;
        float toPlayerY = player.y - d.y;
        float dist = sqrtf(toPlayerX * toPlayerX + toPlayerY * toPlayerY);
        if (dist > 1.0f) {
            float accel = 0.025f + wave * 0.004f;
            d.vx += (toPlayerX / dist) * accel;
            d.vy += (toPlayerY / dist) * accel;
        }

        // Clamp max speed based on wave
        float maxSpeed = (d.isHeavy ? 1.7f : 2.2f) + wave * 0.22f;
        if (maxSpeed > 4.6f) maxSpeed = 4.6f;
        float curSpeed = sqrtf(d.vx * d.vx + d.vy * d.vy);
        if (curSpeed > maxSpeed) {
            d.vx = (d.vx / curSpeed) * maxSpeed;
            d.vy = (d.vy / curSpeed) * maxSpeed;
        }

        // Move X & bounce off walls/obstacles
        float nextX = d.x + d.vx;
        if (nextX - d.radius < 8.0f || nextX + d.radius > WINDOW_WIDTH - 8.0f ||
            hitsAnyObstacle(nextX, d.y, d.radius)) {
            d.vx = -d.vx;
        } else {
            d.x = nextX;
        }

        // Move Y & bounce off walls/obstacles
        float nextY = d.y + d.vy;
        if (nextY - d.radius < 8.0f || nextY + d.radius > arenaTop - 8.0f ||
            hitsAnyObstacle(d.x, nextY, d.radius)) {
            d.vy = -d.vy;
        } else {
            d.y = nextY;
        }

        // Drone vs Player Tank collision
        if (player.invulnTimer == 0 &&
            checkCircleCircleCollision(player.x, player.y, player.radius, d.x, d.y, d.radius)) {
            lives--;
            player.invulnTimer = 95;
            screenShake = 8.0f;
            spawnExplosion(player.x, player.y, 1.0f, 0.3f, 0.2f, 22);

            // Bounce drone away from tank
            d.vx = -d.vx * 1.3f;
            d.vy = -d.vy * 1.3f;

            if (lives <= 0) {
                lives = 0;
                currentState = STATE_GAME_OVER;
                playSoundEffect(180, 260);
            } else {
                addFloatingText(player.x, player.y + 20.0f, "HULL HIT! -1 LIFE", 1.0f, 0.3f, 0.3f);
                playSoundEffect(220, 110);
            }
        }
    }

    // Advance to next wave when all drones are cleared!
    if (aliveCount == 0 && currentState == STATE_PLAYING) {
        wave++;
        addScore(200);
        spawnWave(wave);
        waveBannerTimer = 110;
        playSoundEffect(880, 90);
    }
}

// Req 4: Spawn & Check Collectible Energy Orbs
void updateEnergyOrbs() {
    orbSpawnTimer--;
    if (orbSpawnTimer <= 0 && orbs.size() < 2) {
        orbSpawnTimer = 320;
        for (int tries = 0; tries < 20; ++tries) {
            float ox = 50.0f + (float)(rand() % (WINDOW_WIDTH - 100));
            float oy = 50.0f + (float)(rand() % (WINDOW_HEIGHT - HUD_HEIGHT - 100));
            if (!hitsAnyObstacle(ox, oy, 18.0f) &&
                !checkCircleCircleCollision(ox, oy, 60.0f, player.x, player.y, player.radius)) {
                EnergyOrb orb;
                orb.x = ox;
                orb.y = oy;
                orb.radius = 10.0f;
                orb.pulsePhase = (float)(rand() % 6);
                orb.active = true;
                orbs.push_back(orb);
                break;
            }
        }
    }

    for (size_t i = 0; i < orbs.size(); ) {
        if (checkCircleCircleCollision(player.x, player.y, player.radius,
                                       orbs[i].x, orbs[i].y, orbs[i].radius)) {
            addScore(75);
            if (lives < 5 && (rand() % 3 == 0)) {
                lives++;
                addFloatingText(orbs[i].x, orbs[i].y + 12.0f, "+75 & +1 LIFE!", 0.2f, 1.0f, 0.45f);
            } else {
                addFloatingText(orbs[i].x, orbs[i].y + 12.0f, "ENERGY +75", 0.2f, 1.0f, 0.45f);
            }
            spawnExplosion(orbs[i].x, orbs[i].y, 0.2f, 1.0f, 0.5f, 12);
            playSoundEffect(1150, 55);
            orbs.erase(orbs.begin() + i);
        } else {
            ++i;
        }
    }
}

// Req 3: Standard Keyboard Press Callback (handles state transitions & controls)
void handleKeyboardDown(unsigned char key, int x, int y) {
    (void)x; (void)y;
    keyDown[key] = true;

    // Toggle sound anytime with M
    if (key == 'm' || key == 'M') {
        soundEnabled = !soundEnabled;
        if (soundEnabled) playSoundEffect(700, 40);
        return;
    }

    // State Transitions (Section 9 — Game States Flow)
    if (currentState == STATE_MENU) {
        if (key == 13 || key == ' ') { // ENTER or SPACE -> PLAYING
            resetGame();
            currentState = STATE_PLAYING;
            playSoundEffect(760, 60);
        } else if (key == 27) { // ESC -> Exit
            exit(0);
        }
    } else if (currentState == STATE_PLAYING) {
        if (key == 'p' || key == 'P') {
            currentState = STATE_PAUSED;
        } else if (key == 27) {
            currentState = STATE_PAUSED;
        }
    } else if (currentState == STATE_PAUSED) {
        if (key == 'p' || key == 'P' || key == 13) {
            currentState = STATE_PLAYING;
        } else if (key == 'r' || key == 'R') {
            resetGame();
            currentState = STATE_PLAYING;
        } else if (key == 27) {
            currentState = STATE_MENU;
        }
    } else if (currentState == STATE_GAME_OVER) {
        if (key == 'r' || key == 'R' || key == 13) { // R or ENTER -> Restart
            resetGame();
            currentState = STATE_PLAYING;
            playSoundEffect(760, 60);
        } else if (key == 27) {
            currentState = STATE_MENU;
        }
    }
}

void handleKeyboardUp(unsigned char key, int x, int y) {
    (void)x; (void)y;
    keyDown[key] = false;
}

void handleSpecialDown(int key, int x, int y) {
    (void)x; (void)y;
    if (key >= 0 && key < 256) specialKeyDown[key] = true;
}

void handleSpecialUp(int key, int x, int y) {
    (void)x; (void)y;
    if (key >= 0 && key < 256) specialKeyDown[key] = false;
}

// ============================================================================
//  STUDENT 3: DISPLAY TEXT (Req 5), SCORE SYSTEM (Req 6),
//             GAME STATES (Req 7), COMPLETE GAME (Req 8)
// ============================================================================

// Req 5: Draw bitmap text at (x, y)
void drawText(float x, float y, const std::string& text, void* font) {
    glRasterPos2f(x, y);
    for (size_t i = 0; i < text.length(); ++i) {
        glutBitmapCharacter(font, text[i]);
    }
}

// Req 5: Draw horizontally centered bitmap text
void drawCenteredText(float y, const std::string& text, void* font) {
    int width = 0;
    for (size_t i = 0; i < text.length(); ++i) {
        width += glutBitmapWidth(font, text[i]);
    }
    drawText((WINDOW_WIDTH - width) * 0.5f, y, text, font);
}

// Req 5 & 6: Add floating score/status popup text
void addFloatingText(float x, float y, const std::string& msg, float r, float g, float b) {
    FloatingText ft;
    ft.x = x;
    ft.y = y;
    ft.text = msg;
    ft.r = r;
    ft.g = g;
    ft.b = b;
    ft.life = 48;
    popups.push_back(ft);
}

// Req 6: Update score & high score
void addScore(int points) {
    score += points;
    if (score > highScore) {
        highScore = score;
    }
}

// Req 5 & 6: Draw Top HUD Bar (Score, High Score, Wave, Lives, Sound)
void drawHUD() {
    float barY = (float)(WINDOW_HEIGHT - HUD_HEIGHT);

    // Dark translucent-style HUD strip
    glColor3f(0.05f, 0.08f, 0.15f);
    glBegin(GL_QUADS);
        glVertex2f(0.0f, barY);
        glVertex2f((float)WINDOW_WIDTH, barY);
        glVertex2f((float)WINDOW_WIDTH, (float)WINDOW_HEIGHT);
        glVertex2f(0.0f, (float)WINDOW_HEIGHT);
    glEnd();

    // Bottom divider line
    glLineWidth(2.0f);
    glColor3f(0.0f, 0.85f, 1.0f);
    glBegin(GL_LINES);
        glVertex2f(0.0f, barY);
        glVertex2f((float)WINDOW_WIDTH, barY);
    glEnd();
    glLineWidth(1.0f);

    char buf[64];

    // Score
    glColor3f(0.2f, 1.0f, 0.9f);
    sprintf(buf, "SCORE: %d", score);
    drawText(18.0f, barY + 20.0f, buf, GLUT_BITMAP_HELVETICA_18);

    // High Score
    glColor3f(1.0f, 0.85f, 0.25f);
    sprintf(buf, "BEST: %d", highScore);
    drawText(175.0f, barY + 20.0f, buf, GLUT_BITMAP_HELVETICA_18);

    // Wave
    glColor3f(0.75f, 0.65f, 1.0f);
    sprintf(buf, "WAVE: %d", wave);
    drawText(330.0f, barY + 20.0f, buf, GLUT_BITMAP_HELVETICA_18);

    // Lives label + drawn Heart icons
    glColor3f(1.0f, 0.45f, 0.55f);
    drawText(455.0f, barY + 20.0f, "LIVES:", GLUT_BITMAP_HELVETICA_18);
    for (int i = 0; i < 5; ++i) {
        drawHeartIcon(535.0f + i * 24.0f, barY + 27.0f, 13.0f, i < lives);
    }

    // Sound status
    glColor3f(soundEnabled ? 0.3f : 0.6f, soundEnabled ? 1.0f : 0.4f, soundEnabled ? 0.5f : 0.4f);
    drawText(675.0f, barY + 21.0f, soundEnabled ? "[M] SFX: ON" : "[M] SFX: OFF", GLUT_BITMAP_9_BY_15);
}

// Req 5: Draw Floating Score Popups & Wave Banner
void drawFloatingPopups() {
    for (size_t i = 0; i < popups.size(); ++i) {
        const FloatingText& ft = popups[i];
        glColor3f(ft.r, ft.g, ft.b);
        drawText(ft.x - 25.0f, ft.y, ft.text, GLUT_BITMAP_HELVETICA_12);
    }

    if (waveBannerTimer > 0 && currentState == STATE_PLAYING) {
        char buf[64];
        sprintf(buf, "=== WAVE %d ===", wave);
        glColor3f(1.0f, 0.9f, 0.25f);
        drawCenteredText(WINDOW_HEIGHT * 0.5f + 40.0f, buf, GLUT_BITMAP_TIMES_ROMAN_24);
    }
}

// Req 7: Draw MENU Screen (with animated preview tank & controls guide)
void drawMenuScreen() {
    drawArenaBackground();

    // Animated preview tank spinning smoothly in center
    Tank previewTank = { WINDOW_WIDTH * 0.5f, 345.0f, globalTime * 45.0f, 18.0f, 0, 0, globalTime * 12.0f, 0, 0, 0 };
    drawPlayerTank(previewTank);

    // Title
    glColor3f(0.0f, 0.95f, 1.0f);
    drawCenteredText(470.0f, "NEON TANK ARENA", GLUT_BITMAP_TIMES_ROMAN_24);

    glColor3f(0.7f, 0.85f, 1.0f);
    drawCenteredText(435.0f, "OpenGL 2D Arcade Shooter  |  Ricochet Lasers & Drone Waves", GLUT_BITMAP_HELVETICA_18);

    // Pulsing Start Prompt
    if (((int)(globalTime * 2.5f)) % 2 == 0) {
        glColor3f(0.2f, 1.0f, 0.55f);
        drawCenteredText(255.0f, "Press  ENTER  or  SPACE  to Start", GLUT_BITMAP_TIMES_ROMAN_24);
    }

    // Controls Box
    glColor3f(0.07f, 0.11f, 0.20f);
    glBegin(GL_QUADS);
        glVertex2f(170.0f, 65.0f);  glVertex2f(630.0f, 65.0f);
        glVertex2f(630.0f, 215.0f); glVertex2f(170.0f, 215.0f);
    glEnd();
    glColor3f(0.0f, 0.8f, 0.95f);
    glBegin(GL_LINE_LOOP);
        glVertex2f(170.0f, 65.0f);  glVertex2f(630.0f, 65.0f);
        glVertex2f(630.0f, 215.0f); glVertex2f(170.0f, 215.0f);
    glEnd();

    glColor3f(1.0f, 0.85f, 0.3f);
    drawCenteredText(190.0f, "CONTROLS", GLUT_BITMAP_HELVETICA_18);

    glColor3f(0.85f, 0.92f, 1.0f);
    drawCenteredText(162.0f, "W / S  or  UP / DOWN   : Move Forward / Backward", GLUT_BITMAP_9_BY_15);
    drawCenteredText(140.0f, "A / D  or  LEFT / RIGHT : Rotate Tank", GLUT_BITMAP_9_BY_15);
    drawCenteredText(118.0f, "SPACE : Fire Bouncing Laser    |    P : Pause", GLUT_BITMAP_9_BY_15);
    drawCenteredText(96.0f,  "M : Toggle Sound    |    ESC : Exit", GLUT_BITMAP_9_BY_15);
    glColor3f(0.45f, 1.0f, 0.65f);
    drawCenteredText(74.0f,  "TIP: Bounce lasers off walls for +50 RICOCHET BONUS!", GLUT_BITMAP_9_BY_15);
}

// Req 7: Draw PAUSED Overlay
void drawPausedOverlay() {
    glColor3f(0.06f, 0.10f, 0.18f);
    glBegin(GL_QUADS);
        glVertex2f(230.0f, 210.0f); glVertex2f(570.0f, 210.0f);
        glVertex2f(570.0f, 385.0f); glVertex2f(230.0f, 385.0f);
    glEnd();
    glLineWidth(2.0f);
    glColor3f(1.0f, 0.85f, 0.2f);
    glBegin(GL_LINE_LOOP);
        glVertex2f(230.0f, 210.0f); glVertex2f(570.0f, 210.0f);
        glVertex2f(570.0f, 385.0f); glVertex2f(230.0f, 385.0f);
    glEnd();
    glLineWidth(1.0f);

    glColor3f(1.0f, 0.9f, 0.25f);
    drawCenteredText(340.0f, "GAME PAUSED", GLUT_BITMAP_TIMES_ROMAN_24);

    glColor3f(0.9f, 0.95f, 1.0f);
    drawCenteredText(295.0f, "Press  P  or  ENTER  to Resume", GLUT_BITMAP_HELVETICA_18);
    drawCenteredText(263.0f, "Press  R  to Restart", GLUT_BITMAP_HELVETICA_18);
    drawCenteredText(231.0f, "Press  ESC  for Main Menu", GLUT_BITMAP_HELVETICA_18);
}

// Req 7: Draw GAME OVER Screen
void drawGameOverScreen() {
    glColor3f(0.08f, 0.05f, 0.12f);
    glBegin(GL_QUADS);
        glVertex2f(190.0f, 155.0f); glVertex2f(610.0f, 155.0f);
        glVertex2f(610.0f, 430.0f); glVertex2f(190.0f, 430.0f);
    glEnd();
    glLineWidth(2.5f);
    glColor3f(1.0f, 0.25f, 0.35f);
    glBegin(GL_LINE_LOOP);
        glVertex2f(190.0f, 155.0f); glVertex2f(610.0f, 155.0f);
        glVertex2f(610.0f, 430.0f); glVertex2f(190.0f, 430.0f);
    glEnd();
    glLineWidth(1.0f);

    glColor3f(1.0f, 0.28f, 0.38f);
    drawCenteredText(380.0f, "GAME OVER", GLUT_BITMAP_TIMES_ROMAN_24);

    char buf[64];
    glColor3f(0.2f, 1.0f, 0.9f);
    sprintf(buf, "Final Score: %d", score);
    drawCenteredText(332.0f, buf, GLUT_BITMAP_HELVETICA_18);

    glColor3f(1.0f, 0.85f, 0.25f);
    sprintf(buf, "High Score: %d", highScore);
    drawCenteredText(302.0f, buf, GLUT_BITMAP_HELVETICA_18);

    glColor3f(0.8f, 0.85f, 1.0f);
    sprintf(buf, "Wave Reached: %d   |   Drones Destroyed: %d", wave, dronesDestroyed);
    drawCenteredText(270.0f, buf, GLUT_BITMAP_9_BY_15);

    if (((int)(globalTime * 2.5f)) % 2 == 0) {
        glColor3f(0.25f, 1.0f, 0.55f);
        drawCenteredText(218.0f, "Press  R  or  ENTER  to Play Again", GLUT_BITMAP_HELVETICA_18);
    }

    glColor3f(0.75f, 0.8f, 0.9f);
    drawCenteredText(180.0f, "Press  ESC  to Return to Menu", GLUT_BITMAP_9_BY_15);
}

// Req 8: Spawn a wave of animated drones safely away from the player
void spawnWave(int waveNum) {
    drones.clear();
    int count = 3 + waveNum * 2;
    if (count > 12) count = 12;

    for (int i = 0; i < count; ++i) {
        Drone d;
        d.isHeavy = (waveNum >= 2 && (i % 3 == 0));
        d.radius = d.isHeavy ? 18.0f : 14.0f;
        d.maxHp = d.isHeavy ? 2 : 1;
        d.hp = d.maxHp;
        d.rotAngle = (float)(rand() % 360);
        d.active = true;

        // Pick a spawn position clear of obstacles and far from player
        d.x = 60.0f;
        d.y = 60.0f;
        for (int tries = 0; tries < 40; ++tries) {
            float sx = 45.0f + (float)(rand() % (WINDOW_WIDTH - 90));
            float sy = 45.0f + (float)(rand() % (WINDOW_HEIGHT - HUD_HEIGHT - 90));
            if (!hitsAnyObstacle(sx, sy, d.radius + 6.0f) &&
                !checkCircleCircleCollision(sx, sy, 130.0f, player.x, player.y, player.radius)) {
                d.x = sx;
                d.y = sy;
                break;
            }
        }

        float angle = ((float)(rand() % 360)) * DEG_TO_RAD;
        float speed = 1.6f + waveNum * 0.18f;
        d.vx = cosf(angle) * speed;
        d.vy = sinf(angle) * speed;

        drones.push_back(d);
    }
}

// Req 8: Reset all game entities, score, and wave for a fresh run
void resetGame() {
    score = 0;
    lives = 3;
    wave = 1;
    dronesDestroyed = 0;
    screenShake = 0.0f;
    waveBannerTimer = 95;
    orbSpawnTimer = 200;

    player.x = WINDOW_WIDTH * 0.5f;
    player.y = (WINDOW_HEIGHT - HUD_HEIGHT) * 0.5f;
    player.angle = 90.0f;
    player.radius = 16.0f;
    player.speed = 3.8f;
    player.turnSpeed = 4.2f;
    player.treadOffset = 0.0f;
    player.recoil = 0.0f;
    player.fireCooldown = 0;
    player.invulnTimer = 60;

    lasers.clear();
    orbs.clear();
    particles.clear();
    popups.clear();

    initObstacles();
    spawnWave(wave);
}

// Req 8: Main OpenGL Display Callback
void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    if (currentState == STATE_MENU) {
        drawMenuScreen();
    } else {
        // Apply brief camera shake when player takes damage
        glPushMatrix();
        if (screenShake > 0.0f) {
            float sx = ((float)(rand() % 100) / 50.0f - 1.0f) * screenShake;
            float sy = ((float)(rand() % 100) / 50.0f - 1.0f) * screenShake;
            glTranslatef(sx, sy, 0.0f);
        }

        drawArenaBackground();
        drawObstacles();
        drawEnergyOrbs();
        drawLasers();
        drawDrones();
        drawPlayerTank(player);
        drawParticles();
        drawFloatingPopups();
        glPopMatrix();

        // HUD always drawn crisp on top
        drawHUD();

        if (currentState == STATE_PAUSED) {
            drawPausedOverlay();
        } else if (currentState == STATE_GAME_OVER) {
            drawGameOverScreen();
        }
    }

    glutSwapBuffers();
}

// Req 8: Fixed-timestep Update Loop (~60 FPS via glutTimerFunc)
void timerCallback(int value) {
    (void)value;

    if (currentState == STATE_PLAYING) {
        updateAnimations();
        updatePlayerMovement();
        updateLasersAndCollisions();
        updateDronesAndCollisions();
        updateEnergyOrbs();
    } else {
        // Keep menu/gameover animations smoothly ticking
        globalTime += 0.016f;
    }

    glutPostRedisplay();
    glutTimerFunc(TIMER_MS, timerCallback, 0);
}

// Enforce orthographic 2D projection matching fixed 800x600 coordinate space
void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, (double)WINDOW_WIDTH, 0.0, (double)WINDOW_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
}

// Initialize OpenGL state
void initOpenGL() {
    glClearColor(0.03f, 0.05f, 0.10f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, (double)WINDOW_WIDTH, 0.0, (double)WINDOW_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
    srand((unsigned int)time(NULL));
    initObstacles();
}

// Entry Point
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutInitWindowPosition(120, 80);
    glutCreateWindow("Neon Tank Arena - OpenGL 2D Game Project");

    initOpenGL();

    // Register GLUT callbacks
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(handleKeyboardDown);
    glutKeyboardUpFunc(handleKeyboardUp);
    glutSpecialFunc(handleSpecialDown);
    glutSpecialUpFunc(handleSpecialUp);
    glutTimerFunc(TIMER_MS, timerCallback, 0);

    glutMainLoop();
    return 0;
}
