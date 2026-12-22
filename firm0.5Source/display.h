// Copyright 2025 JCUreña
// Spherical Sound Society
// SSD1306 driver

#ifndef ONO_SENDAI_DRIVERS_DISPLAY_H_
#define ONO_SENDAI_DRIVERS_DISPLAY_H_

#include <Adafruit_SSD1306.h>
//#include <Adafruit_SH110X.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Fonts/Picopixel.h>
#include <Fonts/FreeSans9pt7b.h>
#include <string>

#define PAGE_COUNT 3

//FreeMono9pt7b

namespace ono_sendai {

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
#define i2c_Address 0x3c

enum displayFIFOCodes {
  MOVED_POT,
  POT_VALUE,
  SET_PAGE,
  REFRESH_ROTAS,
  REFRESH_BARS,
  ENGINE_NUMBER,
  REFRESH_STEP_NUMBER,
  REFRESH_BPM,
  REFRESH_LENGTH,
  REFRESH_MAP,
  REFRESH_COMPLEX,
  REFRESH_COMBI_MODE,
  REFRESH_MAP_SET
};

class Display {
public:
  Display() {}
  ~Display() {}

  void Init();
  void manageOledGFX();
  void setMovedPot(byte _value);
  void refreshStepNumber(uint8_t _number);
  void refreshBPM(uint16_t _number);
  void refreshBars();
  void refreshLenght(uint16_t _number);
  void refreshMap(uint16_t _number);
  void refreshCombiMode(uint16_t _number);
  void refreshMapSet(int16_t _number);
  void introFLASH();
  void parsePair(uint32_t _code, uint32_t _value);
  void enterEditMode();
  void setPage(byte _page);

private:
  uint8_t currentPage = 0;
  uint8_t selectedPot = 0;
  int16_t potValues[24] = { 0 };
  uint32_t lastPotActivity = 0;
  bool showSelectedPot = false;
  const std::string scaleNames[16] = {
    "CHRM", "MIN", "MAJ", "PMIN", "BLMI", "PHRY", "DORI", "HRMI", "MEMI", "PMAJ"
  };
  const std::string potTexts[PAGE_COUNT][8] = {
    // PAGE 1
    {
      "INST",
      "ALGO",
      "IM1",
      "IM2",
      "ATTK",
      "DEC",
      "REL",
      "IM3"
    },
    // PAGE 2
    {
      "MIX1",  // 0
      "MIX2",  // 1
      "MIX3",  // 2
      "MIX4",  // 3
      "LFO1",  // 4
      "LFO2",  // 5
      "LFO3",  // 6
      "IM4"   // 7
    },
    // PAGE 3
    {
      "MUL1",
      "MUL2",
      "MUL3",
      "MUL4",
      "WAV1",
      "WAV2",
      "WAV3",
      "WAV4"
    }
  };

  const char potNames[24][16] = {
    "INSTRUMENT", "ALGORITHM", "DEPH 1", "DEPH 2", "GLOBAL ATK", "GLOBAL DEC", "GLOBAL REL", "DEPH 3",
    "MIX 1", "MIX 2", "MIX 3", "MIX 4", "LFO1 SPEED", "LFO2 SPEED", "LFO3 SPEED", "DEPH 4",
    "MULTIPLR 1", "MULTIPLR 2", "MULTIPLR 3", "MULTIPLR 4",
    "WAVEFORM 1", "WAVEFORM 2", "WAVEFORM 3", "WAVEFORM 4"
  };

  void setPotValue(int16_t _value);
};

}  // namespace ono_sendai

#endif  // ONO_SENDAI_DRIVERS_DISPLAY_H_