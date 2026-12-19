# HoloCube "Tèo" — Technical Specification & Engineering Roadmap

## 1. Mục tiêu sản phẩm (Product Overview)
**HoloCube "Tèo"** là thiết bị trợ lý ảo Hologram để bàn (hiệu ứng quang học Pepper's Ghost qua khối lăng kính tách tia 30mm), tích hợp đa chế độ hiển thị màu `240×240`, tương tác không chạm bằng nam châm (`49E`), điều khiển vật lý bằng núm xoay `EC11`, và trò chuyện giọng nói AI tiếng Việt (`Gemini Live API`).

## 2. Kiến trúc phần cứng (Hardware Architecture)
- **MCU:** `ESP32-S3 SuperMini` (`ESP32-S3FH4R2`: Dual-core 240MHz, **4MB Flash**, **2MB Quad PSRAM**, Wi-Fi/BLE/ESP-NOW, USB-Serial/JTAG).
- **Display:** `1.54" IPS TFT LCD` (`240×240`, `ST7789`, SPI, `32.0 × 43.7 × 2.58 mm`).
- **Audio Input:** `INMP441` MEMS Digital Microphone (`I2S0`).
- **Audio Output:** `MAX98357A` Filterless Class-D 3W Amp (`I2S1`, `5V`) + `3525 4Ω 3W` Cavity Speaker.
- **Human Input:** `EC11` Rotary Encoder + Push Button (front-right) & `49E` Linear Hall Sensor (`ADC1_CH5`, hidden under top shell).
- **Optics & Enclosure:** `30×30×30 mm` 50:50 Beam-Splitter Prism + 2-part screwless snap-fit 3D-printed enclosure (`66×66×40 mm`, Bambu Lab PETG/PLA+).

### Pinout (Single Source of Truth: `firmware/include/pins.h`)
| Subsystem | Pins (`ESP32-S3 SuperMini`) | Notes |
| :--- | :--- | :--- |
| **Display (`ST7789`)** | `SCL=4`, `SDA=5`, `DC=7`, `RST=43(TX)`, `BL=44(RX)` | `CS→GND`, `VCC→3V3` |
| **Mic (`INMP441`)** | `SCK=1`, `WS=2`, `SD=3` | `L/R→GND`, `VDD→3V3` |
| **Amp (`MAX98357A`)** | `BCLK=8`, `LRC=9`, `DIN=10` | `VIN→5V`, `GAIN` floating (9dB) |
| **Encoder (`EC11`)** | `A=11`, `B=12`, `SW=13` | `INPUT_PULLUP`, commons→`GND` |
| **Hall (`49E`)** | `OUT=6 (ADC1_CH5)` | `VCC→3V3`, `GND→GND` (Wi-Fi safe!) |

## 3. Lộ trình phát triển chuyên nghiệp (Milestones)

- [x] **Milestone 0 — CAD & Hardware Assembly:** Chốt BOM, thiết kế vỏ 3D không ốc `66×66×40 mm`, hàn xong toàn bộ linh kiện.
- [x] **Milestone 1 — Hardware Bring-Up (`v0.1`):** Pass toàn bộ LCD `1.54"`, `EC11`, Loa `3525` + `MAX98357A`, Mic `INMP441` (`1000.0 Hz`, `SNR = 67.5 dB`).
- [x] **Milestone 2 — HoloCube Core UI (`v0.2`):** 5 chế độ neon trên nền đen `#000000` + Mirror mode cho lăng kính 30mm: **Bể cá Tèo** (đổi màu theo giờ), **Đôi mắt cảm xúc Tèo**, **Sóng nhạc FFT 16 dải (`INMP441`)**, **Đồng hồ Nixie Tube + Moon Phase**, **Quả cầu 3D / Arc Reactor** (xoay/nhấn `EC11` + tự nhận cảm biến từ `49E`).
- [ ] **Milestone 3 — Voice AI "Tèo" (`v0.3`):** Server Python trung gian giữ kết nối WebSocket liên tục với **Gemini Live API** (độ trễ ~1 giây, nói tiếng Việt tự nhiên, ra lệnh bằng giọng nói điều khiển bể cá/đồng hồ).
- [ ] **Milestone 4 — Waifu GIF & Polish (`v1.0`):** Upload/phát GIF `240×240` qua Web UI, tinh chỉnh chống vọng âm & chế độ ngủ đêm tự giảm độ sáng `BL`.
