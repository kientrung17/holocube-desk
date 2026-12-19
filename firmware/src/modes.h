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

inline void drawSinuousFish(LGFX_Sprite& cv, float cx, float cy, bool facingRight, bool chomping,
                            uint32_t nowMs, uint16_t bodyCol, uint16_t finCol, uint16_t accentCol,
                            float speedBoost) {
    float dir = facingRight ? 1.0f : -1.0f;
    float t = nowMs * (0.0085f + speedBoost * 0.006f);

    // 7-segment articulated spine traveling sine wave from head (0) to tail tip (6)
    constexpr int SEGS = 7;
    const float widths[SEGS] = {8.5f, 10.5f, 9.0f, 6.8f, 4.4f, 2.2f, 1.0f};
    const float stepX = 6.2f;
    float sx[SEGS], sy[SEGS];

    for (int i = 0; i < SEGS; ++i) {
        // Head wobbles slightly, tail whips smoothly!
        float amp = 1.2f + i * i * 0.28f;
        float sway = sinf(t - i * 0.72f) * amp;
        sx[i] = cx + dir * (16.0f - i * stepX);
        sy[i] = cy + sway;
    }

    // 1. Forked flowing tail fin (drawn behind body)
    float tx0 = sx[SEGS - 1], ty0 = sy[SEGS - 1];
    float tailWhip = sinf(t - 5.2f) * 7.5f;
    float tailX = tx0 - dir * 13.0f;
    cv.fillTriangle((int)tx0, (int)ty0, (int)tailX, (int)(ty0 - 11 + tailWhip * 0.4f),
                    (int)(tx0 - dir * 5.0f), (int)(ty0 + tailWhip * 0.2f), finCol);
    cv.fillTriangle((int)tx0, (int)ty0, (int)tailX, (int)(ty0 + 11 + tailWhip * 0.4f),
                    (int)(tx0 - dir * 5.0f), (int)(ty0 + tailWhip * 0.2f), finCol);

    // 2. Dorsal fin (top flowing ridge)
    cv.fillTriangle((int)sx[1], (int)(sy[1] - 8), (int)sx[3], (int)(sy[3] - 6),
                    (int)(sx[2] - dir * 3.0f), (int)(sy[2] - 16), finCol);

    // 3. Flapping pectoral fin (mid-body)
    float flap = sinf(t * 1.1f) * 5.0f;
    cv.fillTriangle((int)sx[1], (int)(sy[1] + 2), (int)sx[2], (int)(sy[2] + 6),
                    (int)(sx[2] - dir * 6.0f), (int)(sy[2] + 12 + flap), accentCol);

    // 4. Tapered sinuous body segments + bright belly/stripe glow
    for (int i = SEGS - 1; i >= 0; --i) {
        int r = (int)roundf(widths[i]);
        cv.fillCircle((int)sx[i], (int)sy[i], r, bodyCol);
        if (i == 2 || i == 3) {
            cv.drawFastVLine((int)sx[i], (int)(sy[i] - r + 2), r * 2 - 4, accentCol);
        }
    }

    // 5. Cute glowing eye + mouth (chomps open when eating!)
    int ex = (int)(sx[0] + dir * 2.5f);
    int ey = (int)(sy[0] - 2.5f);
    cv.fillCircle(ex, ey, 3, TFT_WHITE);
    cv.fillCircle(ex + (int)dir, ey, 1, TFT_BLACK);

    if (chomping) {
        int mx = (int)(sx[0] + dir * 8.0f);
        int my = (int)(sy[0] + 2.0f);
        cv.fillTriangle(mx, my, mx + (int)(dir * 6), my - 5, mx + (int)(dir * 6), my + 5, TFT_BLACK);
    }
}

