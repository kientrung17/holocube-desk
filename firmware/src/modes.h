#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <math.h>
#include <time.h>

#include "aquarium_engine.h"

// Helper: RGB888 to RGB565
static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// =============================================================================
// MODE 0: NEON AQUARIUM "TEO" (Day/Sunset/Night ambient colors)
// =============================================================================
inline void drawSeaweed240(LGFX_Sprite& cv, int baseX, int height, uint32_t nowMs, float phase, uint16_t col) {
    int prevX = baseX;
    int prevY = 236;
    for (int step = 1; step <= 6; ++step) {
        int y = 236 - (height * step) / 6;
        int sway = (int)roundf(sinf(nowMs * 0.0028f + phase + step * 0.7f) * (step * 1.4f));
        int x = baseX + sway;
        cv.drawLine(prevX, prevY, x, y, col);
        cv.drawLine(prevX + 1, prevY, x + 1, y, col);
        prevX = x;
        prevY = y;
    }
}

// =============================================================================
// MODE 0: PURE ASCII ART AQUARIUM "TEO" (Animated sinuous character art!)
// =============================================================================
inline void drawAsciiSeaweed(LGFX_Sprite& cv, int baseX, int rows, uint32_t nowMs, float phase, uint16_t col) {
    cv.setTextSize(2);
    cv.setTextColor(col);
    for (int r = 0; r < rows; ++r) {
        float sway = sinf(nowMs * 0.003f + phase + r * 0.85f);
        int ox = (int)roundf(sway * (2.0f + r * 0.8f));
        char ch = (sway >= 0.0f) ? ')' : '(';
        cv.setCursor(baseX + ox, 220 - r * 14);
        cv.print(ch);
    }
}

inline void drawAsciiSinuousFish(LGFX_Sprite& cv, float cx, float cy, bool facingRight, bool chomping,
                                 uint32_t nowMs, uint16_t fishCol, uint16_t finCol, uint16_t eyeCol,
                                 float speedBoost, float scale = 1.6f, float phaseOffset = 0.0f) {
    // Pure ASCII fish (~80% size) waving gently along a slow traveling sine wave
    // Facing right: > < ( ( ( ( o >
    // Facing left : < o ) ) ) ) > <
    const char charsR[8] = {'>', '<', '(', '(', '(', '(', chomping ? 'O' : 'o', '>'};
    const char charsL[8] = {'<', chomping ? 'O' : 'o', ')', ')', ')', ')', '>', '<'};
    const char* seq = facingRight ? charsR : charsL;

    constexpr int N = 8;
    float charStep = 6.0f * scale; // ~9.6px at scale 1.6 (80% of 12px!)
    float startX = cx - (N * charStep) / 2.0f;
    float t = nowMs * (0.0038f + speedBoost * 0.003f) + phaseOffset;

    cv.setTextSize(scale, scale);
    for (int i = 0; i < N; ++i) {
        int fromHead = facingRight ? (N - 1 - i) : i;
        float amp = (1.0f + fromHead * fromHead * 0.14f) * (scale / 1.6f);
        float dy = sinf(t - fromHead * 0.65f) * amp;

        int px = (int)(startX + i * charStep);
        int py = (int)(cy + dy) - (int)(4.0f * scale);

        uint16_t col = fishCol;
        if (fromHead == 1) col = eyeCol;
        else if (fromHead >= 6) col = finCol;

        cv.setTextColor(col);
        cv.setCursor(px, py);
        cv.print(seq[i]);
    }
    cv.setTextSize(1);
}

inline void drawAsciiCrab(LGFX_Sprite& cv, uint32_t nowMs, uint16_t shellCol, uint16_t clawCol) {
    float walkPhase = nowMs * 0.00045f;
    int cx = 120 + (int)(sinf(walkPhase) * 56.0f);
    bool snap = ((nowMs / 650) % 2 == 0);
    bool step = ((nowMs / 350) % 2 == 0);

    cv.setTextSize(1);
    const char* row1 = snap ? "(\\/) (o_o) (\\/)" : "(||) (^_^) (||)";
    const char* row2 = step ? " /  [===]  \\ " : " |  [===]  | ";
    int w1 = strlen(row1) * 6;
    int w2 = strlen(row2) * 6;

    cv.setTextColor(clawCol);
    cv.setCursor(cx - w1 / 2, 214);
    cv.print(row1);

    cv.setTextColor(shellCol);
    cv.setCursor(cx - w2 / 2, 224);
    cv.print(row2);
}

