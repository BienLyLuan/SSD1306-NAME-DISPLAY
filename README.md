# SSD1306 OLED – Hiển thị tên bằng I2C (Arduino, viết từ datasheet)

Driver C++ đơn giản cho màn hình **OLED 0.96" 128x64 dùng chip SSD1306**, giao tiếp **I2C** bằng lệnh của chip (không dùng thư viện Adafruit_SSD1306 / U8g2), chạy trên **Arduino Uno**. Demo: hiển thị chữ **LUAN** ở giữa màn bằng font 5x7 tự mã hóa.

> *A minimal, datasheet-based I2C driver for the SSD1306 OLED: init, clear and hand-encoded 5x7 glyphs written straight into GDDRAM – no display library.*

![Chạy trên Tinkered](docs/tinkered_luan.png)

*Chạy trên trình mô phỏng Tinkered: Serial in `Da in LUAN`, màn OLED 128x64 hiện chữ LUAN ở giữa.*


---

## Tính năng

- Gửi lệnh và dữ liệu qua I2C bằng control byte `0x00` / `0x40`
- Khởi tạo màn: bật charge pump, chọn chế độ Horizontal addressing, bật hiển thị
- Xóa toàn bộ 1024 byte GDDRAM, chia thành gói 16 byte vì buffer `Wire` của Uno chỉ có 32 byte
- Đặt con trỏ theo (cột, page) bằng lệnh `21h` / `22h`
- Font 5x7 tự mã hóa cho các chữ L, U, A, N; tự tính vị trí để căn giữa
- Không dùng framebuffer: ghi thẳng vào GDDRAM của chip, không tốn 1 KB RAM của Uno

## Phần cứng

| OLED SSD1306 (module 4 chân) | Arduino Uno |
|---|---|
| VCC | 5V |
| GND | GND |
| SCL | A5 |
| SDA | A4 |

Địa chỉ I2C: `0x3C` (đã kiểm tra bằng I2C scanner).

## Cấu trúc driver

```
┌─────────────────────────────────────────────┐
│ Ứng dụng   SSD1306.ino: in "LUAN" ở giữa màn │
├─────────────────────────────────────────────┤
│ Tầng 3     oledInit() / oledClear() /        │
│            drawLetter()                      │
├─────────────────────────────────────────────┤
│ Tầng 2     setCursor()                       │  Lệnh 21h, 22h
├─────────────────────────────────────────────┤
│ Tầng 1     sendCommands() / sendData()       │  Tầng DUY NHẤT gọi Wire
└─────────────────────────────────────────────┘
```

| Hàm | Làm gì |
|---|---|
| `sendCommands()` | START → `0x3C` → control `0x00` → các byte lệnh → STOP |
| `sendData()` | START → `0x3C` → control `0x40` → các byte pixel → STOP |
| `setCursor(col, page)` | Gửi `21h col 127` và `22h page 7` để khoanh vùng ghi |
| `oledInit()` | `AE` → `8D 14` → `20 00` → `A4` → `AF` |
| `oledClear()` | Ghi 64 lần × 16 byte `0x00` = 1024 byte |
| `drawLetter()` | Ghi 5 byte font + 1 byte trống làm khoảng cách |

---

# Ghi chú tìm hiểu từ datasheet

## 1. Tách miền logic và miền panel

![Datasheet Figure 4-1: SSD1306 Block Diagram](docs/block_diagram.png)

*Datasheet Figure 4-1: SSD1306 Block Diagram*


Trong thiết kế phần cứng hiển thị, người ta tách **logic** và **panel**:
- **Logic** là phần tính toán, điều khiển: `MCU Interface`, `Command Decoder`, `GDDRAM`, `Display Controller`.
- **Panel** là tấm ma trận diode hữu cơ, gồm các hàng `COM0–COM63` và cột `SEG0–SEG127` giao nhau tạo thành từng pixel.

Miền logic dùng điện áp thấp, ổn định; miền panel cần điện áp và dòng cao hơn để phát sáng.

**Cụm nguồn và phân cực** (`VDD`, `VCC`, `VSS`, `VLSS`, `IREF`, `VCOMH`) → `Current Control / Voltage Control`

**`VDD` và `VSS` (miền logic)**
- `VDD` nuôi các khối số: `MCU Interface`, `Command Decoder`, `GDDRAM` và phần điều khiển bên trong.
- `VSS` là GND tham chiếu của miền logic.
- Tại sao tách: tín hiệu I2C/SPI và chuyển mạch RAM tạo gai nhiễu số; giữ miền này sạch giúp IC không bị treo hoặc giải mã sai lệnh.

