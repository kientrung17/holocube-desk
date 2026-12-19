/**
 * HoloCube "Teo" — Milestone 1: Full Hardware Bring-Up & Self-Test
 *
 * Tests all 5 soldered peripherals simultaneously on the 1.54" 240x240 ST7789 LCD:
 *  1. ST7789 240x240 IPS Display (RGB color bar + live telemetry)
 *  2. EC11 Rotary Encoder (turn left/right + push button -> plays beep!)
 *  3. 49E Linear Hall Sensor (live ADC + North/South magnet detection)
 *  4. INMP441 I2S Digital Microphone (live VU sound level bar)
 *  5. MAX98357A + 3525 Speaker (startup chime + click beep)
 */

#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <driver/i2s.h>
#include <math.h>

#include "pins.h"

// =============================================================================
// 1. LOVYANGFX ST7789 240x240 CONFIGURATION (CS = -1 because CS is tied to GND)
// =============================================================================
class HoloDisplay : public lgfx::LGFX_Device {
    lgfx::Panel_ST7789 _panel;
    lgfx::Bus_SPI      _bus;
    lgfx::Light_PWM    _light;

public:
    HoloDisplay() {
        {
            auto cfg = _bus.config();
            cfg.spi_host   = SPI2_HOST;
            cfg.spi_mode   = 3;          // Mode 3 required when ST7789 CS is tied to GND!
            cfg.freq_write = 40000000;   // 40 MHz fast SPI
            cfg.freq_read  = 16000000;
            cfg.spi_3wire  = true;
            cfg.use_lock   = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;
            cfg.pin_sclk   = PIN_LCD_SCL;
            cfg.pin_mosi   = PIN_LCD_SDA;
            cfg.pin_miso   = -1;
            cfg.pin_dc     = PIN_LCD_DC;
            _bus.config(cfg);
            _panel.setBus(&_bus);
        }
        {
            auto cfg = _panel.config();
            cfg.pin_cs           = -1;   // CS tied to GND
            cfg.pin_rst          = PIN_LCD_RST;
            cfg.pin_busy         = -1;
            cfg.panel_width      = 240;
            cfg.panel_height     = 240;
            cfg.offset_x         = 0;
            cfg.offset_y         = 0;
            cfg.invert           = true; // IPS ST7789 needs color inversion ON
            cfg.rgb_order        = false;
            cfg.bus_shared       = false;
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

// =============================================================================
// 2. AUDIO HELPERS (I2S0 = INMP441 Mic, I2S1 = MAX98357A Speaker)
// =============================================================================
void initAudio() {
    // Speaker on I2S_NUM_1
    i2s_config_t spkCfg = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = 16000,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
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

    // Mic on I2S_NUM_0
    i2s_config_t micCfg = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = 16000,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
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

void playTone(float freqHz, int durationMs, float amplitude = 0.25f) {
    constexpr int SR = 16000;
    int totalSamples = (SR * durationMs) / 1000;
    int16_t buf[256];
    int sent = 0;
    while (sent < totalSamples) {
        int n = min(256, totalSamples - sent);
        for (int i = 0; i < n; ++i) {
            float t = (float)(sent + i) / SR;
            buf[i] = (int16_t)(sinf(2.0f * PI * freqHz * t) * 32767.0f * amplitude);
        }
        size_t written = 0;
        i2s_write(I2S_NUM_1, buf, n * sizeof(int16_t), &written, pdMS_TO_TICKS(50));
        sent += n;
    }
    i2s_zero_dma_buffer(I2S_NUM_1);
}

int readMicLevel() {
    int32_t samples[128];
    size_t bytesRead = 0;
    if (i2s_read(I2S_NUM_0, samples, sizeof(samples), &bytesRead, pdMS_TO_TICKS(15)) != ESP_OK || bytesRead == 0) {
        return 0;
    }
    int count = bytesRead / sizeof(int32_t);
    int64_t sum = 0;
    for (int i = 0; i < count; ++i) {
        int32_t s = samples[i] >> 14; // Scale 24-bit INMP441 data
        sum += abs(s);
    }
    int avg = (int)(sum / count);
    return constrain(avg / 8, 0, 100);
}

// =============================================================================
// 3. ENCODER & HALL SENSOR STATE
// =============================================================================
volatile int32_t encCount = 0;
volatile uint8_t encPrev = 0;

void IRAM_ATTR onEncoderISR() {
    uint8_t cur = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
    uint8_t comb = (encPrev << 2) | cur;
    if (comb == 0b1101 || comb == 0b0100 || comb == 0b0010 || comb == 0b1011) encCount++;
    if (comb == 0b1110 || comb == 0b0111 || comb == 0b0001 || comb == 0b1000) encCount--;
    encPrev = cur;
}

int hallBaseline = 2048;
bool lastSwState = HIGH;
int clickCount = 0;

int readHallAvg() {
    int sum = 0;
    for (int i = 0; i < 8; ++i) sum += analogRead(PIN_HALL_OUT);
    return sum / 8;
}

// =============================================================================
// 4. SETUP & LOOP
// =============================================================================
void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.println("\n=== HoloCube 'Teo' Milestone 1: Hardware Bring-Up ===");

    // Display init
    lcd.init();
    lcd.setBrightness(220);
    lcd.setRotation(0);
    canvas.setColorDepth(16);
    canvas.createSprite(240, 240);

    // Encoder init
    pinMode(PIN_ENC_A, INPUT_PULLUP);
    pinMode(PIN_ENC_B, INPUT_PULLUP);
    pinMode(PIN_ENC_SW, INPUT_PULLUP);
    encPrev = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
    attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), onEncoderISR, CHANGE);
    attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), onEncoderISR, CHANGE);

    // Hall sensor init & baseline calibration (no magnet nearby)
    analogReadResolution(12);
    hallBaseline = readHallAvg();

    // Audio init + startup chime ("Ding-Dong")
    initAudio();
    playTone(880.0f, 90, 0.22f);
    delay(40);
    playTone(1318.5f, 130, 0.22f);
    Serial.printf("Init OK! Hall baseline=%d\n", hallBaseline);
}

