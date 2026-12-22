#include "PotMenuController.h"

#include <Arduino.h>

#include "display.h"

namespace {

const int boundaries[PAGE_COUNT][8][2] = {
  {
    { 0, 36 },
    { 0, 8 },
    { 0, 127 },
    { 0, 127 },
    { 0, 255 },
    { 0, 255 },
    { 0, 255 },
    { 0, 255 }
  },
  {
    { 0, 127 },
    { 0, 127 },
    { 0, 127 },
    { 0, 127 },
    { 0, 255 },
    { 0, 255 },
    { 0, 255 },
    { 0, 127 }
  },
  {
    { 0, 127 },
    { 0, 127 },
    { 0, 127 },
    { 0, 127 },
    { 0, 7 },
    { 0, 7 },
    { 0, 7 },
    { 0, 7 }
  }
};

}  // namespace

const PotMenuController::PotBinding PotMenuController::potBindings[16] = {
  { 0, 0, 0 },
  { ROW_ENGINE, ENCODER_ENGINE_ALGO, 1 },
  { ROW_MODULATION, ENCODER_ENGINE_IM1, 1 },
  { ROW_MODULATION, ENCODER_ENGINE_IM2, 1 },
  { ROW_ENV1, ENCODER_ENV_A, 6 },
  { ROW_ENV1, ENCODER_ENV_D, 6 },
  { ROW_ENV1, ENCODER_ENV_R, 6 },
  { ROW_MODULATION, ENCODER_ENGINE_IM3, 1 },
  { ROW_OSC_MIX, ENCODER_ENGINE_MIX1, 1 },
  { ROW_OSC_MIX, ENCODER_ENGINE_MIX2, 1 },
  { ROW_OSC_MIX, ENCODER_ENGINE_MIX3, 1 },
  { ROW_OSC_MIX, ENCODER_ENGINE_MIX4, 1 },
  { ROW_LFO1, ENCODER_LFO_FREQ, 1 },
  { ROW_LFO2, ENCODER_LFO_FREQ, 1 },
  { ROW_LFO3, ENCODER_LFO_FREQ, 1 },
  { ROW_MODULATION, ENCODER_ENGINE_IM4, 1 }
};

const PotMenuController::PotBinding PotMenuController::page2Bindings[8] = {
  { ROW_OSC1, ENCODER_OSC_FREQ, 1 },
  { ROW_OSC2, ENCODER_OSC_FREQ, 1 },
  { ROW_OSC3, ENCODER_OSC_FREQ, 1 },
  { ROW_OSC4, ENCODER_OSC_FREQ, 1 },
  { ROW_OSC1, ENCODER_OSC_SHAP, 1 },
  { ROW_OSC2, ENCODER_OSC_SHAP, 1 },
  { ROW_OSC3, ENCODER_OSC_SHAP, 1 },
  { ROW_OSC4, ENCODER_OSC_SHAP, 1 }
};

PotMenuController::PotMenuController(SynthState& synthState, Synth& synth)
    : synthState(synthState),
      synth(synth),
      lastPreset(-1),
      lastPotBank(-1) {
  for (int potIndex = 0; potIndex < 16; potIndex++) {
    lastPotParams[potIndex] = -1;
    potArmed[potIndex] = false;
    presetAnchorPot[potIndex] = -1;
  }
}

int PotMenuController::clampPotValue(int potIndex, int value,
                                     uint8_t potBank) const {
  if (potIndex < 0 || potIndex >= 16) return value;

  if (potIndex == 0) {
    return constrain(value, 0, synthState.getInternalPresetCount() - 1);
  }

  const int pot = potIndex % 8;
  return constrain(value, boundaries[potBank][pot][0],
                   boundaries[potBank][pot][1]);
}

int PotMenuController::mapPotValue(int potIndex, int rawValue,
                                   uint8_t potBank) const {
  if (potIndex < 0 || potIndex >= 16) return rawValue;

  if (potIndex == 0) {
    const int presetCount = synthState.getInternalPresetCount();
    const int mappedValue = map(rawValue, 0, 4095, 0, presetCount - 1);
    return constrain(mappedValue, 0, presetCount - 1);
  }

  const int pot = potIndex % 8;
  const int mappedValue =
      map(rawValue, 0, 4095, boundaries[potBank][pot][0],
          boundaries[potBank][pot][1]);
  return constrain(mappedValue, boundaries[potBank][pot][0],
                   boundaries[potBank][pot][1]);
}