inline void renderAquariumMode(LGFX_Sprite& cv, AquariumEngine& aq, uint32_t nowMs, int hourOfDay) {
    // Dynamic color theme by time of day (pure #000000 background for prism)
    uint16_t fishCol   = rgb565(0, 240, 255);     // Fish 1 (Teo): Cyan
    uint16_t finCol    = rgb565(0, 150, 255);
    uint16_t eyeCol    = rgb565(255, 255, 140);

    uint16_t fish2Col  = rgb565(255, 110, 185);   // Fish 2: Neon Coral Pink
    uint16_t fin2Col   = rgb565(255, 65, 120);
    uint16_t eye2Col   = rgb565(255, 240, 200);

    uint16_t bubbleCol = rgb565(90, 190, 255);
    uint16_t weedCol   = rgb565(0, 220, 110);
    uint16_t foodCol   = rgb565(255, 200, 40);
    uint16_t crabShell = rgb565(255, 85, 55);
    uint16_t crabClaw  = rgb565(255, 150, 70);

    if (hourOfDay >= 17 && hourOfDay < 20) {
        fishCol  = rgb565(255, 140, 60);
        finCol   = rgb565(255, 70, 120);
        fish2Col = rgb565(120, 230, 255);
        fin2Col  = rgb565(60, 140, 255);
        weedCol  = rgb565(190, 95, 255);
    } else if (hourOfDay >= 21 || hourOfDay < 6) {
        fishCol  = rgb565(100, 255, 210);
        finCol   = rgb565(0, 175, 255);
        fish2Col = rgb565(215, 130, 255);
        fin2Col  = rgb565(140, 70, 255);
        weedCol  = rgb565(0, 170, 145);
    }

    // Subtle ASCII seabed floor ~_~_~_
    cv.setTextSize(1);
    cv.setTextColor(rgb565(0, 90, 110));
    cv.setCursor(6, 232);
    cv.print("_~_~_~_~_~_~_~_~_~_~_~_~_~_~_~_~_~_~_");

    // Swaying ASCII seaweed
    drawAsciiSeaweed(cv, 16, 4, nowMs, 0.0f, weedCol);
    drawAsciiSeaweed(cv, 32, 3, nowMs, 1.5f, weedCol);
    drawAsciiSeaweed(cv, 200, 4, nowMs, 2.3f, weedCol);
    drawAsciiSeaweed(cv, 216, 3, nowMs, 3.8f, weedCol);

    // Rising ASCII bubbles ('o', '.')
    cv.setTextSize(1);
    cv.setTextColor(bubbleCol);
    for (int i = 0; i < AquariumEngine::MAX_BUBBLES; ++i) {
        if (!aq.bubbles[i].active) continue;
        int bx = (int)(aq.bubbles[i].x * 239.0f);
        int by = (int)(aq.bubbles[i].y * 239.0f);
        char bch = (aq.bubbles[i].radius > 0.018f) ? 'o' : '.';
        cv.setCursor(bx, by);
        cv.print(bch);
    }

    // Falling ASCII food flakes ('*')
    cv.setTextSize(1);
    cv.setTextColor(foodCol);
    for (int i = 0; i < AquariumEngine::MAX_FOOD; ++i) {
        if (!aq.foods[i].active) continue;
        int fx = (int)(aq.foods[i].x * 239.0f);
        int fy = (int)(aq.foods[i].y * 239.0f);
        cv.setCursor(fx - 2, fy - 3);
        cv.print('*');
    }

    // Companion Fish 2 (peaceful gentle cruiser in upper-mid zone, different color, ~75% scale)
    float t2 = nowMs * 0.00028f;
    float f2x = 120.0f + sinf(t2) * 70.0f;
    float f2y = 72.0f + sinf(t2 * 1.9f) * 22.0f;
    bool f2Right = (cosf(t2) >= 0.0f);
    drawAsciiSinuousFish(cv, f2x, f2y, f2Right, false, nowMs,
                         fish2Col, fin2Col, eye2Col, 0.05f, 1.45f, 2.3f);

    // Main Fish "Teo" (~80% scale, constant color even when eating!)
    bool chomping = (nowMs < aq.fish.eatAnimUntilMs);
    float speedMag = sqrtf(aq.fish.vx * aq.fish.vx + aq.fish.vy * aq.fish.vy);
    float fx = constrain(aq.fish.x * 239.0f, 44.0f, 196.0f);
    float fy = constrain(aq.fish.y * 239.0f, 36.0f, 192.0f);
    drawAsciiSinuousFish(cv, fx, fy, aq.fish.facingRight, chomping, nowMs,
                         fishCol, finCol, eyeCol, speedMag, 1.60f, 0.0f);

    // Scuttling ASCII crab along seabed
    drawAsciiCrab(cv, nowMs, crabShell, crabClaw);
}

