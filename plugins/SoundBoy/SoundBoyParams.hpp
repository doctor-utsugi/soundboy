#pragma once

#include <cmath>
#include <cstdint>

static constexpr int kWaveSteps = 32;

enum SoundBoyParam : uint32_t {
    kChannel = 0,
    kPulseWidth,
    kPulsate,
    kPlok,
    kSignal,
    kPhase,
    kVShift,
    kShape,
    kShortNoise,
    kInitAmp,
    kFadeOut,
    kNoteLength,
    kVibratoAmount,
    kVibratoSpeed,
    kPitchBendRange,
    kChord1,
    kChord2,
    kOctave,
    kVolume,
    kPhaseResync,
    kPhaseMod,
    kPlaying,
    kPadHeld,
    kParamCount
};

enum ParamKind : uint8_t { kKindFloat, kKindInt, kKindBool, kKindEnum, kKindOutput, kKindHidden };

struct ParamSpec {
    const char* name;
    const char* shortName;
    const char* symbol;
    const char* unit;
    float min, max, def;
    ParamKind kind;
    const char* const* labels;
};

static const char* const kChannelLabels[] = { "Pulse", "Wave", "Noise" };
static const char* const kWidthLabels[]   = { "12.5%", "25%", "50%", "75%" };
static const char* const kSignalLabels[]  = { "Saw", "Square", "Triangle", "Sine" };

static const ParamSpec kParamSpecs[kParamCount] = {
    { "Channel",          "Channel",  "channel",     "",   0.0f,  2.0f,  0.0f,  kKindEnum,  kChannelLabels },
    { "Pulse Width",      "Width",    "pulse_width", "",   0.0f,  3.0f,  2.0f,  kKindEnum,  kWidthLabels },
    { "Pulsate",          "Pulsate",  "pulsate",     "",   0.0f,  1.0f,  0.0f,  kKindBool,  nullptr },
    { "Plok",             "Plok",     "plok",        "",   0.0f,  1.0f,  0.0f,  kKindBool,  nullptr },
    { "Signal",           "Signal",   "signal",      "",   0.0f,  3.0f,  0.0f,  kKindEnum,  kSignalLabels },
    { "Phase",            "Phase",    "phase",       "",   0.0f,  1.0f,  0.0f,  kKindFloat, nullptr },
    { "V Shift",          "V Shift",  "vshift",      "",   0.0f, 15.0f,  0.0f,  kKindInt,   nullptr },
    { "Shape",            "Shape",    "shape",       "",   0.0f,  1.0f,  0.5f,  kKindFloat, nullptr },
    { "Short Noise Mode", "Short",    "short_noise", "",   0.0f,  1.0f,  0.0f,  kKindBool,  nullptr },
    { "Initial Amp",      "Init Amp", "init_amp",    "",   0.0f, 15.0f, 15.0f,  kKindInt,   nullptr },
    { "Fade Out",         "Fade Out", "fade_out",    "",   0.0f,  7.0f,  0.0f,  kKindInt,   nullptr },
    { "Note Length",      "Length",   "note_length", "s",  0.0f,  2.0f,  0.0f,  kKindFloat, nullptr },
    { "Vibrato Amount",   "Vib Amt",  "vib_amount",  "st", 0.0f,  1.0f,  0.0f,  kKindFloat, nullptr },
    { "Vibrato Speed",    "Vib Spd",  "vib_speed",   "Hz", 0.0f, 16.0f,  6.0f,  kKindFloat, nullptr },
    { "Pitch Bend Range", "Bend",     "bend_range",  "st", 1.0f, 12.0f,  2.0f,  kKindInt,   nullptr },
    { "Chord Note 1",     "Chord 1",  "chord1",      "st", 0.0f, 12.0f,  0.0f,  kKindInt,   nullptr },
    { "Chord Note 2",     "Chord 2",  "chord2",      "st", 0.0f, 12.0f,  0.0f,  kKindInt,   nullptr },
    { "Octave",           "Octave",   "octave",      "",  -2.0f,  2.0f,  0.0f,  kKindInt,   nullptr },
    { "Volume",           "Volume",   "volume",      "",   0.0f,  1.0f,  0.7f,  kKindFloat, nullptr },
    { "Phase Resync",     "Resync",   "phase_resync","",   0.0f,  1.0f,  0.0f,  kKindBool,  nullptr },
    { "Phase Modulation", "Phase Mod","phase_mod",   "",   0.0f,  1.0f,  0.0f,  kKindBool,  nullptr },
    { "Playing",          "Playing",  "playing",     "",   0.0f,  1.0f,  0.0f,  kKindOutput, nullptr },
    { "Pad Held",         "Pad",      "pad_held",    "",   0.0f,  1.0f,  0.0f,  kKindHidden, nullptr },
};

struct SoundBoyPreset {
    const char* name;
    float values[kParamCount];
};

