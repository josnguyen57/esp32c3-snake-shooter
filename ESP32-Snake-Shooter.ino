#include <FastLED.h>
// Chào ae, mình là Hoàng Đây! BẢN NÀY DÀNH CHO AE BIẾT SỬ DỤNG ARDUINO IDE ĐỂ UPLOAD, AE CỨ THEO HƯỚNG DẪN NHƯ VIDEO LÀ LÀM ĐƯỢC//
// https://josnguyen57.github.io/esp32c3-snake-shooter/ ĐÂY LÀ WEB BUILD SẴN FILE CHO AE MUỐN ĂN LIỀN, CẮM LÀ NẠP//
// ================= CẤU HÌNH PHẦN CỨNG =================
#define LED_PIN     4       // Chân dữ liệu LED WS2812
#define NUM_LEDS    120     // Tổng số bóng LED trên dây (0 -> 119)
#define BRIGHTNESS  100     // Độ sáng (0-255)

#define BTN_GREEN   5       // Nút bắn màu Xanh lục
#define BTN_YELLOW  6       // Nút bắn màu Vàng
#define BTN_RED     7       // Nút bắn màu Đỏ

CRGB leds[NUM_LEDS];

// ================= ĐỊNH NGHĨA MÀU SẮC =================
// 0: Trống, 1: Xanh lục, 2: Vàng, 3: Đỏ
const CRGB COLOR_PALETTE[4] = {
  CRGB::Black,      // 0
  CRGB::Green,      // 1 - Xanh lục
  CRGB::Yellow,     // 2 - Vàng
  CRGB::Red         // 3 - Đỏ
};

// ================= BIẾN TRÒ CHƠI =================
enum GameState {
  PLAYING,
  LEVEL_UP,
  GAME_OVER
};
GameState currentState = PLAYING;

int level = 1;
unsigned long moveInterval = 1000; // LV1: 1000ms (1s) / 1 LED
unsigned long lastMoveTime = 0;

// Mảng lưu dữ liệu thân rắn: snake[0] là đầu rắn, snake[snakeLen - 1] là đuôi rắn
uint8_t snake[NUM_LEDS];
int snakeLen = 0;   // Độ dài hiện tại của rắn
int headPos = 0;    // Vị trí đầu rắn trên dây LED (bò từ NUM_LEDS-1 về 0)

// Hệ thống nhiều viên đạn để spam liên tục
struct Bullet {
  bool active;
  int pos;
  uint8_t color;
  unsigned long lastStep;
};
const int MAX_BULLETS = 16;
Bullet bullets[MAX_BULLETS];

const unsigned long BULLET_SPEED = 14;    // Tốc độ đạn bay (14ms / 1 LED)
const unsigned long FIRE_COOLDOWN = 45;   // Khoảng nghỉ tối thiểu giữa 2 lần bắn (ms)
unsigned long lastFireTime = 0;

// Chống dội nút nhanh cho spam
unsigned long lastDebounceTime[3] = {0, 0, 0};
const unsigned long DEBOUNCE_DELAY = 35;
bool lastBtnState[3] = {HIGH, HIGH, HIGH};

// ================= KHỞI TẠO =================
void setup() {
  Serial.begin(115200);

  pinMode(BTN_GREEN, INPUT_PULLUP);
  pinMode(BTN_YELLOW, INPUT_PULLUP);
  pinMode(BTN_RED, INPUT_PULLUP);

  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.clear();
  FastLED.show();

  randomSeed(esp_random());
  startLevel(1);
}

// ================= VÒNG LẶP CHÍNH =================
void loop() {
  switch (currentState) {
    case PLAYING:
      handleButtons();
      updateBullets();
      updateSnake();
      renderGame();
      break;

    case LEVEL_UP:
      playRainbowTwinkleEffect(3000); // Hiệu ứng chúc mừng 3 giây
      startLevel(level + 1);
      break;

    case GAME_OVER:
      playGameOverBlink();
      if (anyButtonPressed()) {
        delay(200);
        startLevel(1);
      }
      break;
  }
}

// ================= CÁC HÀM XỬ LÝ GAME =================

void clearBullets() {
  for (int i = 0; i < MAX_BULLETS; i++) {
    bullets[i].active = false;
    bullets[i].pos = 0;
    bullets[i].color = 0;
    bullets[i].lastStep = 0;
  }
}

void startLevel(int lv) {
  level = lv;

  // LV1 = 20 đốt, mỗi màn tăng 2 đốt (giới hạn tối đa để còn khoảng trống bắn)
  int maxAllowedLen = max(1, (NUM_LEDS * 2) / 3);
  snakeLen = min(20 + (level - 1) * 2, maxAllowedLen);

  // Đầu rắn xuất phát ở cuối dải (LED 119), thân trải về phía sau (119 + i)
  headPos = NUM_LEDS - 1;

  // Tốc độ tăng chậm: LV1 = 1000ms, mỗi màn nhanh hơn 80ms (tối thiểu 200ms)
  moveInterval = max(200, 1000 - (level - 1) * 80);

  // Sinh màu ngẫu nhiên: xen kẽ (1 đốt) hoặc cụm liên tục (2-4 đốt cùng màu)
  int i = 0;
  uint8_t prevColor = 0;
  while (i < snakeLen) {
    uint8_t newColor;
    do {
      newColor = random(1, 4); // 1: Xanh, 2: Vàng, 3: Đỏ
    } while (newColor == prevColor);
    prevColor = newColor;

    int groupLen = (random(0, 2) == 0) ? 1 : random(2, 5);
    for (int g = 0; g < groupLen && i < snakeLen; g++) {
      snake[i] = newColor;
      i++;
    }
  }

  clearBullets();
  lastFireTime = 0;
  lastMoveTime = millis();
  currentState = PLAYING;
}