// =============================================================================
// MODE 1: EMO ROBOT EYES ("TEO" DESK PET)
// =============================================================================
struct EyeState {
    float lookX = 0.0f;
    float lookY = 0.0f;
    float targetX = 0.0f;
    float targetY = 0.0f;
    float blink = 1.0f;            // 1.0 = open, 0.0 = closed
    uint32_t nextBlinkMs = 0;
    uint32_t nextLookMs = 0;
    uint32_t loveUntilMs = 0;      // Heart eyes when petted / clicked
    bool isBlinking = false;
    bool closing = true;
};

inline void drawHeart(LGFX_Sprite& cv, int cx, int cy, int size, uint16_t col) {
    int r = size / 2;
    cv.fillCircle(cx - r / 2, cy - r / 3, r / 2 + 1, col);
    cv.fillCircle(cx + r / 2, cy - r / 3, r / 2 + 1, col);
    cv.fillTriangle(cx - size + r / 3, cy, cx + size - r / 3, cy, cx, cy + size, col);
}

inline void renderEmoEyesMode(LGFX_Sprite& cv, EyeState& es, uint32_t nowMs, float dt, int hourOfDay) {
    // Random look direction
    if (nowMs >= es.nextLookMs) {
        es.targetX = random(-22, 23);
        es.targetY = random(-16, 17);
        es.nextLookMs = nowMs + random(1600, 4200);
    }
    es.lookX += (es.targetX - es.lookX) * min(1.0f, 6.0f * dt);
    es.lookY += (es.targetY - es.lookY) * min(1.0f, 6.0f * dt);

    // Random blink
    if (!es.isBlinking && nowMs >= es.nextBlinkMs) {
        es.isBlinking = true;
        es.closing = true;
    }
    if (es.isBlinking) {
        float speed = 11.0f * dt;
        if (es.closing) {
            es.blink -= speed;
            if (es.blink <= 0.05f) { es.blink = 0.05f; es.closing = false; }
        } else {
            es.blink += speed;
            if (es.blink >= 1.0f) {
                es.blink = 1.0f;
                es.isBlinking = false;
                es.nextBlinkMs = nowMs + random(2200, 5200);
            }
        }
    }

    int lx = 72 + (int)es.lookX;
    int rx = 168 + (int)es.lookX;
    int cy = 112 + (int)es.lookY;

    if (nowMs < es.loveUntilMs) {
        // Happy heart eyes!
        float pulse = 1.0f + 0.10f * sinf(nowMs * 0.015f);
        int sz = (int)(26 * pulse);
        uint16_t pink = rgb565(255, 80, 150);
        drawHeart(cv, lx, cy, sz, pink);
        drawHeart(cv, rx, cy, sz, pink);
        // Cute blush marks
        cv.fillRoundRect(lx - 26, cy + 36, 18, 6, 3, rgb565(255, 100, 130));
        cv.fillRoundRect(rx + 8,  cy + 36, 18, 6, 3, rgb565(255, 100, 130));
        // Little smiling mouth
        cv.drawArc(120 + (int)(es.lookX * 0.5f), cy + 44, 14, 11, 20, 160, rgb565(255, 180, 210));
        return;
    }

    // Normal glowing cyan eyes (slightly sleepy at night 23:00-06:00)
    bool sleepy = (hourOfDay >= 23 || hourOfDay < 6);
    int eyeW = 54;
    int baseH = sleepy ? 42 : 70;
    int eyeH = max(6, (int)(baseH * es.blink));
    int rad  = min(16, eyeH / 2);
    uint16_t eyeCol = sleepy ? rgb565(80, 180, 255) : rgb565(0, 240, 255);

    cv.fillRoundRect(lx - eyeW / 2, cy - eyeH / 2, eyeW, eyeH, rad, eyeCol);
    cv.fillRoundRect(rx - eyeW / 2, cy - eyeH / 2, eyeW, eyeH, rad, eyeCol);

    if (eyeH > 20) {
        // Specular catchlight dots make eyes feel alive!
        cv.fillCircle(lx - 10, cy - eyeH / 4, 6, TFT_WHITE);
        cv.fillCircle(rx - 10, cy - eyeH / 4, 6, TFT_WHITE);
    }
    if (sleepy && eyeH > 18) {
        // Half-closed sleepy eyelids
        cv.fillRect(lx - eyeW / 2, cy - eyeH / 2, eyeW, eyeH / 3, TFT_BLACK);
        cv.fillRect(rx - eyeW / 2, cy - eyeH / 2, eyeW, eyeH / 3, TFT_BLACK);
    }
}

