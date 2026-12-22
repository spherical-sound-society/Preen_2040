#include <Arduino.h>
#include <cstdlib>
#include <JC_Button.h>
#include "display.h"
#include <PWMAudio.h>
#include <Adafruit_TinyUSB.h>
#include <MIDI.h>
#include "src/Synth.h"
#include "src/SynthState.h"
#include "src/PresetRandomizer.h"
#include "PotMenuController.h"
#define SAMPLE_RATE 32768

#define ClockOut_Pin 4
#define ClockIn_Pin 8
#define AButtonPin 19
#define BButtonPin 18
#define userButtonPin 23
#define leftButtonPin 14
#define rightButtonPin 15
#define LED_Pin 25
#define isDebugging true
#define MUX_A_Pin 13
#define MUX_B_Pin 11
#define MUX_C_Pin 12
#define POT_Pin 28
#define LED_A_Pin 16  //we act
//#define LED_A_Pin 23 standard
#define LED_B_Pin 17
#define LED_C_Pin 21
#define LED_D_Pin 20

PWMAudio pwm(0, true);
Adafruit_USBD_MIDI usb_midi;
MIDI_CREATE_INSTANCE(Adafruit_USBD_MIDI, usb_midi, MIDI);
ono_sendai::Display display;
SynthState synthState;
Synth synth;
PotMenuController potMenuController(synthState, synth);

PotSyncMode potSyncMode = POT_MODE_PICKUP; // Cambiable con un botón o serie


uint8_t potBank = 0;
int pot[16] = { 0 };
int lastPot[16] = { 0 };
int mappedPot[16] = { 0 };
int debounceRange = 15;
bool isEditMode = 0;
Button LeftButton(leftButtonPin);
Button RightButton(rightButtonPin);
Button AButton(AButtonPin);
Button BButton(BButtonPin);
Button UserButton(userButtonPin);
void setup() {
  pinMode(MUX_A_Pin, OUTPUT);
  pinMode(MUX_B_Pin, OUTPUT);
  pinMode(MUX_C_Pin, OUTPUT);
  pinMode(leftButtonPin, INPUT_PULLUP);   //mode select
  pinMode(rightButtonPin, INPUT_PULLUP);  //mode select
  pinMode(AButtonPin, INPUT_PULLUP);      //mode select
  pinMode(BButtonPin, INPUT_PULLUP);      //mode select
  pinMode(userButtonPin, INPUT_PULLUP);   //mode select
  pinMode(POT_Pin, INPUT);
  pinMode(LED_A_Pin, OUTPUT);
  pinMode(LED_B_Pin, OUTPUT);
  pinMode(LED_C_Pin, OUTPUT);
  pinMode(LED_D_Pin, OUTPUT);
  pinMode(LED_Pin, OUTPUT);
  pinMode(ClockOut_Pin, OUTPUT);
  pinMode(ClockIn_Pin, INPUT_PULLDOWN);

  LeftButton.begin();
  RightButton.begin();
  AButton.begin();
  BButton.begin();
  UserButton.begin();

  analogReadResolution(12);
  analogWriteResolution(8);
  Serial.begin(115200);
  std::srand(micros());

  pwm.setStereo(1);
  pwm.setBuffers(4, 32);
  pwm.onTransmit(audioOut);

  synth.setSynthState(&synthState);

  if (!TinyUSBDevice.isInitialized()) {
    TinyUSBDevice.begin(0);
  }
  usb_midi.setStringDescriptor("PREEN 2040");
  MIDI.begin(MIDI_CHANNEL_OMNI);
  MIDI.setHandleNoteOn(handleNoteOn);
  MIDI.setHandleNoteOff(handleNoteOff);
  if (TinyUSBDevice.mounted()) {
    TinyUSBDevice.detach();
    delay(10);
    TinyUSBDevice.attach();
  }

  pwm.begin(SAMPLE_RATE);
}

void setup1() {
  // init class
  display.Init();
}
void loop1() {
  int code;
  int value;
  if (rp2040.fifo.available() > 1) {
    code = rp2040.fifo.pop();
    value = rp2040.fifo.pop();
    display.parsePair(code, value);
  }
}

void loop() {

  readPots(potBank);
  buttonsManager();
  updateFadeLed();
  updateDisplay();
  menu();

#ifdef TINYUSB_NEED_POLLING_TASK
  TinyUSBDevice.task();
#endif
  if (TinyUSBDevice.mounted()) {
    MIDI.read();
  }
}
void menu() {
  potMenuController.update(mappedPot, potBank, potSyncMode);
}

void handleNoteOn(byte channel, byte pitch, byte velocity) {
  (void)channel;
  if (velocity == 0) {
    synth.noteOff(pitch);
    return;
  }
  fadeLed(LED_C_Pin);
  synth.noteOn(pitch, velocity);
}

void handleNoteOff(byte channel, byte pitch, byte velocity) {
  (void)channel;
  (void)velocity;
  synth.noteOff(pitch);
}
void updateDisplay() {
  if (!rp2040.fifo.push_nb(ono_sendai::REFRESH_ROTAS)) return;
  rp2040.fifo.push_nb(0);
}

struct LedFadeState {
  byte pin;
  int brightness;
  uint32_t lastUpdate;
};

LedFadeState ledFadeState = { 0, 0, 0 };

void fadeLed(byte ledPin) {
  ledFadeState.pin = ledPin;
  ledFadeState.brightness = 255;
  ledFadeState.lastUpdate = micros();
  analogWrite(ledFadeState.pin, ledFadeState.brightness);
}

void updateFadeLed() {
  uint32_t now = micros();
  if (ledFadeState.pin == 0) return;

  uint32_t elapsed = now - ledFadeState.lastUpdate;
  int steps = elapsed / 1953;
  if (steps == 0) return;

  ledFadeState.lastUpdate += steps * 1953;
  ledFadeState.brightness -= steps;

  if (ledFadeState.brightness <= 0) {
    ledFadeState.brightness = 0;
    analogWrite(ledFadeState.pin, 0);
    ledFadeState.pin = 0;
  } else {
    analogWrite(ledFadeState.pin, ledFadeState.brightness);
  }
}

void changeParam(byte param, int value) {
  //MIDI.sendControlChange(35 + param, value, midiChannel);
  rp2040.fifo.push(ono_sendai::MOVED_POT);
  rp2040.fifo.push(param);
  rp2040.fifo.push(ono_sendai::POT_VALUE);
  rp2040.fifo.push(value);
}
void refreshVisiblePotValues();
void audioOut() {
  static int sampleIndex = 32;
  static int* sampleBlock = nullptr;

  while (pwm.availableForWrite()) {
    if (sampleIndex >= 32) {
      synth.nextSampleBlock();
      sampleBlock = synth.getSampleBlock();
      sampleIndex = 0;
    }

    int16_t monoSample = (int16_t)sampleBlock[sampleIndex++];
    pwm.write(monoSample);  // Left sample
    pwm.write(monoSample);  // Right sample
  }
}