void handleButtons() {
  int pins[3] = {BTN_GREEN, BTN_YELLOW, BTN_RED};
  uint8_t colors[3] = {1, 2, 3};
  unsigned long now = millis();

  for (int i = 0; i < 3; i++) {
    bool reading = digitalRead(pins[i]);
    if (reading == LOW && lastBtnState[i] == HIGH) {
      if (now - lastDebounceTime[i] >= DEBOUNCE_DELAY) {
        fireBullet(colors[i]);
        lastDebounceTime[i] = now;
      }
    }
    lastBtnState[i] = reading;
  }
}

bool anyButtonPressed() {
  return (digitalRead(BTN_GREEN) == LOW ||
          digitalRead(BTN_YELLOW) == LOW ||
          digitalRead(BTN_RED) == LOW);
}

void fireBullet(uint8_t color) {
  if (snakeLen <= 0 || currentState != PLAYING) return;

  unsigned long now = millis();
  if (now - lastFireTime < FIRE_COOLDOWN) return;

  // Tìm khe trống trong mảng đạn
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (!bullets[i].active) {
      bullets[i].active = true;
      bullets[i].pos = 0; // Đạn bắn từ LED đầu tiên (index 0)
      bullets[i].color = color;
      bullets[i].lastStep = now;
      lastFireTime = now;
      return;
    }
  }
}

void updateBullets() {
  unsigned long now = millis();

  // Cập nhật bước bay cho từng viên đạn
  for (int i = 0; i < MAX_BULLETS; i++) {
    if (!bullets[i].active) continue;

    if (now - bullets[i].lastStep >= BULLET_SPEED) {
      bullets[i].lastStep = now;
      bullets[i].pos++;
    }
  }

  // Xử lý va chạm theo thứ tự viên xa nhất (pos lớn nhất) trước
  while (currentState == PLAYING && snakeLen > 0) {
    int farthestIdx = -1;
    int farthestPos = -1;

    for (int i = 0; i < MAX_BULLETS; i++) {
      if (bullets[i].active && bullets[i].pos >= headPos && bullets[i].pos > farthestPos) {
        farthestPos = bullets[i].pos;
        farthestIdx = i;
      }
    }

    if (farthestIdx == -1) break;

    uint8_t hitColor = bullets[farthestIdx].color;
    bullets[farthestIdx].active = false;
    checkHit(hitColor);
  }
}

void checkHit(uint8_t bulletColor) {
  if (snakeLen <= 0) return;

  uint8_t headColor = snake[0];

  if (bulletColor == headColor) {
    // Bắn trúng đầu rắn: dịch mảng sang trái để bỏ đốt đầu
    for (int i = 0; i < snakeLen - 1; i++) {
      snake[i] = snake[i + 1];
    }
    snakeLen--;
    headPos++; // Đầu rắn lùi lại phía cuối dải (tăng index)

    if (snakeLen <= 0) {
      currentState = LEVEL_UP;
    }
  } else {
    // Bắn trượt: chèn đốt mới vào đầu rắn (nếu còn chỗ lùi về cuối dải)
    if (headPos < NUM_LEDS - 1 && snakeLen < NUM_LEDS) {
      for (int i = snakeLen; i > 0; i--) {
        snake[i] = snake[i - 1];
      }
      snake[0] = bulletColor;
      snakeLen++;
      headPos++;
    } else {
      currentState = GAME_OVER;
    }
  }
}

void updateSnake() {
  if (millis() - lastMoveTime >= moveInterval) {
    lastMoveTime = millis();
    headPos--;

    // Rắn chạm đích (LED 0)
    if (headPos <= 0) {
      currentState = GAME_OVER;
    }
  }
}

void renderGame() {
  FastLED.clear();

  // Vẽ thân rắn từ đầu (headPos) lùi về phía sau (headPos + i)
  for (int i = 0; i < snakeLen; i++) {
    int ledIdx = headPos + i;
    if (ledIdx >= 0 && ledIdx < NUM_LEDS) {
      leds[ledIdx] = COLOR_PALETTE[snake[i]];
    }
  }

  // Vẽ toàn bộ đạn đang bay + vệt 3 LED nhạt màu dần về phía sau
  const uint8_t trailFade[3] = {255, 120, 40};
  for (int b = 0; b < MAX_BULLETS; b++) {
    if (!bullets[b].active) continue;

    CRGB baseColor = COLOR_PALETTE[bullets[b].color];
    for (int t = 0; t < 3; t++) {
      int idx = bullets[b].pos - t;
      if (idx >= 0 && idx < NUM_LEDS) {
        CRGB seg = baseColor;
        seg.nscale8(trailFade[t]);
        leds[idx] |= seg;
      }
    }
  }

  // Đánh dấu đích tại LED 0 bằng màu trắng mờ
  leds[0] |= CRGB(20, 20, 20);

  FastLED.show();
}

// ================= HIỆU ỨNG =================

void playRainbowTwinkleEffect(unsigned long durationMs) {
  unsigned long start = millis();
  uint8_t gHue = 0;

  while (millis() - start < durationMs) {
    fill_rainbow(leds, NUM_LEDS, gHue, 7);
    gHue += 4;

    if (random8() < 120) {
      leds[random16(NUM_LEDS)] += CRGB::White;
    }

    FastLED.show();
    delay(20);
  }
}

void playGameOverBlink() {
  fill_solid(leds, NUM_LEDS, CRGB::Red);
  FastLED.show();
  for (int i = 0; i < 20; i++) {
    if (anyButtonPressed()) return;
    delay(15);
  }

  FastLED.clear();
  FastLED.show();
  for (int i = 0; i < 20; i++) {
    if (anyButtonPressed()) return;
    delay(15);
  }
}