const PotMenuController::PotBinding& PotMenuController::getBinding(
    int potIndex, uint8_t potBank) const {
  if (potBank == 2 && potIndex >= 8 && potIndex < 16) {
    return page2Bindings[potIndex - 8];
  }
  return potBindings[potIndex];
}

int PotMenuController::getPotValue(int potIndex, uint8_t potBank) const {
  if (potIndex < 1 || potIndex >= 16) return 0;

  const PotBinding& binding = getBinding(potIndex, potBank);
  if (binding.rowCount == 0) return 0;
  if (binding.row == ROW_ENV1 && binding.rowCount == 6 &&
      binding.number < 3) {
    return lastPotParams[potIndex] < 0 ? 0 : lastPotParams[potIndex];
  }

  const int paramIndex = binding.row * NUMBER_OF_ENCODERS + binding.number;
  const ParameterDisplay& param =
      allParameterRows.row[binding.row]->params[binding.number];
  if (param.displayType == DISPLAY_TYPE_SIGNED_CHAR) {
    return reinterpret_cast<const char*>(&synthState.params)[paramIndex];
  }
  return reinterpret_cast<const unsigned char*>(&synthState.params)[paramIndex];
}

void PotMenuController::applyPotParam(int potIndex, int value,
                                      uint8_t potBank,
                                      bool& paramsDirty) {
  const PotBinding& binding = getBinding(potIndex, potBank);
  if (binding.rowCount == 0) return;

  for (int rowOffset = 0; rowOffset < binding.rowCount; rowOffset++) {
    synthState.setNewValue(binding.row + rowOffset, binding.number,
                           value);
  }
  paramsDirty = true;
}

void PotMenuController::resetPickup(const int (&mappedPot)[16],
                                    uint8_t potBank) {
  const int firstPot = potBank == 0 ? 1 : 8;
  const int lastPot = potBank == 0 ? 7 : 15;
  for (int potIndex = firstPot; potIndex <= lastPot; potIndex++) {
    presetAnchorPot[potIndex] =
        clampPotValue(potIndex, mappedPot[potIndex], potBank);
    potArmed[potIndex] = false;
  }
}

void PotMenuController::processPotRange(int firstPot, int lastPot,
                                        bool presetChanged,
                                        const int (&mappedPot)[16],
                                        PotSyncMode syncMode,
                                        uint8_t potBank,
                                        bool& paramsDirty) {
  for (int potIndex = firstPot; potIndex <= lastPot; potIndex++) {
    const int value =
        clampPotValue(potIndex, mappedPot[potIndex], potBank);

    if (syncMode == POT_MODE_OVERWRITE) {
      if (presetChanged || value != lastPotParams[potIndex]) {
        applyPotParam(potIndex, value, potBank, paramsDirty);
        lastPotParams[potIndex] = value;
      }
      continue;
    }

    if (!potArmed[potIndex]) {
      if (presetAnchorPot[potIndex] < 0 ||
          abs(value - presetAnchorPot[potIndex]) > 2) {
        potArmed[potIndex] = true;
      } else {
        continue;
      }
    }

    if (value != lastPotParams[potIndex]) {
      applyPotParam(potIndex, value, potBank, paramsDirty);
      lastPotParams[potIndex] = value;
    }
  }
}

void PotMenuController::update(const int (&mappedPot)[16], uint8_t potBank,
                               PotSyncMode syncMode) {
  bool paramsDirty = false;
  const int presetIndex =
      constrain(mappedPot[0], 0, synthState.getInternalPresetCount() - 1);
  const bool presetChanged = presetIndex != lastPreset;

  const int firstPot = potBank == 0 ? 1 : 8;
  const int lastPot = potBank == 0 ? 7 : 15;
  if (potBank != lastPotBank) {
    for (int potIndex = firstPot; potIndex <= lastPot; potIndex++) {
      lastPotParams[potIndex] = -1;
      potArmed[potIndex] = false;
      presetAnchorPot[potIndex] = -1;
    }
    if (syncMode == POT_MODE_PICKUP) {
      resetPickup(mappedPot, potBank);
    }
    lastPotBank = potBank;
  }

  if (presetChanged) {
    synthState.loadInternalPreset(presetIndex);
    paramsDirty = true;
    lastPreset = presetIndex;

    for (int potIndex = firstPot; potIndex <= lastPot; potIndex++) {
      lastPotParams[potIndex] = -1;
    }

    if (syncMode == POT_MODE_PICKUP) {
      resetPickup(mappedPot, potBank);
    }
  }

  processPotRange(firstPot, lastPot, presetChanged, mappedPot, syncMode,
                  potBank, paramsDirty);

  if (paramsDirty) {
    synth.afterNewParamsLoad();
  }
}