// =============================================================================
// MODE 2: REAL-TIME AUDIO VISUALIZER (INMP441 MIC -> 16 NEON SPECTRUM BARS)
// =============================================================================
struct VisualizerState {
    static constexpr int NUM_BANDS = 16;
    float levels[NUM_BANDS] = {0};
    float peaks[NUM_BANDS]  = {0};
    int style = 0; // 0 = Neon bars, 1 = Radial Sci-Fi ring
};

inline void renderVisualizerMode(LGFX_Sprite& cv, VisualizerState& vs, uint32_t nowMs, float dt) {
    if (vs.style == 0) {
        // Classic glowing mirrored spectrum bars
        int barW = 10;
        int gap  = 4;
        int startX = (240 - (VisualizerState::NUM_BANDS * barW + (VisualizerState::NUM_BANDS - 1) * gap)) / 2;
        int baseY = 198;

        for (int i = 0; i < VisualizerState::NUM_BANDS; ++i) {
            int h = (int)(vs.levels[i] * 140.0f);
            h = constrain(h, 4, 145);
            int x = startX + i * (barW + gap);

            // Gradient color across bands: Cyan -> Green -> Yellow -> Magenta
            uint8_t r = (uint8_t)(i * 16);
            uint8_t g = (uint8_t)(240 - i * 8);
            uint8_t b = (uint8_t)(255 - i * 12);
            uint16_t col = rgb565(r, g, b);

            cv.fillRoundRect(x, baseY - h, barW, h, 3, col);

            // Falling peak dot
            int py = baseY - (int)(vs.peaks[i] * 140.0f) - 4;
            py = constrain(py, 44, baseY - 6);
            cv.fillRect(x, py, barW, 3, TFT_WHITE);

            // Subtle reflection under baseline
            int rh = h / 5;
            cv.fillRect(x, baseY + 4, barW, rh, rgb565(r / 4, g / 4, b / 4));
        }
        cv.drawFastHLine(startX - 2, baseY + 1, 240 - 2 * startX + 4, rgb565(0, 120, 160));
    } else {
        // Radial hologram sound ring
        int cx = 120, cy = 120;
        float baseR = 46.0f;
        float energy = 0.0f;
        for (int i = 0; i < VisualizerState::NUM_BANDS; ++i) energy += vs.levels[i];
        energy /= VisualizerState::NUM_BANDS;

        cv.drawCircle(cx, cy, (int)(baseR + energy * 12.0f), rgb565(0, 200, 255));
        cv.drawCircle(cx, cy, (int)(baseR * 0.65f), rgb565(0, 110, 180));

        int totalRays = 32;
        for (int i = 0; i < totalRays; ++i) {
            int band = i % VisualizerState::NUM_BANDS;
            float ang = (i * 2.0f * PI / totalRays) + nowMs * 0.0007f;
            float len = 6.0f + vs.levels[band] * 56.0f;
            int x0 = cx + (int)(cosf(ang) * (baseR + 4));
            int y0 = cy + (int)(sinf(ang) * (baseR + 4));
            int x1 = cx + (int)(cosf(ang) * (baseR + 4 + len));
            int y1 = cy + (int)(sinf(ang) * (baseR + 4 + len));
            uint16_t col = rgb565((uint8_t)(vs.levels[band] * 255), (uint8_t)(220 - band * 8), 255);
            cv.drawLine(x0, y0, x1, y1, col);
        }
    }
    (void)dt;
}

