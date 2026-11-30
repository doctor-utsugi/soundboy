#include "DistrhoPlugin.hpp"
#include "SoundBoyParams.hpp"

#include <cmath>
#include <cstring>

START_NAMESPACE_DISTRHO

static constexpr double kEnvTickHz   = 64.0;
static constexpr double kArpTickHz   = 60.0;
static constexpr double kPulsateHz   = 16.0;
static constexpr double kPhaseModHz  = 1.5;
static constexpr double kPadRetriggerSeconds = 0.1;
static constexpr double kPlokSeconds = 0.035;
static constexpr float  kPlokSemis   = 24.0f;
static constexpr int    kMaxHeld     = 16;

class SoundBoyPlugin : public Plugin
{
public:
    SoundBoyPlugin()
        : Plugin(kParamCount, kPresetCount, 0)
    {
        for (uint32_t i = 0; i < kParamCount; ++i)
            fParams[i] = kParamSpecs[i].def;
        rebuildWaveTable(fParams[kPhase]);
        sampleRateChanged(getSampleRate());
    }

protected:
    const char* getLabel() const override { return "SoundBoy"; }
    const char* getDescription() const override { return "Game Boy style chiptune synth with pulse, wave and noise modes."; }
    const char* getMaker() const override { return "doctor-utsugi"; }
    const char* getHomePage() const override { return "https://github.com/doctor-utsugi/soundboy"; }
    const char* getLicense() const override { return "MIT"; }
    uint32_t getVersion() const override { return d_version(0, 4, 0); }

    void initParameter(uint32_t index, Parameter& parameter) override
    {
        const ParamSpec& spec = kParamSpecs[index];
        switch (spec.kind)
        {
        case kKindOutput: parameter.hints = kParameterIsOutput; break;
        case kKindHidden: parameter.hints = kParameterIsHidden | kParameterIsBoolean | kParameterIsInteger; break;
        default:          parameter.hints = kParameterIsAutomatable; break;
        }
        parameter.name = spec.name;
        parameter.shortName = spec.shortName;
        parameter.symbol = spec.symbol;
        parameter.unit = spec.unit;
        parameter.ranges.min = spec.min;
        parameter.ranges.max = spec.max;
        parameter.ranges.def = spec.def;

        switch (spec.kind)
        {
        case kKindBool:
            parameter.hints |= kParameterIsBoolean | kParameterIsInteger;
            break;
        case kKindInt:
            parameter.hints |= kParameterIsInteger;
            break;
        case kKindEnum: {
            parameter.hints |= kParameterIsInteger;
            const uint8_t count = static_cast<uint8_t>(spec.max - spec.min + 1);
            ParameterEnumerationValue* values = new ParameterEnumerationValue[count];
            for (uint8_t i = 0; i < count; ++i)
            {
                values[i].label = spec.labels[i];
                values[i].value = spec.min + i;
            }
            parameter.enumValues.count = count;
            parameter.enumValues.restrictedMode = true;
            parameter.enumValues.values = values;
            break;
        }
        default:
            break;
        }
    }

    void initProgramName(uint32_t index, String& programName) override
    {
        programName = kPresets[index].name;
    }

    void loadProgram(uint32_t index) override
    {
        if (index >= kPresetCount)
            return;
        for (uint32_t i = 0; i < kParamCount; ++i)
            fParams[i] = kPresets[index].values[i];
        rebuildWaveTable(fParams[kPhase]);
    }

    float getParameterValue(uint32_t index) const override
    {
        return fParams[index];
    }

    void setParameterValue(uint32_t index, float value) override
    {
        if (index == kPlaying)
            return;
        fParams[index] = value;
        if (index == kSignal || index == kPhase || index == kVShift || index == kPhaseResync || index == kPhaseMod)
            rebuildWaveTable(fParams[kPhase]);
    }

    void sampleRateChanged(double newSampleRate) override
    {
        fSampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
        fDcCoeff = static_cast<float>(1.0 - (2.0 * M_PI * 20.0 / fSampleRate));
    }

    void activate() override
    {
        fHeldCount = 0;
        fGate = false;
        fLevel = 0;
        fDcIn = fDcOut = 0.0f;
        fBend = 0.0f;
    }

