#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "driver/i2s_std.h"

// OLED (I2C)
#define SDA_PIN 8
#define SCL_PIN 9
#define OLED_ADDR 0x3C

// Micro INMP441 (I2S): đúng theo dây của bạn
#define I2S_SCK 5
#define I2S_WS 4
#define I2S_SD 6

#define SAMPLE_RATE 16000
#define BLOCK 512

Adafruit_SSD1306 display(128, 64, &Wire, -1);
static int32_t buf[BLOCK];
static i2s_chan_handle_t rx_chan = NULL;

void setupI2S() {
  i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
  esp_err_t err = i2s_new_channel(&chan_cfg, NULL, &rx_chan);
  if (err != ESP_OK) {
    Serial.printf("i2s_new_channel loi: %d\n", (int)err);
    return;
  }

  i2s_std_config_t std_cfg = {};
  std_cfg.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE);
  std_cfg.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO);
  std_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;  // L/R nối GND = kênh trái
  std_cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
  std_cfg.gpio_cfg.bclk = (gpio_num_t)I2S_SCK;
  std_cfg.gpio_cfg.ws = (gpio_num_t)I2S_WS;
  std_cfg.gpio_cfg.dout = I2S_GPIO_UNUSED;
  std_cfg.gpio_cfg.din = (gpio_num_t)I2S_SD;

  err = i2s_channel_init_std_mode(rx_chan, &std_cfg);
  if (err != ESP_OK) {
    Serial.printf("i2s init loi: %d\n", (int)err);
    return;
  }
  err = i2s_channel_enable(rx_chan);
  if (err != ESP_OK) {
    Serial.printf("i2s enable loi: %d\n", (int)err);
  }
}

// Trả về mức âm lượng 0..100 (thang dB)
int readLevel() {
  size_t bytes = 0;
  esp_err_t err = i2s_channel_read(rx_chan, buf, sizeof(buf), &bytes, 1000);
  if (err != ESP_OK || bytes == 0) return 0;
  int n = bytes / 4;

  // INMP441 xuất 24 bit nằm ở đầu khung 32 bit, dịch phải 8 bit
  double sum = 0;
  for (int i = 0; i < n; i++) sum += (buf[i] >> 8);
  double mean = sum / n;  // bỏ thành phần DC

  double sq = 0;
  for (int i = 0; i < n; i++) {
    double v = (buf[i] >> 8) - mean;
    sq += v * v;
  }
  double rms = sqrt(sq / n);
  double db = 20.0 * log10((rms + 1.0) / 8388608.0);  // dBFS
  int level = (int)((db + 80.0) * 2.0);               // -80 dB -> 0, -30 dB -> 100
  return constrain(level, 0, 100);
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("Khoi tao OLED that bai");
  }

  setupI2S();
  Serial.println("San sang. Hay noi hoac vo tay truoc micro.");
}

void loop() {
  int level = readLevel();
  Serial.println(level);

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.printf("LEVEL: %d", level);
  display.drawRect(0, 16, 128, 16, SSD1306_WHITE);
  display.fillRect(2, 18, (124 * level) / 100, 12, SSD1306_WHITE);
  display.setCursor(0, 44);
  display.print("Listening...");
  display.display();
}