// =============================================================================
// MODE 3: NIXIE TUBE CLOCK + MOON PHASE
// =============================================================================
inline int computeMoonPhase(int year, int month, int day) {
    // Simple Conway approximation: returns 0..7 (0=New, 4=Full)
    int r = year % 100;
    r %= 19;
    if (r > 9) r -= 19;
    r = ((r * 11) % 30) + month + day;
    if (month < 3) r += 2;
    r -= (year < 2000) ? 4 : 8;
    r = (r + 30) % 30;
    return (r * 8 + 15) / 30 % 8;
}

inline void drawMoonIcon(LGFX_Sprite& cv, int cx, int cy, int r, int phase) {
    uint16_t moonCol = rgb565(255, 225, 160);
    cv.fillCircle(cx, cy, r, moonCol);
    if (phase == 0) {
        cv.fillCircle(cx, cy, r - 1, TFT_BLACK);
        cv.drawCircle(cx, cy, r, rgb565(120, 100, 70));
    } else if (phase == 4) {
        // Full moon already drawn
    } else if (phase < 4) {
        int off = (phase == 1) ? r / 3 : (phase == 2 ? r : r + r / 2);
        cv.fillCircle(cx - off, cy, r, TFT_BLACK);
    } else {
        int off = (phase == 7) ? r / 3 : (phase == 6 ? r : r + r / 2);
        cv.fillCircle(cx + off, cy, r, TFT_BLACK);
    }
}

inline void drawNixieTube(LGFX_Sprite& cv, int x, int y, int w, int h, char digit, uint16_t glowCol) {
    // Glass tube outline
    cv.drawRoundRect(x, y, w, h, 8, rgb565(75, 45, 20));
    cv.drawRoundRect(x + 2, y + 2, w - 4, h - 4, 6, rgb565(45, 25, 10));

    // Faint mesh backdrop
    for (int gy = y + 8; gy < y + h - 6; gy += 6) {
        cv.drawFastHLine(x + 5, gy, w - 10, rgb565(28, 14, 5));
    }

    // Glowing Nixie digit (size 5 -> 30x40px inside 42x68 tube)
    char s[2] = {digit, '\0'};
    cv.setTextSize(5);
    int tx = x + (w - 30) / 2;
    int ty = y + (h - 40) / 2;

    // Warm outer halo
    cv.setTextColor(rgb565(180, 55, 0));
    cv.setCursor(tx + 1, ty + 1);
    cv.print(s);
    cv.setCursor(tx - 1, ty);
    cv.print(s);

    // Bright hot filament core
    cv.setTextColor(glowCol);
    cv.setCursor(tx, ty);
    cv.print(s);
}

inline void renderNixieClockMode(LGFX_Sprite& cv, uint32_t nowMs, bool ntpSynced) {
    struct tm ti;
    int hh = 0, mm = 0, ss = 0, dd = 19, mo = 12, yy = 2026;
    if (ntpSynced && getLocalTime(&ti, 2)) {
        hh = ti.tm_hour; mm = ti.tm_min; ss = ti.tm_sec;
        dd = ti.tm_mday; mo = ti.tm_mon + 1; yy = ti.tm_year + 1900;
    } else {
        uint32_t up = nowMs / 1000;
        hh = (up / 3600) % 24;
        mm = (up / 60) % 60;
        ss = up % 60;
    }

    uint16_t amber = rgb565(255, 165, 45);
    uint16_t dimAmber = rgb565(255, 110, 20);

    // Moon phase top-center
    int phase = computeMoonPhase(yy, mo, dd);
    drawMoonIcon(cv, 120, 32, 11, phase);

    // 4 large glowing Nixie tubes: HH : MM
    char h1 = '0' + (hh / 10), h2 = '0' + (hh % 10);
    char m1 = '0' + (mm / 10), m2 = '0' + (mm % 10);
    drawNixieTube(cv, 16,  72, 46, 84, h1, amber);
    drawNixieTube(cv, 66,  72, 46, 84, h2, amber);
    drawNixieTube(cv, 128, 72, 46, 84, m1, amber);
    drawNixieTube(cv, 178, 72, 46, 84, m2, amber);

    // Blinking colon
    if ((nowMs / 500) % 2 == 0) {
        cv.fillCircle(120, 100, 4, amber);
        cv.fillCircle(120, 128, 4, amber);
    }

    // Seconds + Date
    char secBuf[12];
    snprintf(secBuf, sizeof(secBuf), "%02d", ss);
    cv.setTextSize(2);
    cv.setTextColor(dimAmber);
    cv.setCursor(108, 172);
    cv.print(secBuf);

    char dateBuf[24];
    if (ntpSynced) snprintf(dateBuf, sizeof(dateBuf), "%02d / %02d / %04d", dd, mo, yy);
    else snprintf(dateBuf, sizeof(dateBuf), "UPTIME (NO WIFI)");
    cv.setTextSize(1);
    cv.setTextColor(rgb565(180, 120, 70));
    int dw = strlen(dateBuf) * 6;
    cv.setCursor((240 - dw) / 2, 206);
    cv.print(dateBuf);
}