void loop() {
    // Check EC11 push button -> play beep!
    bool sw = digitalRead(PIN_ENC_SW);
    if (lastSwState == HIGH && sw == LOW) {
        clickCount++;
        playTone(1046.5f, 60, 0.22f);
        Serial.printf("EC11 Click #%d\n", clickCount);
    }
    lastSwState = sw;

    int hallVal = readHallAvg();
    int hallDiff = hallVal - hallBaseline;
    const char* hallState = "NONE";
    uint16_t hallColor = TFT_LIGHTGREY;
    if (hallDiff > 120) { hallState = "NORTH (+)"; hallColor = TFT_CYAN; }
    else if (hallDiff < -120) { hallState = "SOUTH (-)"; hallColor = TFT_ORANGE; }

    int micLvl = readMicLevel();
    int32_t encSteps = encCount / 4;

    // Draw bring-up dashboard on 240x240 IPS
    canvas.fillSprite(TFT_BLACK);

    // Top RGB color verification strip
    canvas.fillRect(0, 0, 80, 10, TFT_RED);
    canvas.fillRect(80, 0, 80, 10, TFT_GREEN);
    canvas.fillRect(160, 0, 80, 10, TFT_BLUE);

    canvas.setTextColor(TFT_CYAN);
    canvas.setTextSize(2);
    canvas.setCursor(14, 18);
    canvas.print("HOLOCUBE TEST");
    canvas.drawFastHLine(10, 40, 220, TFT_DARKGREY);

    // 1. EC11 status
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_YELLOW);
    canvas.setCursor(10, 52);
    canvas.printf("EC11: %ld", (long)encSteps);
    canvas.setTextColor(sw == LOW ? TFT_GREEN : TFT_WHITE);
    canvas.setCursor(10, 74);
    canvas.printf("BTN : %s (#%d)", sw == LOW ? "DOWN" : "UP", clickCount);

    // 2. Hall 49E status
    canvas.setTextColor(hallColor);
    canvas.setCursor(10, 106);
    canvas.printf("49E : %d (%+d)", hallVal, hallDiff);
    canvas.setCursor(10, 128);
    canvas.printf("MAG : %s", hallState);

    // 3. INMP441 Mic VU bar
    canvas.setTextColor(TFT_GREEN);
    canvas.setCursor(10, 160);
    canvas.printf("MIC : %d%%", micLvl);
    canvas.drawRect(10, 182, 220, 18, TFT_WHITE);
    int barW = (micLvl * 216) / 100;
    uint16_t barCol = (micLvl > 75) ? TFT_RED : ((micLvl > 40) ? TFT_YELLOW : TFT_GREEN);
    if (barW > 0) canvas.fillRect(12, 184, barW, 14, barCol);

    // Footer hint
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_SILVER);
    canvas.setCursor(14, 216);
    canvas.print("Nhan EC11 = Test Loa | Noi = Test Mic");

    canvas.pushSprite(0, 0);
    delay(25);
}