    void run(const float**, float** outputs, uint32_t frames,
             const MidiEvent* midiEvents, uint32_t midiEventCount) override
    {
        float* const outL = outputs[0];
        float* const outR = outputs[1];
        uint32_t eventIndex = 0;
        const uint32_t padPeriod = static_cast<uint32_t>(fSampleRate * kPadRetriggerSeconds);

        for (uint32_t frame = 0; frame < frames; ++frame)
        {
            while (eventIndex < midiEventCount && midiEvents[eventIndex].frame <= frame)
                handleMidi(midiEvents[eventIndex++]);

            updatePad(padPeriod);

            const float sample = renderSample();
            outL[frame] = sample;
            outR[frame] = sample;
        }

        while (eventIndex < midiEventCount)
            handleMidi(midiEvents[eventIndex++]);

        fParams[kPlaying] = (fGate && fLevel > 0) ? 1.0f : 0.0f;
    }

private:
    void handleMidi(const MidiEvent& ev)
    {
        if (ev.size < 2 || ev.size > MidiEvent::kDataSize)
            return;

        const uint8_t status = ev.data[0] & 0xF0;
        const uint8_t data1 = ev.data[1];
        const uint8_t data2 = ev.size > 2 ? ev.data[2] : 0;

        switch (status)
        {
        case 0x90:
            if (data2 > 0)
                noteOn(data1);
            else
                noteOff(data1);
            break;
        case 0x80:
            noteOff(data1);
            break;
        case 0xE0:
            fBend = static_cast<float>((data2 << 7) | data1) / 8192.0f - 1.0f;
            break;
        case 0xB0:
            if (data1 == 120 || data1 == 123)
            {
                fHeldCount = 0;
                fGate = false;
                fLevel = 0;
            }
            break;
        default:
            break;
        }
    }

    void updatePad(uint32_t period)
    {
        const bool held = fParams[kPadHeld] > 0.5f;
        if (held)
        {
            if (!fPadHeld || ++fPadCounter >= period)
            {
                fPadCounter = 0;
                startNote(fHeldCount > 0 ? fHeld[fHeldCount - 1] : fNote);
            }
        }
        else if (fPadHeld && fHeldCount == 0)
        {
            fGate = false;
        }
        fPadHeld = held;
    }

    void noteOn(uint8_t note)
    {
        removeHeld(note);
        if (fHeldCount < kMaxHeld)
            fHeld[fHeldCount++] = note;
        startNote(note);
    }

    void noteOff(uint8_t note)
    {
        const bool wasCurrent = fHeldCount > 0 && fHeld[fHeldCount - 1] == note;
        removeHeld(note);
        if (!wasCurrent)
            return;
        if (fHeldCount > 0)
            startNote(fHeld[fHeldCount - 1]);
        else
            fGate = false;
    }

    void removeHeld(uint8_t note)
    {
        int out = 0;
        for (int i = 0; i < fHeldCount; ++i)
            if (fHeld[i] != note)
                fHeld[out++] = fHeld[i];
        fHeldCount = out;
    }

    void startNote(uint8_t note)
    {
        fNote = note;
        fGate = true;
        fLevel = static_cast<int>(fParams[kInitAmp]);
        fNoteTime = 0.0;
        fEnvClock = fArpClock = fPulsateClock = 0.0;
        fEnvCounter = 0;
        fArpStep = 0;
        fPulsateStep = 0;
        fVibPhase = 0.0;
        fModPhase = 0.0;
        fLfsr = 0x7FFF;
        if (fParams[kPhaseMod] > 0.5f)
            rebuildWaveTable(0.0f);
    }

    float renderSample()
    {
        if (!fGate || fLevel <= 0)
            return dcBlock(0.0f);

        const double dt = 1.0 / fSampleRate;
        advanceTimers(dt);
        if (!fGate)
            return dcBlock(0.0f);

        const int channel = static_cast<int>(fParams[kChannel]);
        const double freq = currentFrequency(channel);

        float osc = 0.0f;
        switch (channel)
        {
        case 0: osc = renderPulse(freq, dt); break;
        case 1: osc = renderWave(freq, dt); break;
        default: osc = renderNoise(freq, dt); break;
        }

        const float amp = (static_cast<float>(fLevel) / 15.0f) * fParams[kVolume] * 0.5f;
        return dcBlock(osc * amp);
    }

    void advanceTimers(double dt)
    {
        fNoteTime += dt;

        const float length = fParams[kNoteLength];
        if (length > 0.0f && fNoteTime >= length)
        {
            fGate = false;
            return;
        }

        const int fade = static_cast<int>(fParams[kFadeOut]);
        fEnvClock += dt * kEnvTickHz;
        while (fEnvClock >= 1.0)
        {
            fEnvClock -= 1.0;
            if (fade > 0 && ++fEnvCounter >= fade)
            {
                fEnvCounter = 0;
                if (fLevel > 0)
                    --fLevel;
            }
            if (fParams[kPhaseMod] > 0.5f && static_cast<int>(fParams[kChannel]) == 1)
            {
                fModPhase += kPhaseModHz / kEnvTickHz;
                fModPhase -= std::floor(fModPhase);
                const float sweep = 0.5f - 0.5f * static_cast<float>(std::cos(2.0 * M_PI * fModPhase));
                rebuildWaveTable(fParams[kPhase] * sweep);
            }
        }

        fArpClock += dt * kArpTickHz;
        while (fArpClock >= 1.0)
        {
            fArpClock -= 1.0;
            ++fArpStep;
        }

        fPulsateClock += dt * kPulsateHz;
        while (fPulsateClock >= 1.0)
        {
            fPulsateClock -= 1.0;
            ++fPulsateStep;
        }

        fVibPhase += dt * fParams[kVibratoSpeed];
        if (fVibPhase >= 1.0)
            fVibPhase -= std::floor(fVibPhase);
    }