// =============================================================================
// MODE 4: AESTHETIC 3D NEON GALAXY VORTEX (Depth-shaded floating particles)
// =============================================================================
inline void renderGalaxyMode(LGFX_Sprite& cv, uint32_t nowMs, int themeIdx) {
    struct Palette { uint8_t r1, g1, b1; uint8_t r2, g2, b2; };
    static const Palette PALS[4] = {
        {0, 240, 255,   150, 70, 255},   // Cyber Cyan -> Violet
        {255, 110, 190, 100, 180, 255},  // Sakura Pink -> Sky Blue
        {70, 255, 160,  0, 170, 255},    // Aurora Mint -> Ocean
        {255, 180, 50,  255, 70, 100},   // Solar Gold -> Crimson
    };
    const Palette& p = PALS[themeIdx % 4];
    int cx = 120, cy = 120;
    float t = nowMs * 0.00055f;

    // Gentle glowing central singularity halo (concentric soft rings)
    float breathe = 1.0f + 0.14f * sinf(nowMs * 0.003f);
    cv.drawCircle(cx, cy, (int)(16 * breathe), rgb565(p.r1 / 3, p.g1 / 3, p.b1 / 3));
    cv.fillCircle(cx, cy, (int)(9 * breathe), rgb565(p.r1, p.g1, p.b1));
    cv.fillCircle(cx, cy, (int)(4 * breathe), TFT_WHITE);

    // 3 spiral arms x 26 glowing stars orbiting in tilted 3D plane
    constexpr int ARMS = 3;
    constexpr int PER_ARM = 26;
    float tilt = 0.72f + sinf(t * 0.45f) * 0.18f;
    float cosTilt = cosf(tilt), sinTilt = sinf(tilt);

    for (int arm = 0; arm < ARMS; ++arm) {
        float armBase = arm * (2.0f * PI / ARMS);
        for (int i = 1; i <= PER_ARM; ++i) {
            float u = (float)i / PER_ARM;           // 0.04 .. 1.0 (inner -> outer)
            float rad = 14.0f + u * 96.0f;
            float ang = armBase + u * 3.4f - t * (2.0f - u * 0.9f);

            float x3 = cosf(ang) * rad;
            float y3 = sinf(ang) * rad * cosTilt;
            float z3 = sinf(ang) * rad * sinTilt;

            float persp = 260.0f / (260.0f - z3);
            int sx = cx + (int)(x3 * persp);
            int sy = cy + (int)(y3 * persp);
            if (sx < 2 || sx > 237 || sy < 2 || sy > 237) continue;

            // Smooth color blend along arm + depth brightness
            float bright = constrain(0.45f + (z3 / 110.0f) * 0.55f, 0.25f, 1.0f) * (1.0f - u * 0.35f);
            uint8_t r = (uint8_t)((p.r1 * (1.0f - u) + p.r2 * u) * bright);
            uint8_t g = (uint8_t)((p.g1 * (1.0f - u) + p.g2 * u) * bright);
            uint8_t b = (uint8_t)((p.b1 * (1.0f - u) + p.b2 * u) * bright);
            uint16_t col = rgb565(r, g, b);

            int sz = (z3 > 25.0f && i % 3 == 0) ? 2 : 1;
            if (sz == 2) {
                cv.fillCircle(sx, sy, 2, col);
                cv.drawPixel(sx, sy, TFT_WHITE);
            } else {
                cv.fillCircle(sx, sy, 1, col);
            }
        }
    }
}

