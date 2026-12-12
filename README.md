# Slot Machine —

Hệ thống máy quay số may mắn sử dụng vi điều khiển **ESP32-S3**, hiển thị chính trên module LED 7 đoạn 4 số **V1729** (`4 × TM74HC595`), hiển thị phụ trên màn hình **TFT ST7789** (`240×240`, SPI), 3 nút nhấn điều khiển, 3 LED đơn hiệu ứng và âm thanh **I2S MAX98357A**.

- **Video demo mạch thật:** https://drive.google.com/file/d/1UBsJiV1q0-xNs8QmkSI1fJGqSVsG08vh/view?usp=sharing

---

## 1. Tính năng chính

- **3 chế độ quay số (`Mode 1 / 2 / 3`):**
  - **Mode 1:** nhấn nút `SPIN` một lần rồi thả; máy quay tự động ~2,5 s rồi dừng tuần tự từng guồng `D1 → D2 → D3` (mỗi guồng cách nhau 400 ms).
  - **Mode 2:** nhấn giữ `SPIN` để quay liên tục; thả nút để dừng ngay lập tức.
  - **Mode 3:** nhấn giữ `SPIN` để tăng tốc dần (chu kỳ `200 ms → 25 ms`); thả nút để giảm tốc dần và dừng khi chu kỳ đạt `≥ 220 ms`.
- **3 bộ ký tự (`0-9`, `DEMO {0, 7, 9}`, `HEX 0..9 A..F`):** chuyển đổi bằng cách nhấn giữ nút `MODE/CHAR` quá `1,2 s`.
- **Bộ sinh số giả ngẫu nhiên:** 3 thanh ghi dịch hồi tiếp tuyến tính `LFSR 16-bit` độc lập dùng đa thức nguyên thủy $P(x) = x^{16} + x^{14} + x^{13} + x^{11} + 1$ (chu kỳ $65\,535$ trạng thái), kèm tùy chọn tỉ lệ thắng hỗ trợ demo (`kLuckyWinPercent`).
- **Hiển thị & phản hồi đa kênh:**
  - **LED 7 đoạn V1729:** định dạng `D1 D2 D3 . D4` (dấu chấm cố định ở `D3` ngăn cách 3 guồng quay với số Mode `D4`; dấu chấm ở `D4` bật khi chọn bộ `DEMO`/`HEX`; khi thắng 3 số trúng nhấp nháy).
  - **TFT ST7789 SPI (`240×240`):** hiển thị Mode, bộ ký tự, 3 guồng số lớn, thanh tốc độ Mode 3, trạng thái `WIN`/`LOSE`, bộ đếm và lịch sử 5 lượt gần nhất.
  - **3 LED đơn:** Vàng (chờ `IDLE`), chạy đuổi 3 LED khi quay, Xanh lá nháy khi `WIN`, Đỏ nháy 2 nhịp khi `LOSE`.
  - **Âm thanh I2S MAX98357A:** tổng hợp PCM 16-bit trên task FreeRTOS riêng (nhạc `WIN`, nốt trầm `LOSE`, tiếng `tick` khi quay).

---

## 2. Cấu trúc thư mục

```text
final/
├── README.md                    # Tài liệu kỹ thuật và hướng dẫn chạy trên VS Code
├── report/                      # Thư mục chứa báo cáo đồ án
└── slot-machine/                # Mã nguồn dự án PlatformIO (ESP32-S3)
    ├── platformio.ini           # Cấu hình board, thư viện TFT GFX/ST7789 và cờ USB
    ├── src/
    │   ├── config.h             # Định nghĩa chân GPIO, thời gian, V1729, âm thanh
    │   ├── hal.h / hal_esp32.*  # Lớp trừu tượng GPIO tách phần cứng và logic
    │   ├── console.*            # Giao tiếp Serial song song USB CDC và UART0
    │   ├── display_7seg_v1729.* # Driver dịch 32-bit cho 4 x 74HC595
    │   ├── diag_v1729.*         # Menu chẩn đoán phần cứng V1729 qua Serial
    │   ├── input_buttons.*      # FSM chống dội 20 ms và bắt sự kiện nút nhấn
    │   ├── rng_lfsr.*           # Bộ tạo số 3 x LFSR 16-bit độc lập
    │   ├── fsm_game.*           # Máy trạng thái 5 trạng thái và 3 chế độ quay
    │   ├── led_fx.*             # Điều khiển mặt nạ hiệu ứng 3 LED đơn
    │   ├── tft_ui.*             # Giao diện TFT ST7789 240x240 (SPI)
    │   ├── audio_i2s.*          # Tổng hợp âm thanh PCM qua I2S MAX98357A
    │   └── main.cpp             # Vòng lặp chính non-blocking 5 ms
    ├── host_tests/              # Bộ kiểm thử đơn vị C++17 chạy trên pc
    └── tools/                   # Script cài đặt môi trường, build và chạy test
```

---

