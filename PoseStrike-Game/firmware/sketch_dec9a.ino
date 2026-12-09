#include <M5Unified.h>

// === 防誤觸核心參數（可依實際手感微調） ===
const float ACCEL_THRESHOLD = 3.8;   // 加速度門檻 (G)：拉高以過濾輕微搖晃
const float GYRO_THRESHOLD  = 350.0; // 角速度門檻 (度/秒)：確保有明確揮動弧度
const int   MIN_TRIGGER_COUNT = 2;   // 連續達標次數：過濾單點雜訊突波
const unsigned long COOLDOWN_MS = 450; // 出招後冷卻時間 (毫秒)

unsigned long lastAttackTime = 0;
int triggerCounter = 0;

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);

  M5.Display.setTextSize(2);
  M5.Display.println("Anti-Shake Ready");
}

void loop() {
  M5.update();
  
  float ax, ay, az;
  float gx, gy, gz;

  // 同時讀取加速度 (G) 與陀螺儀角速度 (dps)
  if (M5.Imu.getAccelData(&ax, &ay, &az) && M5.Imu.getGyroData(&gx, &gy, &gz)) {
    // 1. 計算扣除 1G 重力後的動態加速度
    float totalAccel = sqrt(ax * ax + ay * ay + az * az);
    float dynAccel = abs(totalAccel - 1.0);

    // 2. 計算三軸合角速度 (揮動旋轉速度)
    float totalGyro = sqrt(gx * gx + gy * gy + gz * gz);

    // 3. 雙重條件檢查：必須「用力」且「有揮動弧度」
    if (dynAccel > ACCEL_THRESHOLD && totalGyro > GYRO_THRESHOLD) {
      triggerCounter++;
    } else {
      triggerCounter = 0; // 未達標就歸零，過濾短暫抖動
    }

    unsigned long now = millis();
    // 連續達標且超過冷卻時間才正式發送攻擊
    if (triggerCounter >= MIN_TRIGGER_COUNT && (now - lastAttackTime > COOLDOWN_MS)) {
      lastAttackTime = now;
      triggerCounter = 0; // 重置計數器
      
      // 傳送 JSON 給網頁
      Serial.print("{\"event\":\"ATTACK\",\"power\":");
      Serial.print(dynAccel, 2);
      Serial.println("}");

      // 螢幕閃爍提示
      M5.Display.fillScreen(RED);
      delay(60);
      M5.Display.fillScreen(BLACK);
    }
  }
  delay(10); // 100Hz 取樣率
}