// =============================================================================
// MODE 5: AESTHETIC CIRCULAR POMODORO TIMER (25 min Focus / 5 min Break)
// =============================================================================
struct PomodoroState {
    static constexpr uint32_t FOCUS_SEC = 25 * 60;
    static constexpr uint32_t BREAK_SEC = 5 * 60;
    bool running = false;
    bool isBreak = false;
    uint32_t remainingSec = FOCUS_SEC;
    uint32_t lastTickMs = 0;
    uint32_t cyclesDone = 0;
    uint32_t alertUntilMs = 0;
};

inline void updatePomodoroState(PomodoroState& pm, uint32_t nowMs) {
    if (!pm.running) {
        pm.lastTickMs = nowMs;
        return;
    }
    if (nowMs - pm.lastTickMs >= 1000) {
        pm.lastTickMs += 1000;
        if (pm.remainingSec > 0) pm.remainingSec--;
        if (pm.remainingSec == 0) {
            pm.alertUntilMs = nowMs + 4000;
            if (!pm.isBreak) {
                pm.cyclesDone++;
                pm.isBreak = true;
                pm.remainingSec = PomodoroState::BREAK_SEC;
            } else {
                pm.isBreak = false;
                pm.remainingSec = PomodoroState::FOCUS_SEC;
            }
        }
    }
}

inline void renderPomodoroMode(LGFX_Sprite& cv, const PomodoroState& pm, uint32_t nowMs) {
    int cx = 120, cy = 120;
    uint32_t total = pm.isBreak ? PomodoroState::BREAK_SEC : PomodoroState::FOCUS_SEC;
    float progress = (float)(total - pm.remainingSec) / (float)total;

    uint16_t accent = pm.isBreak ? rgb565(60, 235, 140) : rgb565(255, 110, 70);
    uint16_t track  = rgb565(40, 32, 30);

    // Subtle alert pulse when cycle completes
    if (nowMs < pm.alertUntilMs && ((nowMs / 250) % 2 == 0)) {
        accent = rgb565(255, 240, 120);
    }

    // Background track ring
    cv.drawArc(cx, cy, 98, 86, 0, 360, track);

    // Active progress arc starting from 12 o'clock (-90° == 270°)
    float sweep = progress * 360.0f;
    if (sweep > 1.0f) {
        if (sweep <= 90.0f) {
            cv.drawArc(cx, cy, 98, 86, 270.0f, 270.0f + sweep, accent);
        } else {
            cv.drawArc(cx, cy, 98, 86, 270.0f, 360.0f, accent);
            cv.drawArc(cx, cy, 98, 86, 0.0f, sweep - 90.0f, accent);
        }
    }

    // Top badge
    const char* label = pm.isBreak ? "BREAK" : "FOCUS";
    cv.setTextSize(2);
    cv.setTextColor(accent);
    cv.setCursor(cx - (int)(strlen(label) * 6), 66);
    cv.print(label);

    // Centered crisp MM:SS countdown
    char buf[12];
    snprintf(buf, sizeof(buf), "%02lu:%02lu",
             (unsigned long)(pm.remainingSec / 60),
             (unsigned long)(pm.remainingSec % 60));
    cv.setTextSize(4);
    cv.setTextColor(TFT_WHITE);
    cv.setCursor(cx - (int)(strlen(buf) * 12), 106);
    cv.print(buf);

    // Status line
    const char* st = pm.running ? "RUNNING" : "PAUSED";
    cv.setTextSize(1);
    cv.setTextColor(pm.running ? rgb565(120, 255, 160) : rgb565(180, 180, 190));
    cv.setCursor(cx - (int)(strlen(st) * 3), 152);
    cv.print(st);

    // Completed cycle dots (up to 4)
    for (int i = 0; i < 4; ++i) {
        int dx = cx - 24 + i * 16;
        if (i < (int)(pm.cyclesDone % 5)) cv.fillCircle(dx, 174, 4, accent);
        else cv.drawCircle(dx, 174, 4, rgb565(90, 90, 100));
    }
}