## 3. Sơ đồ kết nối phần cứng (`src/config.h`)

| Thiết bị | Chân thiết bị | Chân ESP32-S3 | Ghi chú đấu nối |
|---|---|---|---|
| **V1729 (4× 74HC595)** | `DIO` / `SCLK` / `RCLK` | **`GPIO 4`** / **`5`** / **`6`** | `VCC → 3V3` (hoặc `5V` nếu mạch dùng LED áp cao), `GND → GND` |
| **Nút `MODE/CHAR` (Vàng)** | `VCC` / **`OUT`** / `GND` | `3V3` / **`GPIO 7`** / `GND` | Module 3 chân cấp `VCC = 3V3`, xuất `HIGH` khi nhấn |
| **Nút `SPIN` (Xanh lá)** | `VCC` / **`OUT`** / `GND` | `3V3` / **`GPIO 8`** / `GND` | Module 3 chân cấp `VCC = 3V3`, xuất `HIGH` khi nhấn |
| **Nút `RESET` (Đỏ)** | `VCC` / **`OUT`** / `GND` | `3V3` / **`GPIO 11`** / `GND` | Module 3 chân cấp `VCC = 3V3`, xuất `HIGH` khi nhấn |
| **LED Xanh lá (`WIN`)** | Anode (`+`) qua `330Ω` | **`GPIO 2`** | Cathode (`-`) nối `GND` |
| **LED Vàng (`IDLE/SPIN`)** | Anode (`+`) qua `330Ω` | **`GPIO 17`** | Cathode (`-`) nối `GND` |
| **LED Đỏ (`LOSE`)** | Anode (`+`) qua `330Ω` | **`GPIO 18`** | Cathode (`-`) nối `GND` |
| **TFT 1.54" ST7789** | `SCK` / `MOSI` / `CS` / `DC` / `RST` | **`GPIO 13, 14, 15, 16, 21`** | `VCC` & `BL → 3V3`, `GND → GND`; `RST` không nối `EN` |
| **MAX98357A (I2S)** | `BCLK` / `LRC` / `DIN` | **`GPIO 38`** / **`39`** / **`40`** | `VIN → 5V` (hoặc `3V3`), `GND → GND`; `OUT+/OUT-` ra loa 4–8 Ω |



## 4. Hướng dẫn thiết lập & chạy trên VS Code

### Yêu cầu môi trường
- ***Python 3.12+**.
- Cổng USB-C --> cổng **`COM` (UART)** trên board ESP32-S3 (driver CH343/CP210x trên Windows).

## Dùng Terminal tích hợp trong VS Code 

1. **Cài đặt công cụ build :**
   ```powershell
   py -3.12 tools\setup_pio.py
   ```
2. **Chạy bộ kiểm thử đơn vị trên PC (không cần cắm mạch):**
   ```powershell
   py -3.12 tools\host_tests.py
   ```
3. **Kiểm tra cổng COM đang kết nối:**
   ```powershell
   .\tools\pio.cmd device list
   ```
4. **Biên dịch firmware:**
   ```powershell
   .\tools\pio.cmd run
   ```
5. **Nạp firmware xuống ESP32-S3 (thay `COM5` bằng cổng thực tế):**
   ```powershell
   .\tools\pio.cmd run -t upload --upload-port COM5
   ```
6. **Mở Serial Monitor (`115200` baud):**
   ```powershell
   .\tools\pio.cmd device monitor -p COM5 -b 115200
   ```
   

---

## 5. Hướng dẫn vận hành & Phím lệnh Serial

### Thao tác nút nhấn vật lý
- **`MODE/CHAR` (Vàng, GPIO 7):** nhấn ngắn ở trạng thái chờ để đổi `Mode 1 → Mode 2 → Mode 3`; nhấn giữ `> 1,2 s` để đổi bộ ký tự `0-9 → DEMO → HEX`.
- **`SPIN` (Xanh lá, GPIO 8):** bắt đầu hoặc điều khiển quay theo Mode đang chọn.
- **`RESET` (Đỏ, GPIO 11):** dừng âm thanh/hiệu ứng hiện tại, đưa máy về `IDLE` và xóa bộ đếm thống kê.

### Phím lệnh qua Serial Monitor (`115200` baud, gửi từng ký tự đơn)
- `h` / `?`: mở menu chẩn đoán phần cứng V1729 (`0`: tắt hết, `1`: bật hết, `2`: quét từng bit `Q0..Q7`, `3`: đếm `0..9`, `4`: kiểm tra thứ tự digit, `5`: thoát về trò chơi).
- `r`: xoay màn hình TFT ST7789 thêm 90° (`0..3`).
- `t`: phát thử giai điệu thắng qua loa I2S.
- `+` / `-`: tăng hoặc giảm âm lượng từng nấc `5%` (`0% – 60%`).
- `l`: bật/tắt chế độ tăng tỉ lệ thắng demo (`25% ↔ 0%`).

---

