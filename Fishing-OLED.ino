#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED显示屏参数
#define SCREEN_WIDTH 128  // OLED显示屏宽度，单位：像素
#define SCREEN_HEIGHT 64  // OLED显示屏高度，单位：像素
#define OLED_RESET    -1  // Reset pin # (or -1 if sharing Arduino reset pin)

// 创建SSD1306显示对象，连接I2C (SDA, SCL pins)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// 自定义I2C引脚
#define SDA_PIN 6
#define SCL_PIN 5

// 电压检测引脚
#define VOLTAGE_PIN 1  // 使用A0引脚检测电压
#define VOLTAGE_SAMPLES 10  // 采样次数，用于平滑电压读数
// 随机移动设置（全局）
int x_pos = SCREEN_WIDTH / 2;        // 当前方块中心X坐标
int moveMax = 5;                     // 每步最多移动像素数（正负）
unsigned long lastMoveMillis = 0;    // 上次移动时间
unsigned long moveInterval = 100;    // 移动时间间隔（毫秒）

//游戏机制
int count_win = 0;
bool fishCaught = false; // 标记鱼是否已被计数，防止持续重叠时重复增加

void setup() {
  Serial.begin(115200);
  
  // 初始化电压检测引脚
  pinMode(VOLTAGE_PIN, INPUT);
  
  // 初始化I2C，使用自定义引脚
  Wire.begin(SDA_PIN, SCL_PIN);
  
  // SSD1306_SWITCHCAPVCC = 从3.3V或Vcc引脚产生显示电压
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { // I2C地址通常是0x3C
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // 无限循环，不继续执行
  }

  // 清除缓冲区
  display.clearDisplay();
  
  // 设置文本参数
  display.setTextSize(1);      // 正常1:1像素比例
  display.setTextColor(SSD1306_WHITE); // 画白色文字
  display.setCursor(0,0);      // 从左上角开始

  // 显示文本
  display.println(F("Hello, World!"));
  display.println(F("OLED Display"));
  display.println(F("Working!"));
  
  // 显示缓冲区内容到屏幕
  display.display();
  
  Serial.println("OLED initialized successfully!");

  // 用模拟噪声为随机数发生器播种（更好的初始随机性）
  randomSeed(analogRead(VOLTAGE_PIN));

  delay(1000);

}

// 读取电压值的函数
float readVoltage() {
  long sum = 0;
  // 多次采样取平均值，减少噪声
  for(int i = 0; i < VOLTAGE_SAMPLES; i++) {
    sum += analogRead(VOLTAGE_PIN);
    delay(2);
  }
  float average = (float)sum / VOLTAGE_SAMPLES;
  
  // 将ADC值转换为电压值
  // 假设使用3.3V参考电压，12位ADC (ESP32) 或 10位ADC (Arduino)
  #ifdef ESP32
    float voltage = (average * 3.3) / 4095.0;  // ESP32: 12位ADC
  #else
    float voltage = (average * 5.0) / 1023.0;  // Arduino: 10位ADC, 5V参考
  #endif
  
  return voltage;
}

