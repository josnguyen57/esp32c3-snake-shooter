\# ESP32-C3 3-Color Snake Shooter (WS2812)



Trò chơi bắn rắn 3 màu (\*\*Xanh lục – Vàng – Đỏ\*\*) trên dải LED WS2812 (mặc định 120 LED), điều khiển bằng 3 nút nhấn. Rắn bò từ cuối dải (`LED 119`) về đích (`LED 0`), đạn có vệt 3 LED mờ dần bắn từ `LED 0` lên và hỗ trợ spam liên tục.



\## Tính năng

\- \*\*Hướng chơi 1D đảo chiều:\*\* Rắn xuất phát từ `LED 119` về `LED 0`; đạn bắn từ `LED 0` tiến lên.

\- \*\*3 màu điều khiển:\*\* Xanh lục, Vàng, Đỏ tương ứng 3 nút nhấn.

\- \*\*Cấp độ tăng dần:\*\*

&#x20; - Level 1: 20 đốt (màu xen kẽ hoặc cụm liên tục 2–4 đốt), tốc độ `1000 ms / 1 LED`.

&#x20; - Màn sau: tăng độ dài và tăng tốc dần (tối thiểu `200 ms / 1 LED`).

\- \*\*Vệt đạn \& spam liên tục:\*\* Mảng tối đa 16 viên đạn bay đồng thời, vệt sáng 3 LED giảm dần độ sáng.

\- \*\*Hiệu ứng trạng thái:\*\*

&#x20; - Qua màn: cầu vồng chạy kèm twinkle toàn dải (3 giây).

&#x20; - Chạm đích: nháy đỏ toàn dải; nhấn nút bất kỳ để chơi lại từ Level 1.



\## Phần cứng \& Sơ đồ đấu nối



| Linh kiện | Chân ESP32-C3 | Ghi chú |

| :--- | :--- | :--- |

| WS2812 DIN | `GPIO 4` | Nên qua điện trở `220Ω–470Ω` |

| WS2812 5V / GND | Nguồn 5V ngoài / GND chung | Bắt buộc nối chung mass với ESP32-C3 |

| Nút Xanh lục | `GPIO 5` | `INPUT\_PULLUP` (nút nối `GPIO 5` – `GND`) |

| Nút Vàng | `GPIO 6` | `INPUT\_PULLUP` (nút nối `GPIO 6` – `GND`) |

| Nút Đỏ | `GPIO 7` | `INPUT\_PULLUP` (nút nối `GPIO 7` – `GND`) |



\## Cài đặt \& Nạp code



\### Cách 1: PlatformIO

1\. Mở thư mục dự án trong VS Code + PlatformIO.

2\. Kiểm tra `NUM\_LEDS` trong `src/main.cpp` (mặc định `120`).

3\. Nạp firmware: `pio run -t upload`.



\### Cách 2: Arduino IDE

1\. Cài thư viện \*\*FastLED\*\* trong Library Manager.

2\. Copy nội dung `src/main.cpp` vào file `.ino`.

3\. Chọn board ESP32-C3, cấu hình USB CDC/serial phù hợp và nạp code.



\## Tùy chỉnh nhanh

\- `NUM\_LEDS`: số bóng LED trên dây.

\- `BRIGHTNESS`: giới hạn độ sáng (0–255) để giảm sụt áp nguồn.

\- `BULLET\_SPEED`, `FIRE\_COOLDOWN`, `MAX\_BULLETS`: nhịp bay và mật độ spam đạn.

