# Găng tay 16 từ và VietASL trên một ESP32-S3

Sketch này dành cho ESP32-S3 N16R8. Găng dùng model đã huấn luyện **16 từ + NONE**, bộ ghép câu và giọng Ngọc Huyền từ `newbie4/esp32_s3_gang_tay_16_tu/firmware`. ESP32-S3 tự đọc 5 flex và MPU6050, nhận diện rồi phát câu qua MAX98357A. Hai nhãn hỗ trợ `NEED_HELP` và `CAN_I_HELP_YOU` đọc thành “Tôi cần giúp đỡ” và “Tôi có thể giúp gì cho bạn”.

VietASL Web là app trong `vietasl-web/vietasl-web`. App nhận lời nói từ micro trình duyệt hoặc từ INMP441 qua ESP32-S3, dựng avatar và truyền hình tới TFT. App có thể mở bằng `chay-app.ps1` bên dưới.

| Thiết bị | Tín hiệu | ESP32-S3 |
|---|---|---|
| Flex | Cái, trỏ, giữa, áp út, út | 8, 7, 6, 5, 4 |
| MPU6050 | SDA, SCL | 17, 18 |
| INMP441 | SCK, WS, SD | **9, 10, 46** |
| INMP441 | VDD, GND, L/R | 3V3, GND, GND |
| MAX98357A | BCLK, LRC, DIN | 47, 48, 21 |
| ST7789 240 × 320 | SCK, MOSI, CS, DC, RST | 38, 39, 42, 40, 41 |

Giữ mạch chia áp flex và nguồn của các module như hệ thống cũ. Nối chung GND. GPIO46 là chân đọc trạng thái lúc khởi động, chỉ nối với SD của INMP441 theo bảng, không kéo lên 3V3. Loa phát qua I²S số 0, micro thu qua I²S số 1. INMP441 tạm bỏ qua âm thanh khi loa đang đọc và trong khoảng 400 ms sau đó.

Sketch dùng Arduino ESP32 core **2.0.14**, các thư viện Adafruit MPU6050, Adafruit GFX, Adafruit ST7735/ST7789, WebSockets, ArduinoJson 7, JPEGDecoder và U8g2_for_Adafruit_GFX. `device.local.h` giữ cấu hình Wi‑Fi và Groq trong máy. Khi chuyển sketch sang máy khác, sao chép `device.example.h` thành `device.local.h` rồi điền cấu hình. Thiếu khóa Groq vẫn dùng được micro trình duyệt và TFT. `GROQ_ROOT_CA` cho phép xác thực chứng chỉ HTTPS khi có CA phù hợp. Nếu để trống, nhánh INMP441 dùng chế độ HTTPS của firmware VietASL cũ, bỏ qua xác thực chứng chỉ.

Từ thư mục `do an`:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\vietasl_glove_s3\nap.ps1 -CompileOnly
powershell -NoProfile -ExecutionPolicy Bypass -File .\vietasl_glove_s3\nap.ps1 -Port COMx
powershell -NoProfile -ExecutionPolicy Bypass -File .\vietasl_glove_s3\chay-app.ps1
```

Thay `COMx` bằng cổng của bo. Thêm `-NativeUsb` nếu nạp qua cổng USB native. Nếu gặp lỗi ở bước `Running stub...`, thêm `-RomLoader` để nạp qua bộ nạp ROM.

### Dùng bằng pin ngoài

1. Cấp nguồn và làm theo chữ trên TFT. Nếu chưa lưu mốc flex, duỗi rồi gập bàn tay theo nhắc. Giữ tay yên để lấy mốc MPU. Khi thấy **Mời làm ký hiệu**, găng đã sẵn sàng, kể cả khi chưa có Wi-Fi.
2. Làm một hoặc nhiều ký hiệu rồi đưa tay về tư thế nghỉ đã train (`NONE`). TFT báo **Đang nhận ký hiệu**. Thanh chờ đầy sau 10 cửa sổ nghỉ liên tiếp. Nếu ký hiệu tiếp trước khi thanh đầy, găng tiếp tục nhận cùng câu. Khi loa đọc, TFT hiện câu đã chốt. Có thể làm tiếp câu mới ngay khi găng trở về màn hình chờ.
3. Để trả lời, cho máy chạy web và bo vào cùng mạng Wi-Fi. Chạy `chay-app.ps1` trên máy tính, mở `http://localhost:3000`, bấm **ESP32** (biểu tượng màn hình), nhập **IP** ghi ở cuối TFT và kết nối. Khi TFT báo **Web đã kết nối**, đóng hộp kết nối để về trang avatar.
4. Chọn **Micro trên găng** hoặc **Micro trình duyệt**, bấm **Nói trả lời**, chờ dòng **Mời nói vào micro…** trên web rồi nói. INMP441 dùng Groq qua Internet. Cũng có thể gõ câu và bấm **Dịch**. Găng giữ lượt khi đang nhận hoặc đọc câu.
5. Khi avatar diễn xong, TFT tiếp tục nhận hình trực tiếp từ web, kể cả khi nhân vật hạ tay và chờ. Bấm **Xem lại** để phát lại câu vừa diễn hoặc **Nói trả lời** để nói câu mới. Người đeo có thể làm ký hiệu trong lúc avatar chờ. Găng chuyển màn hình khi nhận hai dự đoán liên tiếp cùng một ký hiệu và tính cả hai vào câu. Bấm **Hủy** trong lượt trả lời hoặc ngắt kết nối để về găng. Sau khi loa đọc xong, TFT hiện **Đã đọc xong** trong 2,5 giây. Có thể chọn **0.5x** ở mục tốc độ trên web để xem động tác chậm hơn.

Serial Monitor dùng 115200 baud để chẩn đoán. Gửi `T` để thử loa hoặc `V80` để đặt âm lượng 80%.