// channel, width, pulsate, plok, signal, phase, vshift, shape, short, initamp, fade, length,
// vibamt, vibspd, bend, chord1, chord2, octave, volume, resync, phasemod
static const SoundBoyPreset kPresets[] = {
    { "Synth: Square Lead",  { 0, 2, 0, 0, 0, 0.0f, 0.0f, 0.5f, 0, 15, 0, 0.0f, 0.15f, 6, 2, 0, 0,  0, 0.7f } },
    { "Synth: Thin Lead",    { 0, 0, 0, 0, 0, 0.0f, 0.0f, 0.5f, 0, 13, 0, 0.0f, 0.25f, 5, 2, 0, 0,  0, 0.7f } },
    { "Synth: Pulsating",    { 0, 1, 1, 0, 0, 0.0f, 0.0f, 0.5f, 0, 14, 0, 0.0f, 0.0f,  6, 2, 0, 0,  0, 0.7f } },
    { "Synth: Major Arp",    { 0, 1, 0, 0, 0, 0.0f, 0.0f, 0.5f, 0, 15, 0, 0.0f, 0.0f,  6, 2, 4, 7,  0, 0.7f } },
    { "Synth: Minor Arp",    { 0, 2, 0, 0, 0, 0.0f, 0.0f, 0.5f, 0, 15, 2, 0.0f, 0.0f,  6, 2, 3, 7,  0, 0.7f } },
    { "Synth: Wave Saw",     { 1, 2, 0, 0, 0, 0.0f, 0.0f, 0.5f, 0, 15, 0, 0.0f, 0.1f,  6, 2, 0, 0,  0, 0.7f } },
    { "Synth: Wave Squeeze", { 1, 2, 0, 0, 3, 0.6f, 0.0f, 0.5f, 0, 15, 0, 0.0f, 0.1f,  6, 2, 0, 0,  0, 0.7f } },
    { "Bass: Wave Triangle", { 1, 2, 0, 0, 2, 0.0f, 0.0f, 0.5f, 0, 15, 0, 0.0f, 0.0f,  6, 2, 0, 0, -1, 0.8f } },
    { "Bass: Shifted Saw",   { 1, 2, 0, 0, 0, 0.2f, 6,    0.5f, 0, 15, 0, 0.0f, 0.0f,  6, 2, 0, 0, -1, 0.8f } },
    { "Synth: Wave Resync",  { 1, 2, 0, 0, 0, 0.5f, 0,    0.5f, 0, 15, 0, 0.0f, 0.1f,  6, 2, 0, 0,  0, 0.7f, 1, 0 } },
    { "Synth: Wave Sweep",   { 1, 2, 0, 0, 1, 0.7f, 0,    0.5f, 0, 15, 0, 0.0f, 0.0f,  6, 2, 0, 0,  0, 0.7f, 0, 1 } },
    { "Bass: Pulse Pluck",   { 0, 0, 0, 0, 0, 0.0f, 0.0f, 0.5f, 0, 15, 2, 0.0f, 0.0f,  6, 2, 0, 0, -1, 0.8f } },
    { "Drum: Plok Kick",     { 0, 2, 0, 1, 0, 0.0f, 0.0f, 0.5f, 0, 15, 1, 0.0f, 0.0f,  6, 2, 0, 0, -1, 0.8f } },
    { "Drum: Snare",         { 2, 2, 0, 0, 0, 0.0f, 0.0f, 0.7f, 0, 15, 1, 0.0f, 0.0f,  6, 2, 0, 0,  0, 0.7f } },
    { "Drum: Closed Hat",    { 2, 2, 0, 0, 0, 0.0f, 0.0f, 1.0f, 0, 12, 1, 0.05f, 0.0f, 6, 2, 0, 0,  1, 0.6f } },
    { "Drum: Metal Hit",     { 2, 2, 0, 0, 0, 0.0f, 0.0f, 0.8f, 1, 14, 2, 0.0f, 0.0f,  6, 2, 0, 0,  0, 0.6f } },
    { "SFX: Coin",           { 0, 1, 0, 0, 0, 0.0f, 0.0f, 0.5f, 0, 15, 2, 0.0f, 0.0f,  6, 2, 5, 12, 1, 0.7f } },
    { "SFX: Explosion",      { 2, 2, 0, 0, 0, 0.0f, 0.0f, 0.2f, 0, 15, 4, 0.0f, 0.0f,  6, 2, 0, 0, -2, 0.8f } },
};

static constexpr uint32_t kPresetCount = sizeof(kPresets) / sizeof(kPresets[0]);

// Phase squeezes the cycle into the start of the table; the rest holds the last value, or with
// resync the cycle restarts there. V Shift adds an offset to the 4-bit levels with wrap-around.
static inline void buildWaveTable(int signal, float phase, int vshift, bool resync, float out[kWaveSteps])
{
    const float squeeze = 1.0f - 0.9f * phase;

    for (int i = 0; i < kWaveSteps; ++i)
    {
        float x = (static_cast<float>(i) / kWaveSteps) / squeeze;
        if (resync)
            x -= std::floor(x);
        else if (x > 1.0f)
            x = 1.0f;

        float v;
        switch (signal)
        {
        case 0: v = x; break;
        case 1: v = x < 0.5f ? 1.0f : 0.0f; break;
        case 2: v = x < 0.5f ? x * 2.0f : 2.0f - x * 2.0f; break;
        default: v = 0.5f + 0.5f * std::sin(6.2831853f * x); break;
        }

        int level = static_cast<int>(v * 15.0f + 0.5f);
        level = (level + vshift) % 16;
        out[i] = static_cast<float>(level);
    }
}
