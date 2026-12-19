#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <AnimatedGIF.h>
#include <LovyanGFX.hpp>
#include <vector>

// =============================================================================
// GIF PLAYER (Reads .gif files from LittleFS, decodes to 240x240 RGB565 sprite)
// =============================================================================
static AnimatedGIF gifDecoder;
static File gifFile;
static LGFX_Sprite* gifTargetSprite = nullptr;
static int gifOffsetX = 0;
static int gifOffsetY = 0;
static bool gifIsOpen = false;
static uint32_t gifNextFrameMs = 0;

static void* gifOpenFile(const char* fname, int32_t* pSize) {
    gifFile = LittleFS.open(fname, "r");
    if (!gifFile) return nullptr;
    *pSize = gifFile.size();
    return &gifFile;
}

static void gifCloseFile(void* handle) {
    File* f = static_cast<File*>(handle);
    if (f && *f) f->close();
}

static int32_t gifReadFile(GIFFILE* pFile, uint8_t* pBuf, int32_t iLen) {
    File* f = static_cast<File*>(pFile->fHandle);
    if (!f) return 0;
    int32_t avail = pFile->iSize - pFile->iPos;
    if (iLen > avail) iLen = avail;
    if (iLen <= 0) return 0;
    int32_t n = f->read(pBuf, iLen);
    pFile->iPos += n;
    return n;
}

static int32_t gifSeekFile(GIFFILE* pFile, int32_t iPosition) {
    File* f = static_cast<File*>(pFile->fHandle);
    if (!f) return 0;
    if (iPosition < 0) iPosition = 0;
    else if (iPosition >= pFile->iSize) iPosition = pFile->iSize - 1;
    pFile->iPos = iPosition;
    f->seek(iPosition);
    return iPosition;
}

static void gifDrawLine(GIFDRAW* pDraw) {
    if (!gifTargetSprite) return;
    uint8_t* s = pDraw->pPixels;
    int y = pDraw->iY + pDraw->y + gifOffsetY;
    if (y < 0 || y >= 240) return;

    int x0 = pDraw->iX + gifOffsetX;
    int width = pDraw->iWidth;
    if (pDraw->ucDisposalMethod == 2) {
        for (int x = 0; x < width; ++x) {
            if (s[x] == pDraw->ucTransparent) s[x] = pDraw->ucBackground;
        }
        pDraw->ucHasTransparency = 0;
    }

    uint16_t* pal = pDraw->pPalette;
    static uint16_t lineBuf[240];
    int drawW = width;
    if (x0 + drawW > 240) drawW = 240 - x0;
    if (drawW <= 0) return;

    if (pDraw->ucHasTransparency) {
        uint8_t tIdx = pDraw->ucTransparent;
        for (int x = 0; x < drawW; ++x) {
            int px = x0 + x;
            if (px < 0 || px >= 240) continue;
            if (s[x] != tIdx) {
                gifTargetSprite->drawPixel(px, y, pal[s[x]]);
            }
        }
    } else {
        int start = (x0 < 0) ? -x0 : 0;
        int len = drawW - start;
        if (len <= 0) return;
        for (int x = 0; x < len; ++x) {
            lineBuf[x] = pal[s[start + x]];
        }
        gifTargetSprite->pushImage(x0 + start, y, len, 1, lineBuf);
    }
}

class GifManager {
public:
    std::vector<String> files;
    int currentIdx = 0;

    void begin(LGFX_Sprite* sprite) {
        gifTargetSprite = sprite;
        gifDecoder.begin(LITTLE_ENDIAN_PIXELS);
        refreshList();
    }

    void refreshList() {
        files.clear();
        File root = LittleFS.open("/");
        if (!root || !root.isDirectory()) return;
        File f = root.openNextFile();
        while (f) {
            String name = String(f.name());
            if (!name.startsWith("/")) name = "/" + name;
            String lower = name;
            lower.toLowerCase();
            if (!f.isDirectory() && lower.endsWith(".gif")) {
                files.push_back(name);
            }
            f = root.openNextFile();
        }
        if (currentIdx >= (int)files.size()) currentIdx = 0;
    }

    void closeCurrent() {
        if (gifIsOpen) {
            gifDecoder.close();
            gifIsOpen = false;
        }
    }

    bool openIndex(int idx) {
        closeCurrent();
        if (files.empty()) return false;
        currentIdx = (idx + (int)files.size()) % (int)files.size();
        const char* path = files[currentIdx].c_str();
        if (gifDecoder.open(path, gifOpenFile, gifCloseFile, gifReadFile, gifSeekFile, gifDrawLine)) {
            gifIsOpen = true;
            gifOffsetX = (240 - gifDecoder.getCanvasWidth()) / 2;
            gifOffsetY = (240 - gifDecoder.getCanvasHeight()) / 2;
            gifNextFrameMs = 0;
            if (gifTargetSprite) gifTargetSprite->fillSprite(TFT_BLACK);
            return true;
        }
        return false;
    }

    void nextGif() {
        if (!files.empty()) openIndex(currentIdx + 1);
    }

    void renderTick(uint32_t nowMs, const String& ipStr) {
        if (files.empty()) {
            gifTargetSprite->fillSprite(TFT_BLACK);
            gifTargetSprite->setTextSize(2);
            gifTargetSprite->setTextColor(TFT_CYAN);
            gifTargetSprite->setCursor(38, 72);
            gifTargetSprite->print("CHUA CO GIF");
            gifTargetSprite->setTextSize(1);
            gifTargetSprite->setTextColor(TFT_SILVER);
            gifTargetSprite->setCursor(26, 112);
            gifTargetSprite->print("Mo trinh duyet upload .gif:");
            gifTargetSprite->setTextSize(2);
            gifTargetSprite->setTextColor(TFT_YELLOW);
            int w = ipStr.length() * 12;
            gifTargetSprite->setCursor(max(4, (240 - w) / 2), 134);
            gifTargetSprite->print(ipStr);
            return;
        }

        if (!gifIsOpen) {
            if (!openIndex(currentIdx)) return;
        }

        if (nowMs >= gifNextFrameMs) {
            int delayMs = 0;
            int rc = gifDecoder.playFrame(false, &delayMs);
            if (rc == 0) {
                // Loop back to frame 0
                gifDecoder.reset();
                gifDecoder.playFrame(false, &delayMs);
            }
            if (delayMs < 20) delayMs = 66;
            gifNextFrameMs = nowMs + delayMs;
        }
    }
};