**`VCC` và `VLSS` (miền cấp cho panel OLED)**
- `VCC` cấp cho tầng tạo áp/điều khiển panel, cao hơn `VDD`. Ở module 0.96", `VCC` thường được tạo bằng mạch charge pump bên trong chip (bật bằng lệnh), hoặc lấy từ nguồn ngoài tùy thiết kế module.
- `VLSS` là GND tham chiếu cho tầng công suất phía panel.
- Tại sao tách: nếu dùng chung với `VDD` mà không lọc tốt, sụt áp khi bật nhiều pixel có thể làm reset hoặc mất đồng bộ logic.


![Ví dụ ứng dụng trong datasheet (SSD1306Z, giao tiếp 8080, panel 104x16): cách nối VDD, VCC, VBAT, IREF, VCOMH và các tụ charge pump C1P/C1N, C2P/C2N](docs/application_example.png)

*Ví dụ ứng dụng trong datasheet (SSD1306Z, giao tiếp 8080, panel 104x16): cách nối VDD, VCC, VBAT, IREF, VCOMH và các tụ charge pump C1P/C1N, C2P/C2N*

## 2. Khối `MCU Interface` + `Command Decoder`

- `MCU Interface` chuyển tín hiệu bên ngoài về bus nội bộ 8 bit. `Command Decoder` là máy trạng thái giải mã opcode của lệnh.
- Ở SPI 4 dây và giao tiếp song song, chân `D/C#` là tín hiệu điều khiển trực tiếp: mức **Command** đưa byte vào `Command Decoder`, mức **Data** đưa byte vào `GDDRAM`.
- **Điểm cốt lõi:** I2C không có chân `D/C#` riêng như SPI, nên SSD1306 thêm một **control byte** để báo "các byte sau là lệnh hay dữ liệu pixel".

## 3. Địa chỉ I2C và chân SA0