void loop() {
  // 读取电压值
  float voltage = readVoltage();
  
  // 清除屏幕
  display.clearDisplay();
  
  // 计算圆的半径（根据电压值）
  // 电压范围：0V到最大参考电压
    float maxVoltage = 1.6;
  
  
  // 限制电压在有效范围内
  float constrainedVoltage = constrain(voltage, 0, maxVoltage);
  
  // 将电压映射到圆的半径 (5到30像素)
  // int radius = map(constrainedVoltage * 100, 0, maxVoltage * 100, 5, 30);

  // 方块尺寸
  int side_fish = 5;
  int side = 10; // 方块边长（像素）

  int x_square = map(constrainedVoltage * 100, 0, maxVoltage * 100, 0, 128);


  // 计算屏幕中心位置
  int centerX = SCREEN_WIDTH / 2;
  int centerY = SCREEN_HEIGHT / 2;

  // 更新方块 X 位置：随机左右移动
    if (millis() - lastMoveMillis >= moveInterval) {
      int delta = random(0, moveMax + 1); // 包含 moveMax
      int derection = random(0, 2) * 2 - 1; // 随机方向：-1 或 +1
      delta *= derection;
      x_pos += delta;
      int half = side / 2;
      x_pos = constrain(x_pos, half, SCREEN_WIDTH - half);
      lastMoveMillis = millis();
    }
  
  
  // 显示标题（小字体）
  // display.setTextSize(1);
  // display.setTextColor(SSD1306_WHITE);
  // display.setCursor(20, 0);
  // display.println(F("Voltage Circle"));
  
  // 在中央画圆
  // display.drawCircle(centerX, centerY, radius, SSD1306_WHITE);
  // 可选：填充圆形（实心圆）
  // display.fillCircle(centerX, centerY, radius, SSD1306_WHITE);

  // 方块（以 x_pos, centerY 为中心绘制正方形）
  // 计算方块左上角位置，确保不超出屏幕边界
  int half = side / 2;
  int rect_x = constrain(x_pos - half, 0, SCREEN_WIDTH - side * 2);
  int rect_y = constrain(centerY - half, 0, SCREEN_HEIGHT - side);
  display.drawRect(rect_x, rect_y, side * 2, side, SSD1306_WHITE);

   // 计算鱼方块左上角位置，确保不超出屏幕边界
  int half_fish = side_fish / 2;
  int rect_x_fish = constrain(x_square - half_fish, 0, SCREEN_WIDTH - side_fish);
  int rect_y_fish = constrain(centerY - half_fish, 0, SCREEN_HEIGHT - side_fish);
  display.drawRect(rect_x_fish, rect_y_fish, side_fish, side_fish, SSD1306_WHITE);
  display.fillRect(rect_x_fish, rect_y_fish, side_fish, side_fish, SSD1306_WHITE);

  // 判断小方块（鱼）是否完全在大方块（玩家）内：包含检测
  int playerW = side * 2;
  int playerH = side;
  int fishW = side_fish;
  int fishH = side_fish;

  bool contains = (rect_x <= rect_x_fish) && (rect_x + playerW >= rect_x_fish + fishW)
               && (rect_y <= rect_y_fish) && (rect_y + playerH >= rect_y_fish + fishH);

  if (contains) {
    count_win = count_win + 1;
    fishCaught = true;
  } else if (!contains) {
    // 当鱼离开玩家方块时重置标志，允许下一次计数
    count_win = count_win - 2;
    fishCaught = false;
  }

  // 达到 10 次后显示 FISH! 并开始下一轮
  if (count_win >= 10) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    // 近似居中显示（每字符宽度约 12 像素，5 个字符）
    int textW = 12 * 5;
    int textH = 16; // 近似文本高度
    int tx = centerX - textW / 2;
    int ty = centerY - textH / 2;
    display.setCursor(tx, ty);
    display.println(F("FISH!"));
    display.display();
    delay(3000);

    // 重置状态，开始下一轮
    count_win = 0;
    fishCaught = false;
    x_pos = SCREEN_WIDTH / 2;
    display.clearDisplay();
  } else if (count_win <= -20){
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    // 近似居中显示（每字符宽度约 12 像素，5 个字符）
    int textW = 12 * 5;
    int textH = 16; // 近似文本高度
    int tx = centerX - textW / 2;
    int ty = centerY - textH / 2;
    display.setCursor(tx, ty);
    display.println(F("FAIL!"));
    display.display();
    delay(3000);

    // 重置状态，开始下一轮
    count_win = 0;
    fishCaught = false;
    x_pos = SCREEN_WIDTH / 2;
    display.clearDisplay();
  }
  
  

  
  // 在圆的中心显示电压值
  // display.setTextSize(1);
  // display.setTextColor(SSD1306_BLACK); // 黑色字体在白色圆内可见
  
  // 计算文本居中位置
  // String voltageStr = String(voltage, 1) + "V";
  // int textWidth = voltageStr.length() * 6; // 估算文本宽度
  // int textX = centerX - textWidth / 2;
  // int textY = centerY - 4; // 垂直居中
  
  // display.setCursor(textX, textY);
  // display.println(voltageStr);
  
  // 在屏幕下方显示详细信息
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // 显示ADC值
  display.setCursor(0, SCREEN_HEIGHT - 8);
  display.print(F("count_win: "));
  display.println(count_win);

  // 显示电压值（详细）
  // display.setCursor(0, SCREEN_HEIGHT - 16);
  // display.print(F("V: "));
  // display.print(voltage, 3);
  // display.print(F(" R: "));
  // display.println(radius);
  
  // 显示ADC值
  // display.setCursor(0, SCREEN_HEIGHT - 8);
  // display.print(F("ADC: "));
  // display.println(analogRead(VOLTAGE_PIN));
  
  // 更新显示
  display.display();
  
  // 串口输出电压值
  Serial.print("Voltage: ");
  Serial.print(voltage, 3);
  Serial.print("V, Size: ");
  Serial.print(side);
  Serial.print(", ADC: ");
  Serial.println(analogRead(VOLTAGE_PIN));
  
  delay(100); // 更快的更新频率，让圆形变化更流畅
}
