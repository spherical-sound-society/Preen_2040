void buttonsManager() {
  LeftButton.read();
  AButton.read();
  RightButton.read();
  BButton.read();
  UserButton.read();

  static bool BButtonLongPressActionTaken = false;
  static bool RightButtonLongPressActionTaken = false;
  //FUNCTION + OTHER BUTTON
  if (UserButton.isReleased()) {
    //FUNCTION BUTTON PRESSED

    if (BButton.wasReleased()) {
    }
    if (RightButton.wasReleased()) {
      presetRandomizer(synthState.params, 1);
      synthState.fullState.presetModified = true;
      synth.afterNewParamsLoad();
      refreshVisiblePotValues();
      fadeLed(LED_C_Pin);
    }
    if (AButton.wasReleased()) {
      
    }
    if (LeftButton.wasReleased()) {
    }
  }
  //REGULAR BUTTON PRESSES

  if (AButton.wasReleased()) {
    potBank = 1;
    digitalWrite(LED_A_Pin, potBank);
    rp2040.fifo.push(ono_sendai::SET_PAGE);
    rp2040.fifo.push(potBank);
  }
  if (LeftButton.wasReleased()) {
    potBank = 0;
    digitalWrite(LED_A_Pin, potBank);
    rp2040.fifo.push(ono_sendai::SET_PAGE);
    rp2040.fifo.push(potBank);
  }

  if (RightButton.pressedFor(400)) {
    if (!RightButtonLongPressActionTaken) {
    }
  }
  if (RightButton.wasPressed()) {
    presetRandomizer(synthState.params);
    synthState.fullState.presetModified = true;
    synth.afterNewParamsLoad();
    refreshVisiblePotValues();
    fadeLed(LED_C_Pin);
    synth.noteOn(60, 127);
  }
  if (RightButton.wasReleased()) {
    synth.noteOff(60);
    if (RightButtonLongPressActionTaken) {
      RightButtonLongPressActionTaken = false;
    } else {
    }
  }

  if (BButton.pressedFor(300)) {
    if (!BButtonLongPressActionTaken) {
    }
  }
  if (BButton.wasReleased()) {
    if (BButtonLongPressActionTaken) {
      BButtonLongPressActionTaken = false;
    } else {
      potBank = 2;
      digitalWrite(LED_A_Pin, potBank);
      refreshVisiblePotValues();
    }
  }
}

void refreshVisiblePotValues() {
  const int firstPot = potBank == 0 ? 0 : 8;
  const int lastPot = potBank == 0 ? 7 : 15;

  const int displayOffset = potBank == 2 ? 16 : firstPot;
  for (int potIndex = firstPot; potIndex <= lastPot; potIndex++) {
    const int displayPot = displayOffset + potIndex - firstPot;
    const int value =
      potIndex == 0 ? mappedPot[potIndex]
                    : potMenuController.getPotValue(potIndex, potBank);
    changeParam(displayPot, value);
  }

  rp2040.fifo.push(ono_sendai::SET_PAGE);
  rp2040.fifo.push(potBank);
}

#define NUM_SAMPLES 16  // Number of readings to average.

void readPots(byte bank) {
  static byte bankState = 0;
  static uint16_t lastMappedPot[2][8] = { { 0 } };  // Buffer for mapped values.
  static uint16_t lastRawPot[2][8] = { { 0 } };     // Buffer for raw values.

  const byte physicalBank = bank == 2 ? 1 : bank;

  if (physicalBank != bankState) {
    // 1. Save the current state before switching.
    for (int k = 0; k < 8; k++) {
      lastMappedPot[bankState][k] = mappedPot[bankState * 8 + k];
      lastRawPot[bankState][k] = pot[bankState * 8 + k];  // Save the raw value.
    }

    // 2. Load the new bank (both values).
    for (int k = 0; k < 8; k++) {
      mappedPot[physicalBank * 8 + k] = lastMappedPot[physicalBank][k];
      pot[physicalBank * 8 + k] = lastRawPot[physicalBank][k];
      lastPot[physicalBank * 8 + k] = pot[physicalBank * 8 + k];
    }

    bankState = physicalBank;

    // 3. Reset movement detection.
    for (int j = 0; j < 8; j++) {
      int potIndex = physicalBank * 8 + j;
      pot[potIndex] = analogReadMuxAvg(j);  // Read the current physical value.
      lastPot[potIndex] = pot[potIndex];    // Forzar igualdad
    }
    return;  // Skip the first reading after switching banks.
  }

  // Normal reading (only when the bank has not changed).
  for (int j = 0; j < 8; j++) {
    int potIndex = physicalBank * 8 + j;

    lastPot[potIndex] = pot[potIndex];
    pot[potIndex] = softDebounce(analogReadMuxAvg(j), pot[potIndex]);

    if (pot[potIndex] != lastPot[potIndex]) {
      mappedPot[potIndex] =
        potMenuController.mapPotValue(potIndex, pot[potIndex], bank);
      // Update the buffers.
      lastMappedPot[physicalBank][j] = mappedPot[potIndex];
      lastRawPot[physicalBank][j] = pot[potIndex];

      Serial.print("B");
      Serial.print(bank);
      Serial.print(" Pot");
      Serial.print(j);
      Serial.print(": ");
      Serial.println(mappedPot[potIndex]);
      const int displayPot =
        bank == 2 ? 16 + j : j + physicalBank * 8;
      changeParam(displayPot, mappedPot[potIndex]);
    }
  }
}

// works perfect, dont modify
int analogReadMuxAvg(byte chan) {
  digitalWrite(MUX_A_Pin, bitRead(chan, 0));
  digitalWrite(MUX_B_Pin, bitRead(chan, 1));
  digitalWrite(MUX_C_Pin, bitRead(chan, 2));

  int sum = 0;
  for (byte j = 0; j < NUM_SAMPLES; j++) {
    sum += analogRead(POT_Pin);
  }
  return sum / NUM_SAMPLES;  // Return the average.
}

// works perfect, dont modify
int softDebounce(int readCV, int oldRead) {
  return (abs(readCV - oldRead) > debounceRange) ? readCV : oldRead;
}