    double currentFrequency(int channel) const
    {
        double semis = fNote + 12.0 * fParams[kOctave] + arpOffset();
        semis += fBend * fParams[kPitchBendRange];
        semis += fParams[kVibratoAmount] * std::sin(2.0 * M_PI * fVibPhase);

        if (channel == 0 && fParams[kPlok] > 0.5f && fNoteTime < kPlokSeconds * 4.0)
            semis += kPlokSemis * std::exp(-fNoteTime / kPlokSeconds);

        return 440.0 * std::pow(2.0, (semis - 69.0) / 12.0);
    }

    int arpOffset() const
    {
        const int c1 = static_cast<int>(fParams[kChord1]);
        const int c2 = static_cast<int>(fParams[kChord2]);
        if (c1 == 0 && c2 == 0)
            return 0;
        const int steps[3] = { 0, c1, c2 };
        const int count = c2 != 0 ? 3 : 2;
        return steps[fArpStep % count];
    }

    float renderPulse(double freq, double dt)
    {
        static const float kDuty[4] = { 0.125f, 0.25f, 0.5f, 0.75f };
        int widthIndex = static_cast<int>(fParams[kPulseWidth]);
        if (fParams[kPulsate] > 0.5f)
            widthIndex = (widthIndex + fPulsateStep) % 4;

        fPhase += freq * dt;
        fPhase -= std::floor(fPhase);
        return fPhase < kDuty[widthIndex] ? 1.0f : -1.0f;
    }

    float renderWave(double freq, double dt)
    {
        fPhase += freq * dt;
        fPhase -= std::floor(fPhase);
        const int step = static_cast<int>(fPhase * kWaveSteps) % kWaveSteps;
        return fWaveTable[step] / 7.5f - 1.0f;
    }

    float renderNoise(double freq, double dt)
    {
        const double clock = freq * 127.0 * std::pow(2.0, (fParams[kShape] - 0.5) * 6.0);
        const bool shortMode = fParams[kShortNoise] > 0.5f;

        fNoiseClock += clock * dt;
        int steps = 0;
        while (fNoiseClock >= 1.0 && steps < 256)
        {
            fNoiseClock -= 1.0;
            ++steps;
            const uint16_t bit = (fLfsr ^ (fLfsr >> 1)) & 1;
            fLfsr = static_cast<uint16_t>((fLfsr >> 1) | (bit << 14));
            if (shortMode)
                fLfsr = static_cast<uint16_t>((fLfsr & ~(1u << 6)) | (bit << 6));
        }
        if (fNoiseClock >= 1.0)
            fNoiseClock -= std::floor(fNoiseClock);

        return (fLfsr & 1) ? -1.0f : 1.0f;
    }

    void rebuildWaveTable(float phase)
    {
        buildWaveTable(static_cast<int>(fParams[kSignal]), phase, static_cast<int>(fParams[kVShift]),
                       fParams[kPhaseResync] > 0.5f, fWaveTable);
    }

    float dcBlock(float in)
    {
        const float out = in - fDcIn + fDcCoeff * fDcOut;
        fDcIn = in;
        fDcOut = out;
        return out;
    }

    float fParams[kParamCount];
    float fWaveTable[kWaveSteps];

    double fSampleRate = 44100.0;
    float fDcCoeff = 0.997f;
    float fDcIn = 0.0f;
    float fDcOut = 0.0f;

    uint8_t fHeld[kMaxHeld];
    int fHeldCount = 0;
    uint8_t fNote = 60;
    bool fGate = false;
    int fLevel = 0;
    float fBend = 0.0f;

    double fNoteTime = 0.0;
    double fEnvClock = 0.0;
    double fArpClock = 0.0;
    double fPulsateClock = 0.0;
    double fVibPhase = 0.0;
    double fPhase = 0.0;
    double fNoiseClock = 0.0;
    double fModPhase = 0.0;
    int fEnvCounter = 0;
    int fArpStep = 0;
    int fPulsateStep = 0;
    uint16_t fLfsr = 0x7FFF;
    bool fPadHeld = false;
    uint32_t fPadCounter = 0;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SoundBoyPlugin)
};

Plugin* createPlugin()
{
    return new SoundBoyPlugin();
}

END_NAMESPACE_DISTRHO