inline void drawCrab(LGFX_Sprite& cv, uint32_t nowMs) {
    // Walks gently left and right along seabed (X = 48 .. 192)
    float walkPhase = nowMs * 0.00075f;
    int cx = 120 + (int)(sinf(walkPhase) * 62.0f);
    int cy = 224;
    float step = nowMs * 0.015f;

    uint16_t shellCol = rgb565(255, 85, 55);
    uint16_t clawCol  = rgb565(255, 130, 60);
    uint16_t eyeCol   = TFT_WHITE;

    // Scuttling legs (3 per side, alternating wave)
    for (int side = -1; side <= 1; side += 2) {
        for (int l = 0; l < 3; ++l) {
            float lift = sinf(step + l * 1.4f + (side > 0 ? 1.5f : 0.0f)) * 2.5f;
            int bx = cx + side * (8 + l * 2);
            int kx = cx + side * (14 + l * 3);
            int ky = cy + 2 + l * 2 - (int)lift;
            int fx = cx + side * (16 + l * 3);
            int fy = 235 - max(0, (int)lift);
            cv.drawLine(bx, cy + 2, kx, ky, clawCol);
            cv.drawLine(kx, ky, fx, fy, clawCol);
        }
    }

    // Waving claws (two little pincers up top)
    float clawWave = sinf(nowMs * 0.0045f) * 3.5f;
    int snip = (int)(fabsf(sinf(nowMs * 0.006f)) * 3.0f);
    for (int side = -1; side <= 1; side += 2) {
        int ax = cx + side * 11;
        int ay = cy - 4;
        int px = cx + side * 17;
        int py = cy - 11 + (int)(side * clawWave * 0.5f);
        cv.drawLine(ax, ay, px, py, clawCol);
        cv.fillCircle(px, py, 4, shellCol);
        // Open pincer notch
        cv.drawLine(px, py, px + side * 4, py - 3 - snip, TFT_BLACK);
    }

    // Oval shell body
    cv.fillRoundRect(cx - 12, cy - 6, 24, 13, 6, shellCol);
    cv.fillRoundRect(cx - 9, cy - 4, 18, 5, 2, rgb565(255, 135, 95)); // highlight

    // Stalked cute eyes
    cv.drawLine(cx - 5, cy - 6, cx - 6, cy - 11, shellCol);
    cv.drawLine(cx + 5, cy - 6, cx + 6, cy - 11, shellCol);
    cv.fillCircle(cx - 6, cy - 11, 2, eyeCol);
    cv.fillCircle(cx + 6, cy - 11, 2, eyeCol);
    cv.drawPixel(cx - 6, cy - 11, TFT_BLACK);
    cv.drawPixel(cx + 6, cy - 11, TFT_BLACK);
}

inline void drawJellyfish(LGFX_Sprite& cv, uint32_t nowMs) {
    // Rhythmic pulsing jellyfish drifting gracefully on the left/upper side
    float t = nowMs * 0.001f;
    float pulse = sinf(t * 2.4f); // +1 = contracted/thrust, -1 = relaxed
    float jx = 56.0f + sinf(t * 0.45f) * 28.0f + cosf(t * 0.19f) * 14.0f;
    float jy = 86.0f + sinf(t * 0.55f) * 24.0f - max(0.0f, pulse) * 5.0f;

    uint16_t bellCol = rgb565(235, 95, 255);
    uint16_t coreCol = rgb565(255, 185, 255);
    uint16_t tentCol = rgb565(170, 90, 255);

    int rx = 14 - (int)(pulse * 3.0f);
    int ry = 10 + (int)(pulse * 2.5f);

    // 4 sinuous trailing tentacles
    for (int i = 0; i < 4; ++i) {
        int offX = (i - 1) * 7 - 3;
        float px = jx + offX;
        float py = jy + ry * 0.3f;
        for (int s = 1; s <= 6; ++s) {
            float sway = sinf(t * 3.6f - s * 0.85f + i * 1.1f) * (2.5f + s * 0.6f);
            float nx = jx + offX + sway;
            float ny = jy + ry * 0.3f + s * 5.8f;
            cv.drawLine((int)px, (int)py, (int)nx, (int)ny, (s <= 3) ? bellCol : tentCol);
            px = nx;
            py = ny;
        }
    }

    // Translucent-look neon bell dome
    cv.fillEllipse((int)jx, (int)jy, rx, ry, bellCol);
    cv.fillRect((int)jx - rx - 1, (int)jy + 1, rx * 2 + 2, ry + 2, TFT_BLACK); // flat skirt cut
    cv.fillEllipse((int)jx, (int)(jy - 2), rx - 5, max(2, ry - 4), coreCol); // inner glow
    // Scalloped skirt dots
    for (int k = -1; k <= 1; ++k) {
        cv.fillCircle((int)jx + k * (rx / 2), (int)jy + 1, 2, coreCol);
    }
}

