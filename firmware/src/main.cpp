/**
 * HoloCube "Teo" — Milestone 1B: Hardware Bring-Up + Local Web Audio Lab
 *
 * Exposes a local web UI + HTTP endpoints for automated acoustic testing:
 *  - GET  /         : Web dashboard (play test melody, record & play back mic WAV, live stats)
 *  - GET  /beep     : Plays 3-note chime on MAX98357A + 3525 speaker
 *  - GET  /rec.wav  : Records 2.0s of 16kHz 16-bit PCM from INMP441 and returns WAV file
 *  - POST /play     : Receives raw 16kHz 16-bit mono PCM (or WAV) and plays it on speaker
 *  - GET  /diag     : Returns JSON with raw INMP441 sample stats, EC11, and 49E readings
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LovyanGFX.hpp>
#include <driver/i2s.h>
#include <math.h>

#include "pins.h"
#include "secrets.h"

// =============================================================================
// 1. LOVYANGFX ST7789 240x240 CONFIGURATION
// =============================================================================
class HoloDisplay : public lgfx::LGFX_Device {
    lgfx::Panel_ST7789 _panel;
    lgfx::Bus_SPI      _bus;
    lgfx::Light_PWM    _light;

public:
    HoloDisplay() {
        {
            auto cfg = _bus.config();
            cfg.spi_host    = SPI2_HOST;
            cfg.spi_mode    = 3;
            cfg.freq_write  = 40000000;
            cfg.freq_read   = 16000000;
            cfg.spi_3wire   = true;
            cfg.use_lock    = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;
            cfg.pin_sclk    = PIN_LCD_SCL;
            cfg.pin_mosi    = PIN_LCD_SDA;
            cfg.pin_miso    = -1;
            cfg.pin_dc      = PIN_LCD_DC;
            _bus.config(cfg);
            _panel.setBus(&_bus);
        }
        {
            auto cfg = _panel.config();
            cfg.pin_cs       = -1;
            cfg.pin_rst      = PIN_LCD_RST;
            cfg.pin_busy     = -1;
            cfg.panel_width  = 240;
            cfg.panel_height = 240;
            cfg.offset_x     = 0;
            cfg.offset_y     = 0;
            cfg.invert       = true;
            cfg.rgb_order    = false;
            cfg.bus_shared   = false;
            _panel.config(cfg);
        }
        {
            auto cfg = _light.config();
            cfg.pin_bl      = PIN_LCD_BL;
            cfg.invert      = false;
            cfg.freq        = 12000;
            cfg.pwm_channel = 7;
            _light.config(cfg);
            _panel.setLight(&_light);
        }
        setPanel(&_panel);
    }
};

HoloDisplay lcd;
LGFX_Sprite canvas(&lcd);
WebServer server(80);
String ipStr = "Connecting...";

// =============================================================================
// 2. AUDIO ENGINE (I2S0 = INMP441 Mic, I2S1 = MAX98357A Speaker)
// =============================================================================
constexpr int AUDIO_SR = 16000;

void initAudio() {
    i2s_config_t spkCfg = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = AUDIO_SR,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 6,
        .dma_buf_len = 256,
        .use_apll = false,
        .tx_desc_auto_clear = true,
        .fixed_mclk = 0
    };
    i2s_pin_config_t spkPins = {
        .bck_io_num = PIN_AMP_BCLK,
        .ws_io_num = PIN_AMP_LRC,
        .data_out_num = PIN_AMP_DIN,
        .data_in_num = I2S_PIN_NO_CHANGE
    };
    i2s_driver_install(I2S_NUM_1, &spkCfg, 0, nullptr);
    i2s_set_pin(I2S_NUM_1, &spkPins);

    i2s_config_t micCfg = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = AUDIO_SR,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 6,
        .dma_buf_len = 256,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };
    i2s_pin_config_t micPins = {
        .bck_io_num = PIN_MIC_SCK,
        .ws_io_num = PIN_MIC_WS,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = PIN_MIC_SD
    };
    i2s_driver_install(I2S_NUM_0, &micCfg, 0, nullptr);
    i2s_set_pin(I2S_NUM_0, &micPins);
}

void playTone(float freqHz, int durationMs, float amplitude = 0.35f) {
    int totalFrames = (AUDIO_SR * durationMs) / 1000;
    int16_t buf[256];
    int sent = 0;
    while (sent < totalFrames) {
        int frames = min(128, totalFrames - sent);
        for (int i = 0; i < frames; ++i) {
            float t = (float)(sent + i) / AUDIO_SR;
            float env = 1.0f;
            if (sent + i < 80) env = (float)(sent + i) / 80.0f;
            else if (totalFrames - (sent + i) < 80) env = (float)(totalFrames - (sent + i)) / 80.0f;
            int16_t s = (int16_t)(sinf(2.0f * PI * freqHz * t) * 32767.0f * amplitude * env);
            buf[2 * i]     = s;
            buf[2 * i + 1] = s;
        }
        size_t written = 0;
        i2s_write(I2S_NUM_1, buf, frames * 2 * sizeof(int16_t), &written, pdMS_TO_TICKS(100));
        sent += frames;
    }
    memset(buf, 0, sizeof(buf));
    size_t written = 0;
    for (int k = 0; k < 4; ++k) {
        i2s_write(I2S_NUM_1, buf, sizeof(buf), &written, pdMS_TO_TICKS(100));
    }
}

void playMonoPcm16(const int16_t* pcm, size_t numSamples) {
    int16_t stereo[256];
    size_t idx = 0;
    while (idx < numSamples) {
        size_t frames = min((size_t)128, numSamples - idx);
        for (size_t i = 0; i < frames; ++i) {
            stereo[2 * i]     = pcm[idx + i];
            stereo[2 * i + 1] = pcm[idx + i];
        }
        size_t written = 0;
        i2s_write(I2S_NUM_1, stereo, frames * 2 * sizeof(int16_t), &written, pdMS_TO_TICKS(100));
        idx += frames;
    }
    memset(stereo, 0, sizeof(stereo));
    size_t written = 0;
    for (int k = 0; k < 4; ++k) {
        i2s_write(I2S_NUM_1, stereo, sizeof(stereo), &written, pdMS_TO_TICKS(100));
    }
}

// =============================================================================
// 3. ENCODER & HALL SENSOR STATE
// =============================================================================
volatile int32_t encCount = 0;
volatile uint8_t encPrev = 0;
int hallBaseline = 2048;
bool lastSwState = HIGH;
int clickCount = 0;
int lastMicLvl = 0;

void IRAM_ATTR onEncoderISR() {
    uint8_t cur = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
    uint8_t comb = (encPrev << 2) | cur;
    if (comb == 0b1101 || comb == 0b0100 || comb == 0b0010 || comb == 0b1011) encCount++;
    if (comb == 0b1110 || comb == 0b0111 || comb == 0b0001 || comb == 0b1000) encCount--;
    encPrev = cur;
}

int readHallAvg() {
    int sum = 0;
    for (int i = 0; i < 8; ++i) sum += analogRead(PIN_HALL_OUT);
    return sum / 8;
}

int readMicLevel(int32_t* outRawMin = nullptr, int32_t* outRawMax = nullptr, int32_t* outMean = nullptr) {
    int32_t samples[256];
    size_t bytesRead = 0;
    if (i2s_read(I2S_NUM_0, samples, sizeof(samples), &bytesRead, pdMS_TO_TICKS(20)) != ESP_OK || bytesRead == 0) {
        return 0;
    }
    int count = bytesRead / sizeof(int32_t);
    int64_t mean = 0;
    int32_t rmin = INT32_MAX, rmax = INT32_MIN;
    for (int i = 0; i < count; ++i) {
        int32_t v = samples[i] >> 14; // Top 18 bits of 32-bit I2S frame
        mean += v;
        if (v < rmin) rmin = v;
        if (v > rmax) rmax = v;
    }
    mean /= count;
    int64_t acSum = 0;
    for (int i = 0; i < count; ++i) {
        acSum += abs((samples[i] >> 14) - (int32_t)mean);
    }
    if (outRawMin) *outRawMin = rmin;
    if (outRawMax) *outRawMax = rmax;
    if (outMean)   *outMean   = (int32_t)mean;
    return constrain((int)(acSum / count) / 10, 0, 100);
}

// =============================================================================
// 4. WEB AUDIO DIAGNOSTIC LAB
// =============================================================================
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="vi"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>HoloCube Audio Debug Lab</title>
<style>
  body{font-family:system-ui,sans-serif;background:#0b1120;color:#e2e8f0;padding:20px;max-width:640px;margin:0 auto}
  h2{color:#38bdf8;text-align:center}
  .card{background:#1e293b;border:1px solid #334155;border-radius:14px;padding:16px;margin-bottom:14px}
  button{padding:11px 16px;margin:5px;border:0;border-radius:10px;font-weight:700;cursor:pointer;font-size:14px}
  .b1{background:#f59e0b;color:#0f172a} .b2{background:#22c55e;color:#0f172a} .b3{background:#38bdf8;color:#0f172a}
  pre{background:#0f172a;padding:12px;border-radius:10px;overflow:auto;font-size:13px;color:#34d399}
  audio{width:100%;margin-top:10px}
</style></head><body>
<h2>HoloCube — Phòng Lab Test Loa &amp; Mic</h2>
<div class="card">
  <button class="b1" onclick="fetch('/beep')">1. Phát nhạc Đô-Mi-Son (Test Loa)</button>
  <button class="b2" onclick="recMic()">2. Thu âm 2 giây từ INMP441 &amp; Nghe lại</button>
  <button class="b3" onclick="checkDiag()">3. Đọc thông số thô Mic / EC11 / 49E</button>
  <audio id="player" controls></audio>
</div>
<div class="card">
  <pre id="log">Sẵn sàng test...</pre>
</div>
<script>
async function recMic(){
  document.getElementById('log').innerText = 'Đang thu âm 2 giây từ Mic INMP441... hãy nói vào mic!';
  const p = document.getElementById('player');
  p.src = '/rec.wav?t=' + Date.now();
  p.load();
  p.onloadeddata = () => {
    document.getElementById('log').innerText = 'Thu xong! Bấm nút Play ở trên để nghe lại giọng bạn.';
  };
}
async function checkDiag(){
  const r = await fetch('/diag');
  document.getElementById('log').innerText = JSON.stringify(await r.json(), null, 2);
}
</script></body></html>
)rawliteral";

void writeWavHeader(uint8_t* hdr, uint32_t dataBytes) {
    uint32_t fileSize = dataBytes + 36;
    uint32_t byteRate = AUDIO_SR * 2;
    memcpy(hdr, "RIFF", 4);
    memcpy(hdr + 4, &fileSize, 4);
    memcpy(hdr + 8, "WAVEfmt ", 8);
    uint32_t fmtLen = 16; uint16_t fmt = 1, ch = 1, align = 2, bps = 16;
    uint32_t sr = AUDIO_SR;
    memcpy(hdr + 16, &fmtLen, 4);
    memcpy(hdr + 20, &fmt, 2);
    memcpy(hdr + 22, &ch, 2);
    memcpy(hdr + 24, &sr, 4);
    memcpy(hdr + 28, &byteRate, 4);
    memcpy(hdr + 32, &align, 2);
    memcpy(hdr + 34, &bps, 2);
    memcpy(hdr + 36, "data", 4);
    memcpy(hdr + 40, &dataBytes, 4);
}

void handleRecWav() {
    // Record 2.0 seconds (32000 samples = 64KB) in PSRAM
    constexpr size_t N = AUDIO_SR * 2;
    int16_t* pcm = (int16_t*)ps_malloc(N * sizeof(int16_t));
    if (!pcm) {
        server.send(500, "text/plain", "PSRAM alloc failed");
        return;
    }

    // Flush stale DMA buffers
    int32_t raw[256];
    size_t br = 0;
    for (int k = 0; k < 4; ++k) i2s_read(I2S_NUM_0, raw, sizeof(raw), &br, pdMS_TO_TICKS(20));

    // Optional: if ?tone=1 is passed, play a 1000Hz tone on speaker DURING recording for acoustic loopback!
    bool playRefTone = server.hasArg("tone") && server.arg("tone") == "1";
    int16_t stereo[256];

    size_t idx = 0;
    float dcEst = 0.0f;
    while (idx < N) {
        if (playRefTone) {
            for (int i = 0; i < 128; ++i) {
                float t = (float)(idx + i) / AUDIO_SR;
                int16_t s = (int16_t)(sinf(2.0f * PI * 1000.0f * t) * 12000.0f);
                stereo[2 * i] = s;
                stereo[2 * i + 1] = s;
            }
            size_t bw = 0;
            i2s_write(I2S_NUM_1, stereo, sizeof(stereo), &bw, pdMS_TO_TICKS(20));
        }

        size_t chunk = min((size_t)256, N - idx);
        if (i2s_read(I2S_NUM_0, raw, chunk * sizeof(int32_t), &br, pdMS_TO_TICKS(50)) == ESP_OK) {
            size_t got = br / sizeof(int32_t);
            for (size_t i = 0; i < got; ++i) {
                float v = (float)(raw[i] >> 14);
                dcEst = dcEst * 0.995f + v * 0.005f;
                int32_t ac = (int32_t)((v - dcEst) * 8.0f);
                pcm[idx++] = (int16_t)constrain(ac, -32768, 32767);
            }
        }
    }

    if (playRefTone) {
        memset(stereo, 0, sizeof(stereo));
        size_t bw = 0;
        for (int k = 0; k < 4; ++k) i2s_write(I2S_NUM_1, stereo, sizeof(stereo), &bw, pdMS_TO_TICKS(20));
    }

    uint8_t hdr[44];
    uint32_t dataBytes = N * sizeof(int16_t);
    writeWavHeader(hdr, dataBytes);

    WiFiClient client = server.client();
    client.printf("HTTP/1.1 200 OK\r\nContent-Type: audio/wav\r\nContent-Length: %u\r\nConnection: close\r\n\r\n",
                  (unsigned)(44 + dataBytes));
    client.write(hdr, 44);
    const uint8_t* ptr = (const uint8_t*)pcm;
    size_t rem = dataBytes;
    while (rem > 0) {
        size_t w = client.write(ptr, min((size_t)2048, rem));
        if (w == 0) break;
        ptr += w;
        rem -= w;
    }
    free(pcm);
}

void handlePlayPcm() {
    if (!server.hasArg("plain")) {
        server.send(400, "text/plain", "No audio body");
        return;
    }
    const String& body = server.arg("plain");
    const uint8_t* data = (const uint8_t*)body.c_str();
    size_t len = body.length();
    // Skip 44-byte WAV header if present
    if (len > 44 && memcmp(data, "RIFF", 4) == 0) {
        data += 44;
        len -= 44;
    }
    playMonoPcm16((const int16_t*)data, len / 2);
    server.send(200, "text/plain", "Played " + String(len) + " bytes");
}

void handleDiag() {
    int32_t rmin = 0, rmax = 0, rmean = 0;
    int lvl = readMicLevel(&rmin, &rmax, &rmean);
    int hall = readHallAvg();
    char buf[256];
    snprintf(buf, sizeof(buf),
             "{\"ip\":\"%s\",\"mic_lvl\":%d,\"mic_min\":%ld,\"mic_max\":%ld,\"mic_mean\":%ld,\"ec11\":%ld,\"btn_clicks\":%d,\"hall\":%d}",
             ipStr.c_str(), lvl, (long)rmin, (long)rmax, (long)rmean, (long)(encCount / 4), clickCount, hall);
    server.send(200, "application/json", buf);
}

// =============================================================================
// 5. SETUP & LOOP
// =============================================================================
void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.println("\n=== HoloCube Milestone 1B: Audio Debug Lab ===");

    lcd.init();
    lcd.setBrightness(220);
    lcd.setRotation(0);
    canvas.setColorDepth(16);
    canvas.createSprite(240, 240);

    pinMode(PIN_ENC_A, INPUT_PULLUP);
    pinMode(PIN_ENC_B, INPUT_PULLUP);
    pinMode(PIN_ENC_SW, INPUT_PULLUP);
    encPrev = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
    attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), onEncoderISR, CHANGE);
    attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), onEncoderISR, CHANGE);

    analogReadResolution(12);
    hallBaseline = readHallAvg();

    initAudio();
    playTone(523.25f, 150, 0.35f);
    playTone(659.25f, 150, 0.35f);
    playTone(783.99f, 220, 0.35f);

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 4000) {
        delay(200);
    }
    if (WiFi.status() == WL_CONNECTED) {
        ipStr = WiFi.localIP().toString();
        Serial.printf("WiFi OK! http://%s\n", ipStr.c_str());
    } else {
        ipStr = "No WiFi";
    }

    server.on("/", []() { server.send_P(200, "text/html", INDEX_HTML); });
    server.on("/beep", []() {
        playTone(523.25f, 150, 0.35f);
        playTone(659.25f, 150, 0.35f);
        playTone(783.99f, 220, 0.35f);
        server.send(200, "text/plain", "OK");
    });
    server.on("/rec.wav", HTTP_GET, handleRecWav);
    server.on("/play", HTTP_POST, handlePlayPcm);
    server.on("/diag", HTTP_GET, handleDiag);
    server.begin();
}

void runSerialAudioCommand(char cmd) {
    if (cmd == 'D') {
        int32_t rmin = 0, rmax = 0, rmean = 0;
        int lvl = readMicLevel(&rmin, &rmax, &rmean);
        Serial.printf("DIAG mic_lvl=%d min=%ld max=%ld mean=%ld ec11=%ld clicks=%d hall=%d\n",
                      lvl, (long)rmin, (long)rmax, (long)rmean, (long)(encCount / 4), clickCount, readHallAvg());
        return;
    }
    if (cmd == 'A' || cmd == 'T') {
        // Record 1.5 seconds (24000 samples = 48000 bytes) in PSRAM and send over USB-CDC!
        constexpr size_t N = AUDIO_SR * 3 / 2;
        int16_t* pcm = (int16_t*)ps_malloc(N * sizeof(int16_t));
        if (!pcm) { Serial.println("ERR PSRAM"); return; }

        int32_t raw[256];
        size_t br = 0;
        for (int k = 0; k < 4; ++k) i2s_read(I2S_NUM_0, raw, sizeof(raw), &br, pdMS_TO_TICKS(20));

        bool playRefTone = (cmd == 'T');
        int16_t stereo[256];
        size_t idx = 0;
        float dcEst = 0.0f;
        while (idx < N) {
            if (playRefTone) {
                for (int i = 0; i < 128; ++i) {
                    float t = (float)(idx + i) / AUDIO_SR;
                    int16_t s = (int16_t)(sinf(2.0f * PI * 1000.0f * t) * 14000.0f);
                    stereo[2 * i] = s;
                    stereo[2 * i + 1] = s;
                }
                size_t bw = 0;
                i2s_write(I2S_NUM_1, stereo, sizeof(stereo), &bw, pdMS_TO_TICKS(20));
            }
            size_t chunk = min((size_t)256, N - idx);
            if (i2s_read(I2S_NUM_0, raw, chunk * sizeof(int32_t), &br, pdMS_TO_TICKS(50)) == ESP_OK) {
                size_t got = br / sizeof(int32_t);
                for (size_t i = 0; i < got; ++i) {
                    float v = (float)(raw[i] >> 14);
                    dcEst = dcEst * 0.995f + v * 0.005f;
                    int32_t ac = (int32_t)((v - dcEst) * 8.0f);
                    pcm[idx++] = (int16_t)constrain(ac, -32768, 32767);
                }
            }
        }
        if (playRefTone) {
            memset(stereo, 0, sizeof(stereo));
            size_t bw = 0;
            for (int k = 0; k < 4; ++k) i2s_write(I2S_NUM_1, stereo, sizeof(stereo), &bw, pdMS_TO_TICKS(20));
        }

        Serial.printf("PCM_BEGIN %u\n", (unsigned)(N * sizeof(int16_t)));
        Serial.flush();
        const uint8_t* ptr = (const uint8_t*)pcm;
        size_t rem = N * sizeof(int16_t);
        while (rem > 0) {
            size_t w = Serial.write(ptr, min((size_t)1024, rem));
            ptr += w;
            rem -= w;
            delay(1);
        }
        Serial.flush();
        free(pcm);
    }
}

void loop() {
    while (Serial.available()) {
        char c = (char)Serial.read();
        if (c == 'D' || c == 'A' || c == 'T') runSerialAudioCommand(c);
    }
    server.handleClient();

    bool sw = digitalRead(PIN_ENC_SW);
    if (lastSwState == HIGH && sw == LOW) {
        clickCount++;
        playTone(1046.5f, 160, 0.35f);
    }
    lastSwState = sw;

    lastMicLvl = readMicLevel();
    int32_t encSteps = encCount / 4;

    canvas.fillSprite(TFT_BLACK);
    canvas.fillRect(0, 0, 80, 8, TFT_RED);
    canvas.fillRect(80, 0, 80, 8, TFT_GREEN);
    canvas.fillRect(160, 0, 80, 8, TFT_BLUE);

    canvas.setTextColor(TFT_CYAN);
    canvas.setTextSize(2);
    canvas.setCursor(10, 18);
    canvas.print("AUDIO LAB");

    canvas.setTextSize(2);
    canvas.setTextColor(TFT_WHITE);
    canvas.setCursor(10, 44);
    canvas.print(ipStr);
    canvas.drawFastHLine(10, 68, 220, TFT_DARKGREY);

    canvas.setTextColor(TFT_YELLOW);
    canvas.setCursor(10, 82);
    canvas.printf("EC11: %ld (#%d)", (long)encSteps, clickCount);

    canvas.setTextColor(TFT_GREEN);
    canvas.setCursor(10, 120);
    canvas.printf("MIC : %d%%", lastMicLvl);
    canvas.drawRect(10, 146, 220, 20, TFT_WHITE);
    int barW = (lastMicLvl * 216) / 100;
    uint16_t barCol = (lastMicLvl > 75) ? TFT_RED : ((lastMicLvl > 40) ? TFT_YELLOW : TFT_GREEN);
    if (barW > 0) canvas.fillRect(12, 148, barW, 16, barCol);

    canvas.setTextSize(1);
    canvas.setTextColor(TFT_SILVER);
    canvas.setCursor(10, 195);
    canvas.print("Mo trinh duyet vao IP tren de test!");
    canvas.pushSprite(0, 0);
    delay(20);
}
