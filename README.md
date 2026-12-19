# HoloCube Virtual Aquarium & Desktop Voice AI Companion

Dự án **Bể cá Hologram mini đa năng + Trợ lý giọng nói AI để bàn** sử dụng hiệu ứng quang học Pepper's Ghost (lăng kính tách tia 30mm) chạy trên `ESP32-S3 SuperMini`.

- **Chế độ dự kiến:** Bể cá ASCII tương tác (`><((((o>`), Đồng hồ, Chiếu ảnh/GIF Waifu, Trợ lý nói chuyện tiếng Việt (XiaoZhi AI / Gemini), mở rộng kết nối không dây **ESP-NOW** với lọ thức ăn cá.
- **Thiết kế vỏ:** Dạng **ngàm gài đàn hồi (Snap-fit)** — **0 ốc, 0 keo**, tối ưu cho máy in 3D **Bambu Lab** (dung sai `0.20 mm`).

---

## 1. Cấu trúc thư mục

- `README.md` — Toàn bộ ghi chú, BOM linh kiện, sơ đồ chân nối dây & hướng dẫn in 3D.
- `cad/` — Toàn bộ file thiết kế 3D (`.step`, `.stl`, và script tham số `.py`):
  - **2 file sạch để gửi in 3D (chỉ in 2 file này):**
    - `cad/holocube_full_ai_top_shell.step` / `.stl` — Nắp trên (hốc kính 30mm + ngàm kẹp màn 1.54" không keo + rãnh cạy mặt sau).
    - `cad/holocube_full_ai_bottom_base.step` / `.stl` — Đáy hộp 4 chân (4 ngàm gài + khay ESP32 + khay loa + khay Amp + khe mic mở lưng + lỗ EC11 mặt trước + 4 khe tản nhiệt đáy).
  - **File lắp ghép & mô phỏng 3D (chỉ dùng để xem kiểm tra, KHÔNG in):**
    - `cad/holocube_full_ai_enclosure_assembly.step` / `.stl` — 2 mảnh vỏ rỗng ghép lại.
    - `cad/holocube_full_ai_mockup_open.stl` — Bản mở nắp thấy toàn bộ linh kiện bố trí bên trong.
    - `cad/holocube_full_ai_mockup_full.step` / `.stl` — Bản mô phỏng đầy đủ cả vỏ + lăng kính 30mm + 7 linh kiện bên trong.
  - **File code tham số gốc:**
    - `cad/build_full_ai_holocube.py` — Sửa kích thước trực tiếp ở đầu file rồi chạy bằng Python trong `D:\holocube_cad\venv\Scripts\python.exe`.

---

## 2. Danh sách linh kiện (BOM)

### Đã có / Đã chốt
| STT | Linh kiện | Thông số chính | Ghi chú |
| :---: | :--- | :--- | :--- |
| 1 | **ESP32-S3 SuperMini** | `18.0 × 22.5 mm`, USB-C, ăng-ten gốm tích hợp | Dùng loại có PSRAM để chạy mượt Voice AI + GIF |
| 2 | **Lăng kính tách tia (Beam-Splitter Prism)** | `30 × 30 × 30 mm`, bán phản xạ `50:50` | Tránh mua nhầm khối pha lê đặc K9 hoặc X-Cube RGB |
| 3 | **Màn hình TFT IPS 1.54"** | `240×240`, driver `ST7789`, 8 chân SPI (không chốt hàn) | PCB `32 × 44 mm`, vùng sáng `27.72 × 27.72 mm` |

### Cần mua thêm (Combo Full Voice AI ~90k–125k)
| STT | Linh kiện | SL | Thông số / Từ khóa mua | Giá tham khảo |
| :---: | :--- | :---: | :--- | :---: |
| 4 | **Micro số I2S `INMP441`** | 1 | `module mic INMP441` *(chú ý giá lẻ 30–40k, tránh shop 396k)* | ~35k |
| 5 | **Mạch Amp I2S Class-D `MAX98357A`** | 1 | `module khuếch đại MAX98357A` (3W, nguồn 2.5–5.5V) | ~32k |
| 6 | **Loa mini `4Ω 3W` có hộp cộng hưởng** | 1 | Size `20×30×7 mm` *(khớp sẵn vỏ)* **hoặc** `3525` (`35×25×7 mm`, `4R3W`, jack `1.25mm`/`2.0mm` đều cắt dây hàn được) | ~25k – 42k |
| 7 | **Núm xoay vô cực `EC11` (có nút nhấn)** | 1 | Loại **5 chân**, phân loại `Ngang - 15mm` | ~18k |
| 8 | **Nắp chụp núm vặn** | 1 | Mẫu **`MF-A01`** (`Ø20 × 12 mm`, lỗ `6 mm` có ốc chí) *(tránh `MF-A05` 45mm quá to!)* | ~15k – 24k |
| 9 | **Dây điện mềm mảnh `28–30AWG`** | 1–2m | Dây silicon mềm nhiều màu để hàn trực tiếp không dùng chân header | ~15k |

### Tùy chọn mở rộng sau (Lọ thức ăn cá không dây ESP-NOW)
- `ESP32-C3 SuperMini` (×1) + `MPU6050` (×1) + `Pin LiPo 3.7V 300–500mAh` (×1) + `Mạch sạc TP4056 Type-C` (×1) + `Công tắc trượt mini` (×1) + *(tùy chọn)* `Màn E-Ink 2.13"`.

---

## 3. Sơ đồ nối dây chuẩn (`ESP32-S3 SuperMini` — Bản Full AI + Cảm biến từ `49E`)

Board `ESP32-S3 SuperMini` có **15 chân GPIO** đưa ra hàng chân (`GPIO 1..13`, `TX/GPIO 43`, `RX/GPIO 44`). Dự án dùng **14 chân**, còn dư **1 chân dự phòng**:

### 3.1. Bảng ánh xạ từng chân (Pinout Map)
| Chân `ESP32-S3` | Loại chân | Nối với linh kiện | Chân trên Module | Ghi chú kỹ thuật |
| :--- | :--- | :--- | :--- | :--- |
| **`GPIO 1`** | Digital / I2S 0 | **Mic `INMP441`** | `SCK` | Bus I2S 0 (Clock thu âm) |
| **`GPIO 2`** | Digital / I2S 0 | **Mic `INMP441`** | `WS` | Bus I2S 0 (Word Select) |
| **`GPIO 3`** | Digital / I2S 0 | **Mic `INMP441`** | `SD` | Data thu âm *(tránh gắn trở kéo cứng lên chân này)* |
| **`GPIO 4`** | SPI | **Màn `1.54" ST7789`** | `SCL` | SPI Clock |
| **`GPIO 5`** | SPI | **Màn `1.54" ST7789`** | `SDA` | SPI MOSI (Data) |
| **`GPIO 6`** | **`ADC1_CH5`** | **Cảm biến từ `49E`** | `OUT` (chân phải) | **Bắt buộc dùng ADC1 (`GPIO 1..10`)** để không xung đột khi bật Wi-Fi |
| **`GPIO 7`** | Digital | **Màn `1.54" ST7789`** | `DC` | Data / Command |
| **`GPIO 8`** | Digital / I2S 1 | **Amp `MAX98357A`** | `BCLK` | Bus I2S 1 (Clock phát tiếng) |
| **`GPIO 9`** | Digital / I2S 1 | **Amp `MAX98357A`** | `LRC` | Bus I2S 1 (Left/Right Clock) |
| **`GPIO 10`** | Digital / I2S 1 | **Amp `MAX98357A`** | `DIN` | Data âm thanh |
| **`GPIO 11`** | Digital | **Núm xoay `EC11`** | `CLK` (chân A) | Cấu hình `INPUT_PULLUP` |
| **`GPIO 12`** | Digital | **Núm xoay `EC11`** | `DT` (chân B) | Cấu hình `INPUT_PULLUP` |
| **`GPIO 13`** | Digital | **Núm xoay `EC11`** | `SW` (nút nhấn) | Cấu hình `INPUT_PULLUP` |
| **`TX (GPIO 43)`** | Digital *(UART0 TX)* | **Màn `1.54" ST7789`** | `RST` | An toàn vì `setup()` reset màn sau khi chip đã boot xong |
| **`RX (GPIO 44)`** | Digital *(UART0 RX)* | ***(Tùy chọn)*** `ST7789` | `BL` *(hoặc để trống)* | Nối `BL` nếu muốn chỉnh độ sáng màn hình ban đêm bằng PWM; hoặc nối thẳng `BL → 3V3` |

### 3.2. Nguồn (`5V` / `3V3` / `GND`) & Các chân nối cố định
- **Cấp nguồn `5V`:** `MAX98357A (VIN)` → **`5V`** trên S3 *(bắt buộc `5V` để loa 3W phát to khỏe)*.
- **Cấp nguồn `3V3`:** `ST7789 (VCC)` + `INMP441 (VDD)` + `49E (VCC - chân trái)` → **`3V3`** trên S3.
- **Nối Mass (`GND` chung):** Tất cả `GND` của `ST7789`, `INMP441`, `MAX98357A`, `49E (chân giữa)`, và 2 chân chung của `EC11` → **`GND`**.
- **Chân cố định tiết kiệm GPIO:**
  - `ST7789 (CS)` → **`GND`** *(màn hình là thiết bị SPI duy nhất nên luôn kích hoạt, tiết kiệm 1 GPIO)*.
  - `INMP441 (L/R)` → **`GND`** *(chọn kênh trái chuẩn)*.
  - `MAX98357A (GAIN)` → **Để hở** (`9dB` mặc định) hoặc nối **`GND`** (`12dB` to hơn).

### 3.3. Danh sách các chân KHÔNG ĐƯỢC DÙNG / CẦN TRÁNH trên ESP32-S3
1. **`GPIO 26 – GPIO 37` (nội bộ Flash / Octal PSRAM trên bản N16R8):** Không đưa ra hàng chân; tuyệt đối không cấu hình đụng vào nếu dùng code cấp thấp → treo/reset chip ngay.
2. **`GPIO 19, GPIO 20` (USB-C D- / D+):** Dùng cho cổng nạp code & Serial qua USB-C (`ARDUINO_USB_CDC_ON_BOOT=1`).
3. **`GPIO 11 – GPIO 20` (`ADC2`):** **Không dùng để đọc cảm biến Analog (`49E`)** vì `ADC2` bị xung đột/sai số khi bật Wi-Fi/ESP-NOW (chỉ dùng làm Digital Input/Output bình thường như `EC11` ở trên).
4. **`GPIO 0` (nút `BOOT`), `GPIO 45`, `GPIO 46` (Strapping pins):** Không hàn tải kéo mức cố định (pull-up/down cứng) vào các chân này kẻo chip không boot được.
5. **`GPIO 48` (LED RGB WS2812 onboard):** Chỉ dùng để điều khiển đèn LED báo trạng thái có sẵn trên bo mạch.

---

## 4. Thông số vỏ 3D & Hướng dẫn in (Bambu Lab)

- **Kích thước vỏ hiện tại:** `66.0 × 62.0 × 36.0 mm` (thân hộp cao `30 mm` + 4 chân đặc cao `6 mm`).
- **Bố trí các mặt:**
  - **Mặt trên:** Hốc lăng kính `30.4 × 30.4 × 2.0 mm`, cửa sổ sáng `28.2 × 28.2 mm`.
  - **Mặt trước (`-Y`):** Lỗ mic `Ø3.0 mm` bên trái (`X = -15 mm`) đối xứng với lỗ gắn núm `EC11` (`Ø7.3 mm`) bên phải (`X = +15 mm`).
  - **Hông trái (`-X`):** 5 khe lưới thoát âm cho loa.
  - **Mặt sau (`+Y`):** Cổng USB-C ở chính giữa + rãnh cạy mở nắp `10 × 1.6 mm` lệch phải.
  - **Đáy hộp:** 4 khe tản nhiệt dài `16 × 2.2 mm` khuất dưới gầm.
- **Khuyến nghị in 3D:**
  - Vật liệu: **PETG** hoặc **PLA+** (tổng ~`46g` nhựa, in khoảng 45–60 phút).
  - Layer height: `0.2 mm`, `3–4 wall loops`, infill `15–20%`.
  - `top_shell`: Lật úp mặt trên xuống bàn in (bật support nhẹ trong hốc kính sâu 2mm).
  - `bottom_base`: Đặt 4 chân chạm bàn in (bật tree support dưới đáy phẳng giữa 4 chân).

---

## 5. Checklist trước khi bấm in thật
1. **Đợi toàn bộ linh kiện về tay và hàn test chạy ngoài bàn trước.**
2. **Đo lại kích thước thực tế từng món**, đặc biệt nếu bạn mua:
   - Loa **`3525`** (`35×25×7 mm`) thay vì `20×30×7 mm` → cần sửa lại `SPK_LEN_Y`, `SPK_H_Z` trong `cad/build_full_ai_holocube.py` và chạy xuất lại `.STEP`/`.STL`.
   - Màn hình nếu thực tế là `1.44"` thay vì `1.54"` → đo lại kích thước PCB để chỉnh hốc màn hình.
3. **Chống vọng (Echo) khi lắp:** Dán 1 vòng mút xốp mỏng / 1 vòng keo nến nhỏ quanh viền mặt trước của `INMP441` ép kín vào lỗ `Ø3 mm` để cách ly âm loa dội từ bên trong hộp.
4. **Lệnh chạy lại script CAD khi sửa thông số:**
   ```powershell
   & D:\holocube_cad\venv\Scripts\python.exe "D:\My Project\Holocube\cad\build_full_ai_holocube.py"
   ```
