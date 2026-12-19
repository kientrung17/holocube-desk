#pragma once
#include <Arduino.h>
#include <math.h>

// =============================================================================
// Display-independent Virtual Aquarium Engine (normalized 0.0 .. 1.0 space)
// Works identically on 128x64 OLED today and 240x240 ST7789 IPS HoloCube later!
// =============================================================================

struct Bubble {
    float x = 0.0f;
    float y = 0.0f;
    float speed = 0.0f;
    float radius = 0.015f;
    bool active = false;
};

struct FoodFlake {
    float x = 0.0f;
    float y = 0.0f;
    float vy = 0.0f;
    float phase = 0.0f;
    bool active = false;
};

struct Fish {
    float x = 0.5f;
    float y = 0.55f;
    float vx = 0.16f;
    float vy = 0.0f;
    float targetX = 0.75f;
    float targetY = 0.55f;
    bool facingRight = true;
    uint32_t nextWanderMs = 0;
    uint32_t eatAnimUntilMs = 0;
};

class AquariumEngine {
public:
    static constexpr int MAX_BUBBLES = 10;
    static constexpr int MAX_FOOD = 16;

    Fish fish;
    Bubble bubbles[MAX_BUBBLES];
    FoodFlake foods[MAX_FOOD];
    uint32_t eatenCount = 0;

    void begin() {
        randomSeed(esp_random());
        fish.x = 0.5f;
        fish.y = 0.55f;
        fish.facingRight = true;
        pickNewWanderTarget(millis());

        for (int i = 0; i < 4; ++i) {
            spawnBubble(random(15, 85) / 100.0f, random(25, 95) / 100.0f);
        }
    }

    void dropFood(int count = 5) {
        for (int n = 0; n < count; ++n) {
            for (int i = 0; i < MAX_FOOD; ++i) {
                if (!foods[i].active) {
                    foods[i].active = true;
                    foods[i].x = random(22, 78) / 100.0f;
                    foods[i].y = 0.06f + (random(0, 8) / 100.0f);
                    foods[i].vy = 0.045f + (random(0, 30) / 1000.0f);
                    foods[i].phase = random(0, 628) / 100.0f;
                    break;
                }
            }
        }
    }

    int activeFoodCount() const {
        int c = 0;
        for (int i = 0; i < MAX_FOOD; ++i) {
            if (foods[i].active) ++c;
        }
        return c;
    }

    void update(float dt, uint32_t nowMs) {
        if (dt > 0.1f) dt = 0.1f;

        // 1. Update food flakes (slow sinking with water drift)
        for (int i = 0; i < MAX_FOOD; ++i) {
            if (!foods[i].active) continue;
            foods[i].y += foods[i].vy * dt;
            foods[i].x += sinf(nowMs * 0.004f + foods[i].phase) * 0.03f * dt;
            foods[i].x = constrain(foods[i].x, 0.08f, 0.92f);
            if (foods[i].y > 0.90f) {
                foods[i].y = 0.90f; // Rests gently near bottom until eaten
            }
        }

        // 2. Fish AI: chase nearest food flake, else wander peacefully across mid/upper tank
        int nearestFood = findNearestFood();
        float maxSpeed = 0.24f;
        if (nearestFood >= 0) {
            fish.targetX = foods[nearestFood].x;
            fish.targetY = foods[nearestFood].y;
            maxSpeed = 0.75f; // Dash fast to eat!
        } else if (nowMs >= fish.nextWanderMs ||
                   (fabsf(fish.targetX - fish.x) < 0.05f && fabsf(fish.targetY - fish.y) < 0.05f)) {
            pickNewWanderTarget(nowMs);
        }

        float dx = fish.targetX - fish.x;
        float dy = fish.targetY - fish.y;
        float dist = sqrtf(dx * dx + dy * dy);

        if (dist > 0.005f) {
            float desiredVx = (dx / dist) * maxSpeed;
            float desiredVy = (dy / dist) * maxSpeed;
            float blend = (nearestFood >= 0) ? 10.0f : 3.0f;
            fish.vx += (desiredVx - fish.vx) * min(1.0f, blend * dt);
            fish.vy += (desiredVy - fish.vy) * min(1.0f, blend * dt);
        }

        fish.x += fish.vx * dt;
        fish.y += fish.vy * dt + sinf(nowMs * 0.005f) * 0.015f * dt;
        fish.x = constrain(fish.x, 0.16f, 0.84f);
        fish.y = constrain(fish.y, 0.14f, 0.72f);

        if (fabsf(fish.vx) > 0.015f) {
            fish.facingRight = (fish.vx >= 0.0f);
        }

        // 3. Check eating collision
        float mouthX = fish.x + (fish.facingRight ? 0.09f : -0.09f);
        for (int i = 0; i < MAX_FOOD; ++i) {
            if (!foods[i].active) continue;
            float fx = foods[i].x - mouthX;
            float fy = foods[i].y - fish.y;
            if (fx * fx + fy * fy < 0.0065f) {
                foods[i].active = false;
                eatenCount++;
                fish.eatAnimUntilMs = nowMs + 220;
                spawnBubble(mouthX, fish.y - 0.04f);
            }
        }

        // 4. Update rising bubbles & ambient spawning
        if (nowMs >= nextBubbleMs) {
            nextBubbleMs = nowMs + random(700, 1800);
            float bx = (random(0, 10) < 6)
                           ? (fish.x + (fish.facingRight ? 0.08f : -0.08f))
                           : (random(12, 88) / 100.0f);
            float by = (random(0, 10) < 6) ? (fish.y - 0.03f) : 0.92f;
            spawnBubble(bx, by);
        }

        for (int i = 0; i < MAX_BUBBLES; ++i) {
            if (!bubbles[i].active) continue;
            bubbles[i].y -= bubbles[i].speed * dt;
            bubbles[i].x += sinf(nowMs * 0.006f + i * 1.3f) * 0.025f * dt;
            if (bubbles[i].y < 0.03f) {
                bubbles[i].active = false;
            }
        }
    }

private:
    uint32_t nextBubbleMs = 0;

    int findNearestFood() const {
        int best = -1;
        float bestD2 = 999.0f;
        for (int i = 0; i < MAX_FOOD; ++i) {
            if (!foods[i].active) continue;
            float dx = foods[i].x - fish.x;
            float dy = foods[i].y - fish.y;
            float d2 = dx * dx + dy * dy;
            if (d2 < bestD2) {
                bestD2 = d2;
                best = i;
            }
        }
        return best;
    }

    void pickNewWanderTarget(uint32_t nowMs) {
        fish.targetX = random(20, 80) / 100.0f;
        fish.targetY = random(22, 68) / 100.0f;
        fish.nextWanderMs = nowMs + random(1800, 3800);
    }

    void spawnBubble(float x, float y) {
        for (int i = 0; i < MAX_BUBBLES; ++i) {
            if (!bubbles[i].active) {
                bubbles[i].active = true;
                bubbles[i].x = constrain(x, 0.06f, 0.94f);
                bubbles[i].y = constrain(y, 0.10f, 0.95f);
                bubbles[i].speed = 0.12f + (random(0, 80) / 1000.0f);
                bubbles[i].radius = (random(0, 2) == 0) ? 0.014f : 0.024f;
                return;
            }
        }
    }
};