inline void renderAquariumMode(LGFX_Sprite& cv, AquariumEngine& aq, uint32_t nowMs, int hourOfDay) {
    // Dynamic theme by time of day (kept high-contrast on pure black for prism)
    uint16_t fishCol   = rgb565(0, 235, 255);    // Day: Electric cyan
    uint16_t finCol    = rgb565(0, 145, 255);
    uint16_t accentCol = rgb565(255, 230, 80);
    uint16_t bubbleCol = rgb565(80, 180, 255);
    uint16_t weedCol   = rgb565(0, 210, 110);
    uint16_t foodCol   = rgb565(255, 200, 40);

    if (hourOfDay >= 17 && hourOfDay < 20) {     // Sunset: Warm coral/gold
        fishCol   = rgb565(255, 130, 60);
        finCol    = rgb565(255, 70, 120);
        accentCol = rgb565(255, 235, 130);
        bubbleCol = rgb565(255, 200, 120);
        weedCol   = rgb565(180, 90, 255);
    } else if (hourOfDay >= 21 || hourOfDay < 6) { // Night: Bioluminescent glow
        fishCol   = rgb565(90, 255, 200);
        finCol    = rgb565(0, 180, 255);
        accentCol = rgb565(255, 140, 255);
        bubbleCol = rgb565(100, 140, 255);
        weedCol   = rgb565(0, 160, 140);
    }

    // Subtle glowing seabed horizon
    cv.drawFastHLine(12, 236, 216, rgb565(0, 75, 95));

    // Background seaweed
    drawSeaweed240(cv, 22, 52, nowMs, 0.0f, weedCol);
    drawSeaweed240(cv, 36, 34, nowMs, 1.3f, weedCol);
    drawSeaweed240(cv, 198, 56, nowMs, 2.2f, weedCol);
    drawSeaweed240(cv, 214, 36, nowMs, 3.6f, weedCol);

    // Rising bubbles
    for (int i = 0; i < AquariumEngine::MAX_BUBBLES; ++i) {
        if (!aq.bubbles[i].active) continue;
        int bx = (int)(aq.bubbles[i].x * 239.0f);
        int by = (int)(aq.bubbles[i].y * 239.0f);
        int r  = (aq.bubbles[i].radius > 0.018f) ? 4 : 2;
        cv.drawCircle(bx, by, r, bubbleCol);
        cv.drawPixel(bx - r / 2, by - r / 2, TFT_WHITE);
    }

    // Pulsing bioluminescent jellyfish
    drawJellyfish(cv, nowMs);

    // Falling food flakes (glowing orange/gold)
    for (int i = 0; i < AquariumEngine::MAX_FOOD; ++i) {
        if (!aq.foods[i].active) continue;
        int fx = (int)(aq.foods[i].x * 239.0f);
        int fy = (int)(aq.foods[i].y * 239.0f);
        cv.fillCircle(fx, fy, 3, foodCol);
        cv.fillCircle(fx, fy, 1, TFT_WHITE);
    }

    // Sinuous articulated swimming fish "Teo"
    bool chomping = (nowMs < aq.fish.eatAnimUntilMs);
    float speedMag = sqrtf(aq.fish.vx * aq.fish.vx + aq.fish.vy * aq.fish.vy);
    float fx = constrain(aq.fish.x * 239.0f, 34.0f, 206.0f);
    float fy = constrain(aq.fish.y * 239.0f, 36.0f, 196.0f);
    drawSinuousFish(cv, fx, fy, aq.fish.facingRight, chomping, nowMs,
                    chomping ? rgb565(255, 250, 120) : fishCol, finCol, accentCol, speedMag);

    // Cute scuttling crab along the bottom seabed
    drawCrab(cv, nowMs);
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
// MODE 4: 3D WIREFRAME GLOBE / ARC REACTOR (SCI-FI HOLOGRAM)
// =============================================================================
inline void renderReactor3DMode(LGFX_Sprite& cv, uint32_t nowMs, int themeIdx) {
    // Color themes toggled by EC11 click
    static const uint16_t PRIMARY[4]   = {rgb565(0, 235, 255), rgb565(255, 80, 180), rgb565(80, 255, 130), rgb565(255, 175, 40)};
    static const uint16_t SECONDARY[4] = {rgb565(0, 95, 150),  rgb565(120, 25, 95),  rgb565(20, 100, 55),  rgb565(130, 60, 10)};
    uint16_t cMain = PRIMARY[themeIdx % 4];
    uint16_t cDim  = SECONDARY[themeIdx % 4];

    int cx = 120, cy = 120;
    float t = nowMs * 0.001f;

    // 1. Outer counter-rotating Arc Reactor segmented ring
    cv.drawCircle(cx, cy, 98, cDim);
    for (int i = 0; i < 8; ++i) {
        float a0 = (i * 45.0f) + t * 28.0f;
        cv.drawArc(cx, cy, 93, 87, a0, a0 + 26.0f, cMain);
    }

    // 2. True 3D rotating wireframe sphere (latitude + longitude lines)
    float rotY = t * 0.9f;
    float rotX = 0.45f + sinf(t * 0.4f) * 0.25f;
    float cosY = cosf(rotY), sinY = sinf(rotY);
    float cosX = cosf(rotX), sinX = sinf(rotX);
    float R = 64.0f;

    auto project = [&](float x, float y, float z, int& sx, int& sy, float& outZ) {
        // Rotate around Y
        float x1 = x * cosY + z * sinY;
        float z1 = -x * sinY + z * cosY;
        // Rotate around X
        float y2 = y * cosX - z1 * sinX;
        float z2 = y * sinX + z1 * cosX;
        float persp = 220.0f / (220.0f - z2);
        sx = cx + (int)(x1 * persp);
        sy = cy + (int)(y2 * persp);
        outZ = z2;
    };

    // Latitude rings
    for (int lat = -60; lat <= 60; lat += 30) {
        float phi = lat * PI / 180.0f;
        float rLat = R * cosf(phi);
        float y = R * sinf(phi);
        int px0 = 0, py0 = 0; float pz0 = 0;
        for (int s = 0; s <= 24; ++s) {
            float th = (s * 2.0f * PI) / 24.0f;
            int sx, sy; float sz;
            project(rLat * cosf(th), y, rLat * sinf(th), sx, sy, sz);
            if (s > 0) cv.drawLine(px0, py0, sx, sy, (sz > 0) ? cMain : cDim);
            px0 = sx; py0 = sy; pz0 = sz;
        }
        (void)pz0;
    }

    // Longitude meridians
    for (int lon = 0; lon < 6; ++lon) {
        float th = (lon * PI) / 6.0f;
        int px0 = 0, py0 = 0; float pz0 = 0;
        for (int s = 0; s <= 24; ++s) {
            float phi = (s * 2.0f * PI) / 24.0f;
            float x = R * cosf(phi) * cosf(th);
            float y = R * sinf(phi);
            float z = R * cosf(phi) * sinf(th);
            int sx, sy; float sz;
            project(x, y, z, sx, sy, sz);
            if (s > 0) cv.drawLine(px0, py0, sx, sy, (sz > 0) ? cMain : cDim);
            px0 = sx; py0 = sy; pz0 = sz;
        }
        (void)pz0;
    }

    // Glowing reactor core pulse
    float coreR = 11.0f + 3.0f * sinf(t * 4.0f);
    cv.fillCircle(cx, cy, (int)coreR, cMain);
    cv.fillCircle(cx, cy, (int)(coreR * 0.5f), TFT_WHITE);
}
