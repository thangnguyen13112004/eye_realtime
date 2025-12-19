#include <WiFi.h>
#include <WiFiUdp.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- Cấu hình Wi-Fi ---
const char* ssid = "LE";
const char* password = "13112004";

// --- Cấu hình UDP ---
WiFiUDP udp;
const unsigned int localUdpPort = 21324; // Cổng mặc định của LedFx/WLED
byte packetBuffer[512]; 

// --- Cấu hình OLED 128x32 ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- Thông số mắt ---
int eyeX_L = 20;
int eyeX_R = 50;
int eyeY = 16;
int eyeWidth = 15;
int currentEyeHeight = 10;
String currentColorName = "WAITING...";

void setup() {
  Serial.begin(115200);
  
  // Kết nối WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { 
    delay(500); 
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP()); // Dùng IP này điền vào LedFx/Hyperion

  udp.begin(localUdpPort);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { for(;;); }
  display.clearDisplay();
  display.setTextColor(WHITE);
}

void loop() {
  int packetSize = udp.parsePacket();
  if (packetSize) {
    udp.read(packetBuffer, packetSize);

    // Giả sử dữ liệu gửi tới là định dạng [R, G, B]
    int r = packetBuffer[0];
    int g = packetBuffer[1];
    int b = packetBuffer[2];

    // 1. Chuyển đổi RGB sang Tên màu đơn giản
    currentColorName = identifyColor(r, g, b);

    // 2. Lấy độ sáng (Intensity) để làm độ cao mắt nhảy theo nhạc
    // Công thức tính độ sáng tương đối: Y = 0.2126R + 0.7152G + 0.0722B
    int intensity = (r + g + b) / 3;
    currentEyeHeight = map(intensity, 0, 255, 4, 28);
  }

  drawUI();
}

// Hàm nhận diện tên màu sắc
String identifyColor(int r, int g, int b) {
  if (r < 20 && g < 20 && b < 20) return "BLACK";
  if (r > 200 && g > 200 && b > 200) return "WHITE";
  if (r > g && r > b) return "RED";
  if (g > r && g > b) return "GREEN";
  if (b > r && b > g) return "BLUE";
  if (r > 150 && g > 150 && b < 100) return "YELLOW";
  if (r > 150 && b > 150 && g < 100) return "PURPLE";
  return "DYNAMIC";
}

void drawUI() {
  display.clearDisplay();

  // Vẽ mắt bên trái (Nhảy theo cường độ âm thanh/màu sắc)
  int yPos = (SCREEN_HEIGHT / 2) - (currentEyeHeight / 2);
  display.fillRoundRect(eyeX_L, yPos, eyeWidth, currentEyeHeight, 4, WHITE);
  display.fillRoundRect(eyeX_R, yPos, eyeWidth, currentEyeHeight, 4, WHITE);

  // Vẽ khung phân cách
  display.drawFastVLine(80, 5, 22, WHITE);

  // Hiển thị tên màu bên phải
  display.setTextSize(1);
  display.setCursor(88, 8);
  display.print("COLOR:");
  display.setCursor(88, 20);
  display.print(currentColorName);

  display.display();
}