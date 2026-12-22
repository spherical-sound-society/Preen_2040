#include "display.h"
#include "splash.h"
#include <stdio.h>
#include <string>

namespace ono_sendai {

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire1, OLED_RESET);

static void printCentered(const char* text, int16_t centerX, int16_t y) {
  int16_t x1;
  int16_t y1;
  uint16_t width;
  uint16_t height;
  display.getTextBounds(text, 0, 0, &x1, &y1, &width, &height);
  display.setCursor(centerX - (width / 2) - x1, y);
  display.print(text);
}

void Display::Init() {
  Wire1.setSDA(6);
  Wire1.setSCL(7);
  // Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;)
      ;
  }
  display.setRotation(2);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  introFLASH();
}


void Display::refreshMap(uint16_t _number) {

  display.fillRect(100, 44, 25, 17, 1);
  display.setFont(&FreeSans9pt7b);
  display.setTextSize(1);
  display.setTextColor(0);
  display.setCursor(101, 57);
  display.print(_number);
  // display.display();
}

void Display::parsePair(uint32_t _code, uint32_t _value) {

  switch (_code) {

    case REFRESH_ROTAS:
      manageOledGFX();
      break;
    case MOVED_POT:
      setMovedPot(_value);
      break;
    case POT_VALUE:
      setPotValue(static_cast<int16_t>(_value));
      break;
    case SET_PAGE:
      setPage(_value);
      break;
  }
}
void Display::setMovedPot(byte _value) {

  if (_value < 24) {
    selectedPot = _value;
    lastPotActivity = millis();
    showSelectedPot = true;
  }
}

void Display::setPotValue(int16_t _value) {
  potValues[selectedPot] = _value;
}

void Display::setPage(byte _page) {
  if (_page < PAGE_COUNT) {
    currentPage = _page;
    showSelectedPot = false;
  }
}

void Display::manageOledGFX() {
  display.clearDisplay();
  
  display.setFont(nullptr);
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);

  if (showSelectedPot) {
    if (millis() - lastPotActivity >= 1500) {
      showSelectedPot = false;
    } else {
      char valueText[8];
      snprintf(valueText, sizeof(valueText), "%d", potValues[selectedPot]);

      printCentered(potNames[selectedPot], SCREEN_WIDTH / 2, 16);
      printCentered(valueText, SCREEN_WIDTH / 2, 37);
      display.display();
      return;
    }
  }

  const uint8_t potOffset = currentPage * 8;
  const int16_t slotWidth = SCREEN_WIDTH / 4;
  display.setFont(&Picopixel);
  display.setTextSize(2);
  for (byte i = 0; i < 4; i++) {
    const int16_t centerX = (i * slotWidth) + (slotWidth / 2);
    const byte potIndex = i;
    const std::string& name = potTexts[currentPage][potIndex];
    printCentered(name.c_str(), centerX, 8);

    char valueText[8];
    snprintf(valueText, sizeof(valueText), "%d", potValues[potOffset + potIndex]);
    printCentered(valueText, centerX, 26);

    const std::string& bottomName = potTexts[currentPage][potIndex + 4];
    printCentered(bottomName.c_str(), centerX, 43);

    snprintf(valueText, sizeof(valueText), "%d",
             potValues[potOffset + potIndex + 4]);
    printCentered(valueText, centerX, 61);
  }

  display.display();
}

void Display::enterEditMode() {
  display.setCursor(1, 12);
  display.println(F("ATCK1 DEC1 Mul1 REL1"));

  display.display();
}

void Display::introFLASH() {

  for (int i = 0; i < 4; i++) {
    display.clearDisplay();
    display.display();
    delay(50);
    display.drawBitmap(32, 0, SSS_logo64, 64, 64, 1);
    display.display();
    delay(50);
  }

  display.clearDisplay();

  display.setTextSize(2);               // Normal 1:1 pixel scale
  display.setTextColor(SSD1306_WHITE);  // Draw white text
  display.setCursor(0, 18);
  display.println(F("PREEN 2040"));
  display.display();
  delay(500);  // Pause for 500 ms.


  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(5, 18);
  display.println(F("FIRM 0.5"));
  display.display();
  delay(500);

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setFont();
}


}  // namespace ono_sendai
