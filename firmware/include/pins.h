#pragma once

// =============================================================================
// HoloCube "Teo" — Hardware Pinout (Single Source of Truth)
// Board: ESP32-S3 SuperMini (ESP32-S3FH4R2: 4MB Flash, 2MB PSRAM)
// =============================================================================

// 1. Display: 1.54" IPS TFT 240x240 (ST7789, SPI, CS tied to GND)
constexpr int PIN_LCD_SCL = 4;
constexpr int PIN_LCD_SDA = 5;
constexpr int PIN_LCD_DC  = 7;
constexpr int PIN_LCD_RST = 43;  // TX pad
constexpr int PIN_LCD_BL  = 44;  // RX pad (or tied to 3V3)

// 2. Digital Mic: INMP441 (I2S Port 0, L/R tied to GND)
constexpr int PIN_MIC_SCK = 1;
constexpr int PIN_MIC_WS  = 2;
constexpr int PIN_MIC_SD  = 3;

// 3. Audio Amp: MAX98357A + 3525 4Ohm 3W Speaker (I2S Port 1, VIN=5V)
constexpr int PIN_AMP_BCLK = 8;
constexpr int PIN_AMP_LRC  = 9;
constexpr int PIN_AMP_DIN  = 10;

// 4. Rotary Encoder: EC11 (5-pin with push button, INPUT_PULLUP)
constexpr int PIN_ENC_A   = 11;
constexpr int PIN_ENC_B   = 12;
constexpr int PIN_ENC_SW  = 13;

// 5. Linear Hall Sensor: 49E (ADC1_CH5 — safe with Wi-Fi enabled!)
constexpr int PIN_HALL_OUT = 6;

// 6. Onboard peripherals
constexpr int PIN_BTN_BOOT = 0;
constexpr int PIN_RGB_LED  = 48;