![Datasheet 8.1.5.1: khung ghi I2C gồm Slave Address (011110 SA0 R/W#), Control byte (Co, D/C#) và Data byte](docs/i2c_write_mode.png)

*Datasheet 8.1.5.1: khung ghi I2C gồm Slave Address (011110 SA0 R/W#), Control byte (Co, D/C#) và Data byte*


Trên bus I2C, mỗi thiết bị cần một địa chỉ riêng để master (MCU) gọi đúng chip. Địa chỉ 7 bit của SSD1306 có **6 bit đầu cố định** `011110`, bit cuối là **`SA0`**:
- `SA0 = 0` → `0b0111100` = **`0x3C`**
- `SA0 = 1` → `0b0111101` = **`0x3D`**

**Liên quan gì tới `D/C#`?**
- Ở chế độ I2C, chân vật lý `D/C#` không dùng để chọn Data/Command nữa mà được IC đọc như bit `SA0`.
- Nối chân này xuống GND → `0x3C`; kéo lên mức cao → `0x3D`. Nhờ vậy gắn được 2 màn trên cùng một bus.
- Module 0.96" bán sẵn thường đã nối cứng chân này về GND, nên I2C scanner hay ra `0x3C`.

**Lưu ý:** byte địa chỉ truyền trên dây gồm 8 bit `[địa chỉ 7 bit | R/W#]`. Với `0x3C` ở chế độ ghi (`R/W# = 0`), byte đó là `0x78`; với `0x3D` là `0x7A`. Mặt sau module thường in `0x78`, còn thư viện Wire/HAL dùng cách gọi 7 bit `0x3C`.

## 4. Control byte

Bố cục 8 bit: `[Co | D/C# | 0 | 0 | 0 | 0 | 0 | 0]`

- **Bit 7 (`Co` – Continuation):** sau byte kế tiếp có phải gửi thêm control byte mới không.
- **Bit 6 (`D/C#`):** các byte sau là lệnh (`0`) hay dữ liệu pixel (`1`).
- **Bit 5..0:** bắt buộc bằng 0.

| Control byte | Ý nghĩa |
|---|---|
| `0x00` (`Co=0, D/C#=0`) | Toàn bộ phần còn lại là **lệnh**. Gửi 1 lần rồi đổ cả chuỗi lệnh cấu hình |
| `0x40` (`Co=0, D/C#=1`) | Toàn bộ phần còn lại là **dữ liệu**. Gửi 1 lần rồi ghi liên tục vào GDDRAM (con trỏ cột tự tăng) |
| `0x80` (`Co=1, D/C#=0`) | Chỉ **1 byte lệnh**, sau đó bắt buộc có control byte mới |
| `0xC0` (`Co=1, D/C#=1`) | Chỉ **1 byte dữ liệu**, sau đó bắt buộc có control byte mới |

Cùng một khái niệm `D/C#`: ở **SPI** là chân điều khiển trực tiếp, ở **I2C** là bit trong control byte, còn **chân vật lý `D/C#`** bị mượn sang làm `SA0`.

## 5. Bảng lệnh cơ bản (Fundamental Command)

Tất cả lệnh đều có `D/C# = 0`, tức đi sau control byte `0x00` trên I2C. Trong bảng lệnh: cột **Hex / D7..D0** là mã của byte lệnh, `A[7:0]` là byte tham số đi kèm, cột **RESET** là giá trị mặc định sau khi chip reset.

| Lệnh | Ý nghĩa |
|---|---|
| `81h` + `A[7:0]` | Chỉnh độ tương phản (0–255, mặc định `7Fh`). Lệnh 2 byte, phải gửi liền trong cùng chuỗi lệnh |
| `A4h` / `A5h` | `A4h` hiển thị đúng nội dung GDDRAM (mặc định); `A5h` ép sáng toàn màn, bỏ qua RAM – rất hữu ích để test mạch/màn có điểm chết không |
| `A6h` / `A7h` | Hiển thị thường / đảo trắng-đen toàn màn mà không cần ghi lại RAM |
| `AEh` / `AFh` | `AEh` cho panel ngủ (mặc định sau reset); `AFh` bật hiển thị, thường là lệnh cuối của `init()` sau khi đã bật charge pump |

## 6. Charge pump (`8Dh`)

- **Byte 1:** `8Dh` = `1000 1101b`, mở cấu hình **Charge Pump Setting**.
- **Byte 2:** tham số bắt buộc đi ngay sau, cấu trúc bit `[* * 0 1 0 A2 0 0]` (`*` là bit bỏ qua).
  - `A2 = 0` → `10h`: tắt charge pump (mặc định sau reset).
  - `A2 = 1` → `14h`: bật charge pump.
- Theo Application Note, thứ tự phải là `8Dh 14h` rồi mới `AFh`.

![Application Note 2.1: Command Table for Charge Pump Setting](docs/charge_pump_command.png)

*Application Note 2.1: Command Table for Charge Pump Setting*


**Charge pump** là mạch DC-DC kiểu tụ chuyển mạch (switched-capacitor) nằm ngay trong IC. Nó nâng điện áp nguồn vào (khoảng 3.3 V) lên mức đủ để làm sáng ma trận OLED mà không cần cuộn cảm bên ngoài. Nếu quên bật, I2C vẫn trả ACK, code không báo lỗi nhưng màn vẫn đen.

## 7. GDDRAM

![Datasheet 8.7, Figure 8-13: GDDRAM chia 8 page, mỗi page gồm 8 hàng COM](docs/gddram_pages.png)

*Datasheet 8.7, Figure 8-13: GDDRAM chia 8 page, mỗi page gồm 8 hàng COM*


![Minh họa: màn 128x64 = 8192 pixel, 1 page = 8 hàng x 128 cột, 1 cột của page = 1 byte (8 bit)](docs/oled_page_segment.png)

*Minh họa: màn 128x64 = 8192 pixel, 1 page = 8 hàng x 128 cột, 1 cột của page = 1 byte (8 bit)*


- SSD1306 chia màn theo chiều dọc thành **8 dải (Page 0 đến Page 7)**. Mỗi page cao **8 pixel** (8 hàng `COM`) và rộng **128 cột** (`SEG0` đến `SEG127`).
- Mỗi page có đúng 128 byte, nên toàn màn là `8 × 128 = 1024 byte`.

![Datasheet Figure 8-14: mỗi byte là 1 cột dọc 8 pixel, D0 ở trên, D7 ở dưới](docs/gddram_byte.png)

*Datasheet Figure 8-14: mỗi byte là 1 cột dọc 8 pixel, D0 ở trên, D7 ở dưới*

- Đây là chỗ dễ nhầm nhất: **1 byte không nằm ngang mà xếp dọc**. Khi gửi 1 byte vào một cột của một page (ví dụ `PAGE2` tại `SEG0`), 8 bit của byte tô 8 pixel dọc từ trên xuống:
  - Bit `D0` (LSB) nằm ở hàng **trên cùng** của page (ví dụ `COM16` ở `PAGE2`).
  - Bit `D7` (MSB) nằm ở hàng **dưới cùng** (ví dụ `COM23` ở `PAGE2`).
- Muốn bật **1 pixel** tại `(x, y)` mà không làm mất pixel khác trong cùng byte, thư viện lớn dùng framebuffer `uint8_t fb[1024]` trên RAM của MCU:

```cpp
uint16_t index = x + (y / 8) * 128;   // y / 8 ra page (0..7)
uint8_t  bit   = y % 8;               // y % 8 ra bit D0..D7

if (color) fb[index] |=  (1 << bit);  // bật pixel
else       fb[index] &= ~(1 << bit);  // tắt pixel
```

Driver này chỉ vẽ chữ trọn từng page nên ghi thẳng vào GDDRAM, không cần framebuffer.

## 8. Các chế độ đặt địa chỉ

**Page Addressing Mode** (mặc định) – tưởng tượng màn hình là quyển vở có 8 dòng (`Page 0`–`Page 7`), mỗi dòng 128 ô:
- Ghi hết dòng hiện tại thì **quay về đầu chính dòng đó**, không tự xuống dòng.
- Ví dụ đang ở `Page 0`, cột 0, gửi liền 130 byte: 128 byte đầu lấp đầy `Page 0`, 2 byte còn lại quay về cột 0 và 1 của `Page 0` (đè lên chữ cũ).
- Đặt con trỏ: `B0h | page` chọn page, `00h | (col & 0x0F)` nạp 4 bit thấp của cột, `10h | (col >> 4)` nạp 4 bit cao. Ví dụ bắt đầu ở cột 3: gửi `03h` rồi `10h`.


![Datasheet 10.1.1–10.1.3: Page addressing mode và cách đặt con trỏ bằng B0h–B7h, 00h–0Fh, 10h–1Fh](docs/page_addressing_mode.png)

*Datasheet 10.1.1–10.1.3: Page addressing mode và cách đặt con trỏ bằng B0h–B7h, 00h–0Fh, 10h–1Fh*

**Horizontal Addressing Mode** (`20h 00h`) – driver này dùng chế độ này:
- Ghi hết dòng thì **tự xuống dòng kế**, hợp để đổ cả 1024 byte một lần.
- `21h col_start col_end` và `22h page_start page_end` khoanh vùng ghi.

Tóm tắt: `21h` + `22h` = **cắt khung**, `40h–7Fh` = **chọn dòng bắt đầu hiển thị (trượt ảnh)**, `81h` = **chỉnh độ sáng**.


![Datasheet 10.1.3: Horizontal và Vertical addressing mode, đặt vùng ghi bằng 21h và 22h](docs/horizontal_vertical_mode.png)

*Datasheet 10.1.3: Horizontal và Vertical addressing mode, đặt vùng ghi bằng 21h và 22h*

## 9. Font và căn giữa

Mỗi chữ là 5 byte, mỗi byte là 1 cột dọc, bit 0 ở trên. Ví dụ chữ **L** = `0x7F, 0x40, 0x40, 0x40, 0x40`:

```
bit0   # . . . .
bit1   # . . . .
bit2   # . . . .
bit3   # . . . .
bit4   # . . . .
bit5   # . . . .
bit6   # # # # #     0x7F = bit 0..6 sáng (nét dọc), 0x40 = chỉ bit 6 sáng (nét đáy)
```

Mỗi chữ chiếm 6 cột (5 cột nét + 1 cột trống). "LUAN" rộng 24 cột → bắt đầu ở cột `(128 − 24) / 2 = 52`, đặt ở page 3 (hàng pixel 24–31) cho gần giữa màn.

---

## Cách chạy

1. Mở `SSD1306/SSD1306.ino` bằng Arduino IDE (3 file nằm cùng thư mục sketch).
2. Chọn board **Arduino Uno**, nạp code, mở Serial Monitor ở **9600 baud**.
3. Thấy `Da in LUAN` và chữ LUAN ở giữa màn là thành công.

## Cấu trúc thư mục

```
SSD1306-Name-Display/
├── SSD1306/
│   ├── SSD1306.ino     # Demo: in "LUAN" ở giữa màn
│   ├── ssd1306.h       # Địa chỉ, khai báo font và các hàm
│   └── ssd1306.cpp     # Gửi lệnh/dữ liệu, khởi tạo, xóa màn, vẽ chữ
├── docs/
│   ├── tinkered_luan.png        # Ảnh chạy demo
│   └── *.png                    # Hình trích từ datasheet SSD1306
└── README.md
```


## Tài liệu tham khảo

- SSD1306 Datasheet Rev 1.1 – Solomon Systech (mục 8.1.5 I2C, 8.7 GDDRAM, 9 Command Table, 10.1.3–10.1.5) và Application Note (Charge Pump, Software Initialization)
- Project trước: [DS3231 RTC Driver](https://github.com/BienLyLuan/DS3231-RTC-Driver-Arduino-C-I2C-)
