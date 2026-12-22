#include "PresetRandomizer.h"

#include <cstdio>
#include <cstdlib>

namespace {

inline uchar randUchar(uchar lo, uchar hi) {
  if (hi <= lo) return lo;
  return static_cast<uchar>(lo + (std::rand() % (hi - lo + 1)));
}

inline char randChar(int lo, int hi) {
  if (hi <= lo) return static_cast<char>(lo);
  return static_cast<char>(lo + (std::rand() % (hi - lo + 1)));
}

inline bool chance(int percent) {
  return (std::rand() % 100) < percent;
}

void randomizeOsc(OscillatorParams& osc, bool chaos) {
  static const uchar harmonicRatios[] = { 4, 8, 12, 16, 24, 32, 48, 64 };

  if (chaos) {
    osc.shape = randUchar(OSC_SHAPE_SIN, OSC_SHAPE_OFF - 1);
    osc.frequencyType = chance(75) ? OSC_FT_KEYBOARD : OSC_FT_FIXE;
    osc.frequencyMul = randUchar(1, 96);
    osc.detune = randChar(-32, 32);
  } else {
    osc.shape = chance(75)
                    ? OSC_SHAPE_SIN
                    : randUchar(OSC_SHAPE_SIN2, OSC_SHAPE_SAW);
    osc.frequencyType = OSC_FT_KEYBOARD;
    osc.frequencyMul =
        harmonicRatios[std::rand() %
                       (sizeof(harmonicRatios) / sizeof(harmonicRatios[0]))];
    osc.detune = randChar(-6, 6);
  }
}

void randomizeEnv(EnvelopeParams& env, bool chaos) {
  env.attack = randUchar(0, chaos ? 120 : 35);
  env.decay = randUchar(20, 220);
  env.sustain = randUchar(chaos ? 30 : 140, 255);
  env.release = randUchar(15, 220);
}

void randomizeLfo(LfoParams& lfo, bool chaos) {
  lfo.shape = randUchar(LFO_SAW, LFO_TYPE_MAX - 1);
  lfo.freq = randUchar(1, chaos ? 180 : 48);
  lfo.bias = chaos ? randChar(-127, 127) : randChar(-24, 24);
  lfo.keybRamp = chaos ? randUchar(0, 255) : randUchar(0, 64);
}

void clearMatrixRow(MatrixRowParams& row) {
  row.source = MATRIX_SOURCE_NONE;
  row.mul = 0;
  row.destination = DESTINATION_NONE;
  row.not_used = 0;
}

void randomizeMatrixRow(MatrixRowParams& row, bool chaos) {
  static const uchar safeSources[] = {
    MATRIX_SOURCE_LFO1, MATRIX_SOURCE_LFO2, MATRIX_SOURCE_LFO3,
    MATRIX_SOURCE_LFO4, MATRIX_SOURCE_MODWHEEL, MATRIX_SOURCE_VELOCITY,
    MATRIX_SOURCE_PITCHBEND
  };
  static const uchar safeDests[] = {
    INDEX_MODULATION1, INDEX_MODULATION2, INDEX_MODULATION3,
    INDEX_MODULATION4, MIX_OSC1, MIX_OSC2, MIX_OSC3, MIX_OSC4,
    LFO1_FREQ, LFO2_FREQ, ALL_OSC_FREQ
  };

  if (chaos) {
    row.source = randUchar(MATRIX_SOURCE_LFO1, MATRIX_SOURCE_MAX - 1);
    row.mul = randChar(-96, 96);
    row.destination = randUchar(OSC1_FREQ, DESTINATION_MAX - 1);
  } else {
    row.source =
        safeSources[std::rand() %
                    (sizeof(safeSources) / sizeof(safeSources[0]))];
    row.mul = randChar(-28, 28);
    if (row.mul == 0) row.mul = 8;
    row.destination =
        safeDests[std::rand() %
                  (sizeof(safeDests) / sizeof(safeDests[0]))];
  }
  row.not_used = 0;
}

}  // namespace

void presetRandomizer(AllSynthParams& params, int mode) {
  const bool chaos = (mode == 1);

  params.engine1.algo = randUchar(ALGO1, ALGO_END - 1);
  params.engine1.velocity = randUchar(0, 16);
  params.engine1.numberOfVoice =
      chaos ? randUchar(1, 8) : randUchar(2, 6);
  params.engine1.glide = randUchar(0, chaos ? 127 : 24);

  params.engine2.modulationIndex1 =
      randUchar(chaos ? 0 : 8, chaos ? 127 : 64);
  params.engine2.modulationIndex2 =
      randUchar(0, chaos ? 127 : 56);
  params.engine2.modulationIndex3 =
      randUchar(0, chaos ? 127 : 48);
  params.engine2.modulationIndex4 =
      randUchar(0, chaos ? 127 : 48);

  params.engine3.mixOsc1 = randUchar(chaos ? 0 : 64, 255);
  params.engine3.mixOsc2 = randUchar(0, 255);
  params.engine3.mixOsc3 = randUchar(0, 255);
  params.engine3.mixOsc4 = randUchar(0, 255);

  params.engine4.cc1 = chaos ? randUchar(0, 127) : 0;
  params.engine4.cc2 = chaos ? randUchar(0, 127) : 0;
  params.engine4.cc3 = chaos ? randUchar(0, 127) : 0;
  params.engine4.cc4 = chaos ? randUchar(0, 127) : 0;

  OscillatorParams* oscs[] = {
    &params.osc1, &params.osc2, &params.osc3,
    &params.osc4, &params.osc5, &params.osc6
  };
  for (int i = 0; i < 6; i++) randomizeOsc(*oscs[i], chaos);

  EnvelopeParams* envs[] = {
    &params.env1, &params.env2, &params.env3,
    &params.env4, &params.env5, &params.env6
  };
  for (int i = 0; i < 6; i++) randomizeEnv(*envs[i], chaos);

  MatrixRowParams* matrixRows[] = {
    &params.matrixRowState1, &params.matrixRowState2,
    &params.matrixRowState3, &params.matrixRowState4,
    &params.matrixRowState5, &params.matrixRowState6,
    &params.matrixRowState7, &params.matrixRowState8,
    &params.matrixRowState9, &params.matrixRowState10,
    &params.matrixRowState11, &params.matrixRowState12
  };
  const int activeRows = chaos ? 12 : randUchar(2, 5);
  for (int i = 0; i < 12; i++) {
    if (i < activeRows) {
      randomizeMatrixRow(*matrixRows[i], chaos);
    } else {
      clearMatrixRow(*matrixRows[i]);
    }
  }

  randomizeLfo(params.lfo1, chaos);
  randomizeLfo(params.lfo2, chaos);
  randomizeLfo(params.lfo3, chaos);
  randomizeEnv(params.lfo4, chaos);

  params.lfo5.bpm = randUchar(40, 180);
  params.lfo5.gate = randUchar(10, 120);
  params.lfo5.unused1 = 0;
  params.lfo5.unused2 = 0;

  params.lfo6.bpm = randUchar(40, 180);
  params.lfo6.gate = randUchar(10, 120);
  params.lfo6.unused1 = 0;
  params.lfo6.unused2 = 0;

  for (int s = 0; s < 16; s++) {
    params.steps5.steps[s] =
        chance(chaos ? 70 : 45) ? randChar(0, 15) : 0;
    params.steps6.steps[s] =
        chance(chaos ? 70 : 45) ? randChar(0, 15) : 0;
  }

  std::snprintf(params.presetName, sizeof(params.presetName),
                "RND %03d", std::rand() % 1000);
}
