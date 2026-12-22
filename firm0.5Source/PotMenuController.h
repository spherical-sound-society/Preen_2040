#ifndef POT_MENU_CONTROLLER_H_
#define POT_MENU_CONTROLLER_H_

#include <stdint.h>

#include "src/Synth.h"
#include "src/SynthState.h"

enum PotSyncMode : uint8_t {
  POT_MODE_OVERWRITE = 0,
  POT_MODE_PICKUP = 1
};

class PotMenuController {
public:
  PotMenuController(SynthState& synthState, Synth& synth);

  void update(const int (&mappedPot)[16], uint8_t potBank,
              PotSyncMode syncMode);
  void resetPickup(const int (&mappedPot)[16], uint8_t potBank);
  int mapPotValue(int potIndex, int rawValue, uint8_t potBank) const;
  int getPotValue(int potIndex, uint8_t potBank) const;

private:
  struct PotBinding {
    int row;
    int number;
    int rowCount;
  };

  static const PotBinding potBindings[16];
  static const PotBinding page2Bindings[8];

  SynthState& synthState;
  Synth& synth;
  int lastPreset;
  int lastPotBank;
  int lastPotParams[16];
  bool potArmed[16];
  int presetAnchorPot[16];

  int clampPotValue(int potIndex, int value, uint8_t potBank) const;
  const PotBinding& getBinding(int potIndex, uint8_t potBank) const;
  void applyPotParam(int potIndex, int value, uint8_t potBank,
                     bool& paramsDirty);
  void processPotRange(int firstPot, int lastPot, bool presetChanged,
                       const int (&mappedPot)[16], PotSyncMode syncMode,
                       uint8_t potBank, bool& paramsDirty);
};

#endif  // POT_MENU_CONTROLLER_H_
