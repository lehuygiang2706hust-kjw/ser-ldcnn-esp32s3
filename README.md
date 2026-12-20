# Nhận diện cảm xúc tiếng nói trên ESP32-S3 (LDCNN + EmoDB)

Đồ án nhúng nhận diện cảm xúc từ giọng nói (Speech Emotion Recognition - SER).
Model CNN nhẹ dùng tích chập giãn (dilated), huấn luyện trên **EmoDB 2.0**, lượng tử hóa **int8** rồi chạy trên **ESP32-S3** với micro **INMP441**. Kết quả hiển thị trên màn hình OLED.

> **Trạng thái:** đang phát triển. Bản firmware hiện tại còn lỗi, xem mục [Vấn đề đã biết](#vấn-đề-đã-biết).

## Mục lục

- [Tổng quan](#tổng-quan)
- [Phần cứng](#phần-cứng)
- [Cấu trúc thư mục](#cấu-trúc-thư-mục)
- [Dữ liệu](#dữ-liệu)
- [Huấn luyện](#huấn-luyện)
- [Firmware](#firmware)
- [Kết quả](#kết-quả)
- [Vấn đề đã biết](#vấn-đề-đã-biết)
- [Tài liệu tham khảo](#tài-liệu-tham-khảo)

## Tổng quan

Luồng xử lý:

```
INMP441 (I2S) -> khung 3 giây, 16 kHz -> log-mel (40 dải) -> chuẩn hóa -> model int8 -> nhãn cảm xúc -> OLED
```

Bảy lớp cảm xúc, theo đúng thứ tự chỉ số của model:

| Chỉ số | Lớp | Ý nghĩa |
|---|---|---|
| 0 | anger | giận |
| 1 | boredom | chán |
| 2 | disgust | ghê tởm |
| 3 | fear | sợ |
| 4 | happiness | vui |
| 5 | neutral | trung tính |
| 6 | sadness | buồn |

## Phần cứng

| Linh kiện | Ghi chú |
|---|---|
| Board ESP32-S3 N16R8 | 16 MB flash, 8 MB PSRAM |
| Micro INMP441 | Micro MEMS giao tiếp I2S |
| OLED 0.96" (SSD1306, I2C) | Địa chỉ I2C 0x3C |

**Sơ đồ nối dây**

| INMP441 | ESP32-S3 |
|---|---|
| SCK | GPIO5 |
| WS | GPIO4 |
| SD | GPIO6 |
| VDD | 3V3 |
| GND | GND |
| L/R | GND (kênh trái) |

| OLED | ESP32-S3 |
|---|---|
| SDA | GPIO8 |
| SCL | GPIO9 |
| VCC | 3V3 |
| GND | GND |

Không dùng GPIO35, 36, 37 vì bản N16R8 dùng cho PSRAM.

## Cấu trúc thư mục

```
.
├── train.ipynb                 # Notebook huấn luyện và đánh giá
├── ldcnn_best.keras            # Model tốt nhất (float)
├── ldcnn_final.keras           # Model cuối (float)
├── ldcnn_nho.keras             # Model nhỏ ban đầu
├── ldcnn_final_int8.tflite     # Model lượng tử hóa int8
├── model_data.h                # Model dạng mảng C cho firmware
├── mel_tables.h                # Bảng dùng để tính log-mel trên board
├── curve_*.png, history_*.csv  # Đường cong huấn luyện
├── ketqua_*.csv                # Kết quả các lần thử
└── firmware/                   # Project PlatformIO cho ESP32-S3
```

## Dữ liệu

Bộ dữ liệu **không** nằm trong repo. Tải **EmoDB 2.0** tại https://zenodo.org/record/7447301, giải nén vào `data/emodb_2.0`.

- Dùng danh sách chuẩn (gold standard): 304 câu để huấn luyện (người nói 03, 08, 09, 10, 11, 13) và 231 câu để kiểm tra (người nói 12, 14, 15, 16). Hai nhóm người nói **không trùng nhau**.
- Âm thanh 16 kHz, câu dài trung bình khoảng 2,8 giây.

## Huấn luyện

Yêu cầu: Python 3.12.

```bash
python -m venv .venv
.venv\Scripts\activate          # Windows
pip install tensorflow librosa soundfile scikit-learn matplotlib pandas audformat ipykernel
```

Sau đó mở `train.ipynb` trong VS Code, chọn kernel `.venv` và chạy từng ô.

**Thông số đặc trưng** (phải khớp tuyệt đối với code C trên board):

| Thông số | Giá trị |
|---|---|
| Tần số lấy mẫu | 16000 Hz |
| Độ dài đầu vào | 3 giây (48000 mẫu), cắt giữa hoặc đệm 0 |
| FFT | 512 điểm |
| Cửa sổ / bước | 400 mẫu (25 ms) / 320 mẫu (20 ms), cửa sổ Hann |
| Số dải mel | 40 |
| Công suất | power = 2.0, sau đó lấy log(x + 1e-6) |
| `center` | False (không đệm đầu) |
| Chuẩn hóa | (x - mean) / std, tính trên tập train |

Kích thước đầu vào của model là `40 x 149 x 1`.

## Firmware

Project nằm trong thư mục `firmware/`, dùng PlatformIO với framework Arduino.

```bash
cd firmware
pio run                      # build
pio run --target upload      # nạp lên board
pio device monitor           # xem log (115200)
```

Hoặc dùng các nút Build, Upload, Monitor của extension PlatformIO trong VS Code.

## Kết quả

> Đang cập nhật. Điền độ chính xác (Accuracy) và độ nhạy trung bình (UA) trên tập kiểm tra theo người nói khi có số liệu chính thức.

| Model | Accuracy | UA |
|---|---|---|
| Float (`ldcnn_final.keras`) | ... | ... |
| Int8 (`ldcnn_final_int8.tflite`) | ... | ... |
| Trên board | ... | ... |

## Vấn đề đã biết

- Trên board, kết quả nhận diện đang bị lệch: model chỉ trả về một lớp (`sadness`). Đang kiểm tra khâu tính log-mel, chuẩn hóa và lượng tử hóa đầu vào trên firmware.
- EmoDB là giọng diễn của diễn viên Đức nên kết quả trên giọng thật, giọng tiếng Việt có thể thấp hơn.

## Tài liệu tham khảo

- EmoDB: Burkhardt, F. et al., *A database of German emotional speech*, Interspeech 2005.
- EmoDB 2.0: https://zenodo.org/record/7447301
