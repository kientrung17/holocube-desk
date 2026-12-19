/**
 * HoloCube "Teo" — v0.3: Full-Color 240x240 Hologram Suite + GIF Player + Web Uploader
 *
 * Controls (EC11 Front-Right Rotary Encoder):
 *  - Turn Left / Right : Cycle 7 modes
 *      0: AQUARIUM (Pure ASCII Art sinuous fish + companion fish + crab)
 *      1: TEO EYES (Emo robot eyes + heart eyes)
 *      2: VISUALIZER (16-band real-time FFT from INMP441 mic)
 *      3: NIXIE CLOCK (Glowing amber Nixie tubes + Moon phase)
 *      4: GALAXY 3D (Depth-shaded 3D spiral particle galaxy)
 *      5: POMODORO (Circular glowing 25/5 countdown timer)
 *      6: GIF PLAYER (Plays uploaded .gif files from LittleFS)
 *  - Short Press       : Context action (Feed / Heart / Style / Theme / Start-Pause / Next GIF)
 *  - Long Press (0.8s) : Toggle Prism Mirror Mode (saved in Flash)
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <LovyanGFX.hpp>
#include <driver/i2s.h>
#include <time.h>
#include <math.h>

#include "pins.h"
#include "secrets.h"
#include "aquarium_engine.h"
#include "modes.h"
#include "gif_player.h"

// =============================================================================
// 1. LOVYANGFX ST7789 240x240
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
Preferences prefs;
WebServer server(80);
GifManager gifMgr;

String ipStr = "Offline";

// =============================================================================
// 2. AUDIO SUBSYSTEM (I2S0 = INMP441 Mic, I2S1 = MAX98357A Speaker)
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
        .dma_buf_count = 4,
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
        .dma_buf_count = 4,
        .dma_buf_len = 128,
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

void playChirp(float freqHz, int ms, float amp = 0.22f) {
    int frames = (AUDIO_SR * ms) / 1000;
    int16_t buf[256];
    int sent = 0;
    while (sent < frames) {
        int n = min(128, frames - sent);
        for (int i = 0; i < n; ++i) {
            float t = (float)(sent + i) / AUDIO_SR;
            float env = 1.0f;
            if (sent + i < 64) env = (float)(sent + i) / 64.0f;
            else if (frames - (sent + i) < 64) env = (float)(frames - (sent + i)) / 64.0f;
            int16_t s = (int16_t)(sinf(2.0f * PI * freqHz * t) * 32767.0f * amp * env);
            buf[2 * i] = s;
            buf[2 * i + 1] = s;
        }
        size_t bw = 0;
        i2s_write(I2S_NUM_1, buf, n * 2 * sizeof(int16_t), &bw, pdMS_TO_TICKS(50));
        sent += n;
    }
    memset(buf, 0, sizeof(buf));
    size_t bw = 0;
    i2s_write(I2S_NUM_1, buf, sizeof(buf), &bw, pdMS_TO_TICKS(50));
}

constexpr int FFT_N = 128;
float vReal[FFT_N], vImag[FFT_N];

void computeFFT128() {
    int j = 0;
    for (int i = 0; i < FFT_N - 1; ++i) {
        if (i < j) {
            float tr = vReal[i]; vReal[i] = vReal[j]; vReal[j] = tr;
            float ti = vImag[i]; vImag[i] = vImag[j]; vImag[j] = ti;
        }
        int k = FFT_N >> 1;
        while (k <= j) { j -= k; k >>= 1; }
        j += k;
    }
    for (int len = 2; len <= FFT_N; len <<= 1) {
        float ang = -2.0f * PI / len;
        float wlenR = cosf(ang), wlenI = sinf(ang);
        for (int i = 0; i < FFT_N; i += len) {
            float wr = 1.0f, wi = 0.0f;
            for (int k = 0; k < len / 2; ++k) {
                int u = i + k, v = u + len / 2;
                float tr = wr * vReal[v] - wi * vImag[v];
                float ti = wr * vImag[v] + wi * vReal[v];
                vReal[v] = vReal[u] - tr;
                vImag[v] = vImag[u] - ti;
                vReal[u] += tr;
                vImag[u] += ti;
                float nextWr = wr * wlenR - wi * wlenI;
                wi = wr * wlenI + wi * wlenR;
                wr = nextWr;
            }
        }
    }
}

void updateVisualizerFromMic(VisualizerState& vs, float dt) {
    int32_t raw[FFT_N];
    size_t br = 0;
    if (i2s_read(I2S_NUM_0, raw, sizeof(raw), &br, pdMS_TO_TICKS(15)) != ESP_OK || br < sizeof(raw)) return;
    float mean = 0.0f;
    for (int i = 0; i < FFT_N; ++i) mean += (float)(raw[i] >> 14);
    mean /= FFT_N;
    for (int i = 0; i < FFT_N; ++i) {
        float w = 0.5f * (1.0f - cosf(2.0f * PI * i / (FFT_N - 1)));
        vReal[i] = ((float)(raw[i] >> 14) - mean) * w;
        vImag[i] = 0.0f;
    }
    computeFFT128();
    for (int b = 0; b < VisualizerState::NUM_BANDS; ++b) {
        int startBin = 3 + b * 3;
        float magSum = 0.0f;
        for (int k = 0; k < 3; ++k) {
            int idx = startBin + k;
            magSum += sqrtf(vReal[idx] * vReal[idx] + vImag[idx] * vImag[idx]);
        }
        float val = (magSum / 3.0f) / 14000.0f;
        if (val < 0.06f) val = 0.0f;
        val = constrain(val, 0.0f, 1.0f);
        if (val > vs.levels[b]) vs.levels[b] += (val - vs.levels[b]) * min(1.0f, 22.0f * dt);
        else                    vs.levels[b] += (val - vs.levels[b]) * min(1.0f, 7.0f * dt);
        if (vs.levels[b] > vs.peaks[b]) vs.peaks[b] = vs.levels[b];
        else                            vs.peaks[b] = max(0.0f, vs.peaks[b] - 0.55f * dt);
    }
}

// =============================================================================
// 3. STATE, ENCODER, HALL & PRISM MIRROR
// =============================================================================
enum class HoloMode : uint8_t {
    AQUARIUM   = 0,
    EMO_EYES   = 1,
    VISUALIZER = 2,
    NIXIE      = 3,
    GALAXY     = 4,
    POMODORO   = 5,
    GIF_PLAYER = 6,
    MODE_COUNT = 7
};

const char* MODE_NAMES[] = {"AQUARIUM", "TEO EYES", "VISUALIZER", "NIXIE CLOCK", "GALAXY 3D", "POMODORO", "GIF PLAYER"};

HoloMode currentMode = HoloMode::AQUARIUM;
AquariumEngine aquarium;
EyeState eyeState;
VisualizerState visState;
PomodoroState pomoState;
int galaxyTheme = 0;
bool mirrorMode = false;
bool ntpSynced = false;

volatile int32_t encRaw = 0;
volatile uint8_t encPrev = 0;
int32_t lastEncDetent = 0;

bool swLast = HIGH;
uint32_t swDownMs = 0;
bool swLongDone = false;

int hallBaseline = 2048;
bool hallEnabled = false;
uint32_t lastHallTrigMs = 0;

uint32_t toastUntilMs = 0;
const char* toastText = "";
uint32_t lastFrameMs = 0;

void IRAM_ATTR onEncoderISR() {
    uint8_t cur = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
    uint8_t comb = (encPrev << 2) | cur;
    if (comb == 0b1101 || comb == 0b0100 || comb == 0b0010 || comb == 0b1011) encRaw++;
    if (comb == 0b1110 || comb == 0b0111 || comb == 0b0001 || comb == 0b1000) encRaw--;
    encPrev = cur;
}

void showToast(const char* text, uint32_t durationMs = 1000) {
    toastText = text;
    toastUntilMs = millis() + durationMs;
}

void applyMirrorSetting() {
    lcd.setRotation(mirrorMode ? 4 : 0);
}

int currentHour() {
    struct tm ti;
    if (ntpSynced && getLocalTime(&ti, 1)) return ti.tm_hour;
    return 14;
}

int readHallAvg() {
    int sum = 0;
    for (int i = 0; i < 8; ++i) sum += analogRead(PIN_HALL_OUT);
    return sum / 8;
}

void setMode(HoloMode m) {
    if (currentMode == HoloMode::GIF_PLAYER && m != HoloMode::GIF_PLAYER) {
        gifMgr.closeCurrent();
    }
    currentMode = m;
    showToast(MODE_NAMES[(int)m], 900);
}

void handleShortPress() {
    uint32_t nowMs = millis();
    switch (currentMode) {
        case HoloMode::AQUARIUM:
            aquarium.dropFood(6);
            playChirp(1174.66f, 55, 0.16f);
            break;
        case HoloMode::EMO_EYES:
            eyeState.loveUntilMs = nowMs + 2200;
            playChirp(1318.51f, 70, 0.16f);
            break;
        case HoloMode::VISUALIZER:
            visState.style = (visState.style + 1) % 2;
            showToast(visState.style == 0 ? "BARS" : "RING", 800);
            playChirp(987.77f, 45, 0.14f);
            break;
        case HoloMode::NIXIE:
            playChirp(880.0f, 40, 0.12f);
            break;
        case HoloMode::GALAXY:
            galaxyTheme = (galaxyTheme + 1) % 4;
            playChirp(1046.5f, 45, 0.14f);
            break;
        case HoloMode::POMODORO:
            pomoState.running = !pomoState.running;
            pomoState.lastTickMs = nowMs;
            showToast(pomoState.running ? "START" : "PAUSE", 700);
            playChirp(pomoState.running ? 1174.66f : 659.25f, 65, 0.18f);
            break;
        case HoloMode::GIF_PLAYER:
            gifMgr.nextGif();
            playChirp(1046.5f, 45, 0.14f);
            break;
        default:
            break;
    }
}

void handleEncoderAndHall(uint32_t nowMs) {
    int32_t detent = encRaw / 4;
    if (detent != lastEncDetent) {
        int dir = (detent > lastEncDetent) ? 1 : -1;
        lastEncDetent = detent;
        int m = ((int)currentMode + dir + (int)HoloMode::MODE_COUNT) % (int)HoloMode::MODE_COUNT;
        setMode((HoloMode)m);
        playChirp(dir > 0 ? 784.0f : 659.25f, 35, 0.12f);
    }

    bool sw = digitalRead(PIN_ENC_SW);
    if (swLast == HIGH && sw == LOW) {
        swDownMs = nowMs;
        swLongDone = false;
    } else if (sw == LOW && !swLongDone && (nowMs - swDownMs >= 800)) {
        swLongDone = true;
        mirrorMode = !mirrorMode;
        prefs.putBool("mirror", mirrorMode);
        applyMirrorSetting();
        showToast(mirrorMode ? "MIRROR: ON" : "MIRROR: OFF", 1200);
        playChirp(mirrorMode ? 1046.5f : 523.25f, 90, 0.20f);
    } else if (swLast == LOW && sw == HIGH) {
        if (!swLongDone && (nowMs - swDownMs >= 25)) handleShortPress();
    }
    swLast = sw;

    if (hallEnabled && (nowMs - lastHallTrigMs > 900)) {
        int diff = readHallAvg() - hallBaseline;
        if (diff > 220) {
            lastHallTrigMs = nowMs;
            if (currentMode == HoloMode::AQUARIUM) aquarium.dropFood(6);
            else eyeState.loveUntilMs = nowMs + 2200;
            playChirp(1396.9f, 60, 0.16f);
        } else if (diff < -220) {
            lastHallTrigMs = nowMs;
            setMode(HoloMode::EMO_EYES);
            eyeState.loveUntilMs = nowMs + 2400;
            playChirp(1568.0f, 65, 0.16f);
        }
    }
}

// =============================================================================
// 4. LOCAL WEB UI (GIF Uploader + Mode Switcher + Mirror Toggle)
// =============================================================================
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="vi"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>HoloCube GIF Studio</title>
<style>
  *{box-sizing:border-box}
  body{font-family:system-ui,sans-serif;background:#0b1120;color:#e2e8f0;margin:0;padding:18px}
  .wrap{max-width:620px;margin:0 auto}
  h2{color:#38bdf8;text-align:center;margin:0 0 14px}
  .card{background:#1e293b;border:1px solid #334155;border-radius:14px;padding:16px;margin-bottom:14px}
  .modes{display:grid;grid-template-columns:repeat(auto-fit,minmax(120px,1fr));gap:8px}
  button{padding:10px 12px;border:0;border-radius:10px;font-weight:700;cursor:pointer;font-size:13.5px}
  .mbtn{background:#334155;color:#f8fafc} .mbtn:hover{background:#0284c7}
  .up{background:#22c55e;color:#0f172a;width:100%;margin-top:10px;font-size:15px}
  .mir{background:#f59e0b;color:#0f172a;width:100%;margin-top:8px}
  .row{display:flex;justify-content:space-between;align-items:center;padding:8px 0;border-bottom:1px solid #334155;font-size:14px}
  .del{background:#ef4444;color:#fff;padding:5px 10px;font-size:12px}
  .play{background:#38bdf8;color:#0f172a;padding:5px 10px;font-size:12px;margin-right:6px}
  .info{font-size:13px;color:#94a3b8;margin-top:6px}
</style></head><body>
<div class="wrap">
  <h2>&gt;&lt;((((o&gt; HoloCube "Tèo" — Điều khiển &amp; Upload GIF</h2>
  <div class="card">
    <div class="modes">
      <button class="mbtn" onclick="go('/mode?m=0')">Bể cá ASCII</button>
      <button class="mbtn" onclick="go('/mode?m=1')">Mắt Tèo</button>
      <button class="mbtn" onclick="go('/mode?m=2')">Sóng nhạc</button>
      <button class="mbtn" onclick="go('/mode?m=3')">Nixie Clock</button>
      <button class="mbtn" onclick="go('/mode?m=4')">Galaxy 3D</button>
      <button class="mbtn" onclick="go('/mode?m=5')">Pomodoro</button>
      <button class="mbtn" onclick="go('/mode?m=6')">GIF Player</button>
    </div>
    <button class="mir" onclick="go('/mirror')">Bật / Tắt Lật gương (Mirror) cho Lăng kính 30mm</button>
  </div>

  <div class="card">
    <h3 style="margin:0 0 8px;color:#34d399">Upload file GIF (tối ưu 240×240 nền đen)</h3>
    <input type="file" id="f" accept=".gif" style="width:100%;color:#cbd5e1">
    <button class="up" onclick="uploadGif()">Tải GIF lên HoloCube</button>
    <div class="info" id="st">Đang tải danh sách bộ nhớ...</div>
  </div>

  <div class="card">
    <h3 style="margin:0 0 8px;color:#fbbf24">Danh sách GIF trong Flash</h3>
    <div id="list"></div>
  </div>
</div>
<script>
async function go(u){ const r=await fetch(u); document.getElementById('st').innerText=await r.text(); }
async function loadList(){
  const r = await fetch('/list'); const d = await r.json();
  document.getElementById('st').innerText = `Bộ nhớ LittleFS: đã dùng ${d.used_kb} KB / ${d.total_kb} KB (trống ${d.free_kb} KB)`;
  const el = document.getElementById('list');
  if(!d.files.length){ el.innerHTML='<div class="info">Chưa có file GIF nào.</div>'; return; }
  el.innerHTML = d.files.map((f,i)=>
    `<div class="row"><span>${f.name} (${f.kb} KB)</span><span>`+
    `<button class="play" onclick="go('/playgif?idx=${i}')">Chiếu</button>`+
    `<button class="del" onclick="delGif('${f.name}')">Xóa</button></span></div>`
  ).join('');
}
async function delGif(n){ await fetch('/delete?name='+encodeURIComponent(n)); loadList(); }
async function uploadGif(){
  const inp = document.getElementById('f');
  if(!inp.files.length) return;
  const fd = new FormData(); fd.append('gif', inp.files[0]);
  document.getElementById('st').innerText = 'Đang upload... đừng tắt nguồn!';
  const r = await fetch('/upload', {method:'POST', body:fd});
  document.getElementById('st').innerText = await r.text();
  inp.value='';
  loadList();
}
loadList();
</script></body></html>
)rawliteral";

File uploadFile;

void setupWebServer() {
    server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", INDEX_HTML); });

    server.on("/mode", HTTP_GET, []() {
        if (server.hasArg("m")) {
            int m = constrain(server.arg("m").toInt(), 0, (int)HoloMode::MODE_COUNT - 1);
            setMode((HoloMode)m);
            server.send(200, "text/plain", String("Da chuyen: ") + MODE_NAMES[m]);
        } else {
            server.send(400, "text/plain", "Missing m");
        }
    });

    server.on("/mirror", HTTP_GET, []() {
        mirrorMode = !mirrorMode;
        prefs.putBool("mirror", mirrorMode);
        applyMirrorSetting();
        showToast(mirrorMode ? "MIRROR: ON" : "MIRROR: OFF", 1200);
        server.send(200, "text/plain", mirrorMode ? "Mirror: ON (dung cho lang kinh)" : "Mirror: OFF (nhin truc tiep)");
    });

    server.on("/list", HTTP_GET, []() {
        gifMgr.refreshList();
        size_t total = LittleFS.totalBytes() / 1024;
        size_t used  = LittleFS.usedBytes() / 1024;
        String json = "{\"total_kb\":" + String(total) + ",\"used_kb\":" + String(used) +
                      ",\"free_kb\":" + String(total > used ? total - used : 0) + ",\"files\":[";
        for (size_t i = 0; i < gifMgr.files.size(); ++i) {
            File f = LittleFS.open(gifMgr.files[i], "r");
            size_t kb = f ? (f.size() / 1024) : 0;
            if (f) f.close();
            if (i > 0) json += ",";
            json += "{\"name\":\"" + gifMgr.files[i] + "\",\"kb\":" + String(kb) + "}";
        }
        json += "]}";
        server.send(200, "application/json", json);
    });

    server.on("/playgif", HTTP_GET, []() {
        gifMgr.refreshList();
        int idx = server.hasArg("idx") ? server.arg("idx").toInt() : 0;
        setMode(HoloMode::GIF_PLAYER);
        gifMgr.openIndex(idx);
        server.send(200, "text/plain", "Dang chieu GIF #" + String(idx));
    });

    server.on("/delete", HTTP_GET, []() {
        String name = server.hasArg("name") ? server.arg("name") : "";
        if (!name.startsWith("/")) name = "/" + name;
        gifMgr.closeCurrent();
        bool ok = LittleFS.remove(name);
        gifMgr.refreshList();
        server.send(200, "text/plain", ok ? ("Da xoa " + name) : "Khong tim thay file");
    });

    server.on("/upload", HTTP_POST,
        []() {
            gifMgr.refreshList();
            setMode(HoloMode::GIF_PLAYER);
            if (!gifMgr.files.empty()) gifMgr.openIndex((int)gifMgr.files.size() - 1);
            server.send(200, "text/plain", "Upload thanh cong! Dang chieu tren man hinh!");
        },
        []() {
            HTTPUpload& up = server.upload();
            if (up.status == UPLOAD_FILE_START) {
                gifMgr.closeCurrent();
                String fname = up.filename;
                fname.replace(" ", "_");
                if (!fname.startsWith("/")) fname = "/" + fname;
                uploadFile = LittleFS.open(fname, "w");
            } else if (up.status == UPLOAD_FILE_WRITE) {
                if (uploadFile) uploadFile.write(up.buf, up.currentSize);
            } else if (up.status == UPLOAD_FILE_END) {
                if (uploadFile) uploadFile.close();
            }
        }
    );

    server.begin();
}

// =============================================================================
// 5. SETUP & LOOP
// =============================================================================
void setup() {
    Serial.begin(115200);
    delay(250);
    Serial.println("\n=== HoloCube 'Teo' v0.3 — Full Suite + GIF Studio ===");

    if (!LittleFS.begin(true)) {
        Serial.println("LittleFS mount FAILED!");
    } else {
        Serial.printf("LittleFS OK: %u / %u KB used\n",
                      (unsigned)(LittleFS.usedBytes() / 1024),
                      (unsigned)(LittleFS.totalBytes() / 1024));
    }

    prefs.begin("holocube", false);
    mirrorMode = prefs.getBool("mirror", false);

    lcd.init();
    lcd.setBrightness(220);
    applyMirrorSetting();
    canvas.setColorDepth(16);
    canvas.createSprite(240, 240);

    canvas.fillSprite(TFT_BLACK);
    canvas.setTextColor(rgb565(0, 240, 255));
    canvas.setTextSize(3);
    canvas.setCursor(44, 96);
    canvas.print("HOLOCUBE");
    canvas.setTextSize(2);
    canvas.setTextColor(rgb565(255, 200, 60));
    canvas.setCursor(78, 134);
    canvas.print("TEO v0.3");
    canvas.pushSprite(0, 0);

    gifMgr.begin(&canvas);

    pinMode(PIN_ENC_A, INPUT_PULLUP);
    pinMode(PIN_ENC_B, INPUT_PULLUP);
    pinMode(PIN_ENC_SW, INPUT_PULLUP);
    encPrev = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
    attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), onEncoderISR, CHANGE);
    attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), onEncoderISR, CHANGE);

    analogReadResolution(12);
    int hMin = 4096, hMax = 0, hSum = 0;
    for (int i = 0; i < 16; ++i) {
        int v = analogRead(PIN_HALL_OUT);
        hSum += v;
        if (v < hMin) hMin = v;
        if (v > hMax) hMax = v;
        delay(2);
    }
    hallBaseline = hSum / 16;
    hallEnabled = (hallBaseline > 1400 && hallBaseline < 2700 && (hMax - hMin) < 120);

    initAudio();
    playChirp(659.25f, 90, 0.22f);
    playChirp(987.77f, 130, 0.22f);

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 8000) {
        delay(150);
    }
    if (WiFi.status() == WL_CONNECTED) {
        WiFi.setSleep(WIFI_PS_MIN_MODEM);
        WiFi.setTxPower(WIFI_POWER_11dBm);
        ipStr = WiFi.localIP().toString();
        configTime(7 * 3600, 0, "pool.ntp.org", "time.nist.gov");
        ntpSynced = true;
        Serial.printf("WiFi OK! Open http://%s\n", ipStr.c_str());
    } else {
        Serial.println("WiFi offline");
    }

    setupWebServer();
    aquarium.begin();
    lastFrameMs = millis();
    showToast(MODE_NAMES[(int)currentMode], 1000);
}

void loop() {
    uint32_t nowMs = millis();
    server.handleClient();
    handleEncoderAndHall(nowMs);

    float dt = (nowMs - lastFrameMs) / 1000.0f;
    if (dt < 0.024f) {
        delay(2);
        return;
    }
    if (dt > 0.1f) dt = 0.1f;
    lastFrameMs = nowMs;

    if (currentMode == HoloMode::VISUALIZER) {
        updateVisualizerFromMic(visState, dt);
    }
    aquarium.update(dt, nowMs);
    updatePomodoroState(pomoState, nowMs);

    if (currentMode == HoloMode::GIF_PLAYER) {
        gifMgr.renderTick(nowMs, ipStr);
    } else {
        canvas.fillSprite(TFT_BLACK);
        int hr = currentHour();
        switch (currentMode) {
            case HoloMode::AQUARIUM:
                renderAquariumMode(canvas, aquarium, nowMs, hr);
                break;
            case HoloMode::EMO_EYES:
                renderEmoEyesMode(canvas, eyeState, nowMs, dt, hr);
                break;
            case HoloMode::VISUALIZER:
                renderVisualizerMode(canvas, visState, nowMs, dt);
                break;
            case HoloMode::NIXIE:
                renderNixieClockMode(canvas, nowMs, ntpSynced);
                break;
            case HoloMode::GALAXY:
                renderGalaxyMode(canvas, nowMs, galaxyTheme);
                break;
            case HoloMode::POMODORO:
                renderPomodoroMode(canvas, pomoState, nowMs);
                break;
            default:
                break;
        }
    }

    if (nowMs < toastUntilMs && toastText && toastText[0] != '\0') {
        int tw = strlen(toastText) * 6 + 16;
        int tx = (240 - tw) / 2;
        canvas.fillRoundRect(tx, 10, tw, 18, 9, rgb565(20, 40, 60));
        canvas.drawRoundRect(tx, 10, tw, 18, 9, rgb565(0, 220, 255));
        canvas.setTextSize(1);
        canvas.setTextColor(TFT_WHITE);
        canvas.setCursor(tx + 8, 15);
        canvas.print(toastText);
    }

    canvas.pushSprite(0, 0);
}
