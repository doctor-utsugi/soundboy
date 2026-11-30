#include "DistrhoUI.hpp"
#include "SoundBoyParams.hpp"

#include <cstdio>

START_NAMESPACE_DISTRHO

namespace {

enum ControlType { kKnob, kSegment, kToggle };

enum ChannelMask : uint8_t {
    kMaskPulse = 1 << 0,
    kMaskWave  = 1 << 1,
    kMaskNoise = 1 << 2,
    kMaskAll   = kMaskPulse | kMaskWave | kMaskNoise,
};

struct Control {
    uint32_t param;
    ControlType type;
    float x, y, w, h;
    uint8_t mask;
};

constexpr float kKnobRadius = 20.0f;
constexpr float kKnobBox = 56.0f;

#define KNOB(param, cx, cy, mask) { param, kKnob, (cx) - kKnobBox / 2, (cy) - kKnobBox / 2, kKnobBox, kKnobBox + 22, mask }

const Control kControls[] = {
    { kChannel,    kSegment, 430, 12, 314, 28, kMaskAll },

    { kPulseWidth, kSegment, 32, 222, 324, 28, kMaskPulse },
    { kPulsate,    kToggle,  32, 268, 156, 30, kMaskPulse },
    { kPlok,       kToggle, 200, 268, 156, 30, kMaskPulse },

    { kSignal,     kSegment, 32, 222, 324, 28, kMaskWave },
    KNOB(kPhase,  110, 300, kMaskWave),
    KNOB(kVShift, 278, 300, kMaskWave),

    KNOB(kShape,  110, 300, kMaskNoise),
    { kShortNoise, kToggle, 200, 285, 156, 30, kMaskNoise },

    KNOB(kInitAmp,     420, 128, kMaskAll),
    KNOB(kFadeOut,     480, 128, kMaskAll),
    KNOB(kNoteLength,  540, 128, kMaskAll),
    KNOB(kVolume,      714, 128, kMaskAll),

    KNOB(kOctave,       420, 288, kMaskAll),
    KNOB(kPitchBendRange, 479, 288, kMaskAll),
    KNOB(kVibratoAmount,  538, 288, kMaskAll),
    KNOB(kVibratoSpeed,   597, 288, kMaskAll),
    KNOB(kChord1,         656, 288, kMaskAll),
    KNOB(kChord2,         715, 288, kMaskAll),
};

#undef KNOB

constexpr int kControlCount = sizeof(kControls) / sizeof(kControls[0]);

const Color kBg       (24, 28, 33);
const Color kPanel    (36, 42, 49);
const Color kPanelEdge(54, 62, 72);
const Color kAccent   (155, 212, 106);
const Color kText     (228, 230, 232);
const Color kDim      (138, 148, 158);
const Color kScreenBg (15, 56, 15);
const Color kScreenFg (155, 188, 15);

}

class SoundBoyUI : public UI
{
public:
    SoundBoyUI()
        : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT)
    {
        for (uint32_t i = 0; i < kParamCount; ++i)
            fValues[i] = kParamSpecs[i].def;

        loadSharedResources();

        const double scale = getScaleFactor();
        if (d_isNotEqual(scale, 1.0))
        {
            setGeometryConstraints(DISTRHO_UI_DEFAULT_WIDTH * scale, DISTRHO_UI_DEFAULT_HEIGHT * scale, true);
            setSize(DISTRHO_UI_DEFAULT_WIDTH * scale, DISTRHO_UI_DEFAULT_HEIGHT * scale);
        }
    }

protected:
    void parameterChanged(uint32_t index, float value) override
    {
        if (index >= kParamCount || d_isEqual(fValues[index], value))
            return;
        fValues[index] = value;
        repaint();
    }

    void programLoaded(uint32_t index) override
    {
        if (index >= kPresetCount)
            return;
        for (uint32_t i = 0; i < kParamCount; ++i)
            fValues[i] = kPresets[index].values[i];
        repaint();
    }

    void onNanoDisplay() override
    {
        const float scale = static_cast<float>(getScaleFactor());
        if (scale != 1.0f)
            this->scale(scale, scale);

        fontFace(NANOVG_DEJAVU_SANS_TTF);

        beginPath();
        rect(0, 0, DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT);
        fillColor(kBg);
        fill();

        drawHeader();
        drawPanel(16, 56, 356, 330, channelTitle());
        drawPanel(388, 56, 356, 150, "AMP");
        drawPanel(388, 216, 356, 170, "PITCH");
        drawScreen(32, 92, 324, 116);

        const uint8_t mask = currentMask();
        for (int i = 0; i < kControlCount; ++i)
        {
            const Control& c = kControls[i];
            if ((c.mask & mask) == 0)
                continue;
            switch (c.type)
            {
            case kKnob:    drawKnob(c); break;
            case kSegment: drawSegment(c); break;
            case kToggle:  drawToggle(c); break;
            }
        }
    }

    bool onMouse(const MouseEvent& ev) override
    {
        if (ev.button != 1)
            return false;

        const float scale = static_cast<float>(getScaleFactor());
        const float mx = static_cast<float>(ev.pos.getX()) / scale;
        const float my = static_cast<float>(ev.pos.getY()) / scale;

        if (!ev.press)
        {
            if (fDragParam >= 0)
            {
                editParameter(static_cast<uint32_t>(fDragParam), false);
                fDragParam = -1;
            }
            return false;
        }

        const Control* c = hitTest(mx, my);
        if (c == nullptr)
            return false;

        const ParamSpec& spec = kParamSpecs[c->param];
        switch (c->type)
        {
        case kKnob:
            if (ev.mod & kModifierControl)
            {
                commit(c->param, spec.def);
                return true;
            }
            fDragParam = static_cast<int>(c->param);
            fDragStartY = my;
            fDragStartNorm = normalized(c->param);
            editParameter(c->param, true);
            return true;

        case kSegment: {
            const int count = static_cast<int>(spec.max - spec.min + 1);
            int index = static_cast<int>((mx - c->x) / (c->w / count));
            index = index < 0 ? 0 : (index >= count ? count - 1 : index);
            commit(c->param, spec.min + index);
            return true;
        }

        case kToggle:
            commit(c->param, fValues[c->param] > 0.5f ? 0.0f : 1.0f);
            return true;
        }
        return false;
    }

    bool onMotion(const MotionEvent& ev) override
    {
        if (fDragParam < 0)
            return false;

        const float scale = static_cast<float>(getScaleFactor());
        const float my = static_cast<float>(ev.pos.getY()) / scale;
        const float sensitivity = (ev.mod & kModifierShift) ? 800.0f : 160.0f;

        float norm = fDragStartNorm + (fDragStartY - my) / sensitivity;
        norm = norm < 0.0f ? 0.0f : (norm > 1.0f ? 1.0f : norm);

        const uint32_t param = static_cast<uint32_t>(fDragParam);
        const ParamSpec& spec = kParamSpecs[param];
        setValue(param, spec.min + norm * (spec.max - spec.min));
        return true;
    }

    bool onScroll(const ScrollEvent& ev) override
    {
        const float scale = static_cast<float>(getScaleFactor());
        const Control* c = hitTest(static_cast<float>(ev.pos.getX()) / scale,
                                   static_cast<float>(ev.pos.getY()) / scale);
        if (c == nullptr || c->type != kKnob)
            return false;

        const ParamSpec& spec = kParamSpecs[c->param];
        const float dir = ev.delta.getY() > 0.0 ? 1.0f : -1.0f;
        const float step = spec.kind == kKindFloat ? (spec.max - spec.min) / 50.0f : 1.0f;
        commit(c->param, fValues[c->param] + dir * step);
        return true;
    }

private:
    uint8_t currentMask() const
    {
        switch (static_cast<int>(fValues[kChannel]))
        {
        case 1: return kMaskWave;
        case 2: return kMaskNoise;
        default: return kMaskPulse;
        }
    }

    const char* channelTitle() const
    {
        switch (static_cast<int>(fValues[kChannel]))
        {
        case 1: return "WAVE";
        case 2: return "NOISE";
        default: return "PULSE";
        }
    }

    const Control* hitTest(float x, float y) const
    {
        const uint8_t mask = currentMask();
        for (int i = 0; i < kControlCount; ++i)
        {
            const Control& c = kControls[i];
            if ((c.mask & mask) == 0)
                continue;
            if (x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h)
                return &c;
        }
        return nullptr;
    }

    float normalized(uint32_t param) const
    {
        const ParamSpec& spec = kParamSpecs[param];
        return (fValues[param] - spec.min) / (spec.max - spec.min);
    }

    void setValue(uint32_t param, float value)
    {
        const ParamSpec& spec = kParamSpecs[param];
        if (spec.kind != kKindFloat)
            value = std::round(value);
        value = value < spec.min ? spec.min : (value > spec.max ? spec.max : value);
        if (d_isEqual(fValues[param], value))
            return;
        fValues[param] = value;
        setParameterValue(param, value);
        repaint();
    }

    void commit(uint32_t param, float value)
    {
        editParameter(param, true);
        setValue(param, value);
        editParameter(param, false);
    }

    void drawHeader()
    {
        fontSize(26.0f);
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
        fillColor(kAccent);
        text(20, 27, "SOUNDBOY", nullptr);

        fontSize(11.0f);
        fillColor(kDim);
        text(150, 30, "chiptune synth", nullptr);
    }

    void drawPanel(float x, float y, float w, float h, const char* title)
    {
        beginPath();
        roundedRect(x, y, w, h, 6);
        fillColor(kPanel);
        fill();
        strokeColor(kPanelEdge);
        strokeWidth(1.0f);
        stroke();

        fontSize(12.0f);
        textAlign(ALIGN_LEFT | ALIGN_TOP);
        fillColor(kDim);
        text(x + 14, y + 10, title, nullptr);
    }

    void drawScreen(float x, float y, float w, float h)
    {
        beginPath();
        roundedRect(x, y, w, h, 4);
        fillColor(kScreenBg);
        fill();

        const float pad = 10.0f;
        const float left = x + pad;
        const float top = y + pad;
        const float width = w - pad * 2;
        const float height = h - pad * 2;

        beginPath();
        switch (static_cast<int>(fValues[kChannel]))
        {
        case 1: {
            float table[kWaveSteps];
            buildWaveTable(static_cast<int>(fValues[kSignal]), fValues[kPhase], fValues[kVShift], table);
            const float stepW = width / (kWaveSteps * 2);
            for (int i = 0; i < kWaveSteps * 2; ++i)
            {
                const float level = table[i % kWaveSteps];
                const float py = top + height - (level / 15.0f) * height;
                if (i == 0)
                    moveTo(left, py);
                else
                    lineTo(left + i * stepW, py);
                lineTo(left + (i + 1) * stepW, py);
            }
            break;
        }
        case 2: {
            const bool shortMode = fValues[kShortNoise] > 0.5f;
            const int stepsPerPixelBlock = 2 + static_cast<int>((1.0f - fValues[kShape]) * 10.0f);
            uint16_t lfsr = 0x7FFF;
            const int blocks = static_cast<int>(width) / stepsPerPixelBlock;
            for (int i = 0; i < blocks; ++i)
            {
                const uint16_t bit = (lfsr ^ (lfsr >> 1)) & 1;
                lfsr = static_cast<uint16_t>((lfsr >> 1) | (bit << 14));
                if (shortMode)
                    lfsr = static_cast<uint16_t>((lfsr & ~(1u << 6)) | (bit << 6));
                const float py = (lfsr & 1) ? top + height : top;
                const float px = left + i * stepsPerPixelBlock;
                if (i == 0)
                    moveTo(px, py);
                else
                    lineTo(px, py);
                lineTo(px + stepsPerPixelBlock, py);
            }
            break;
        }
        default: {
            static const float kDuty[4] = { 0.125f, 0.25f, 0.5f, 0.75f };
            const float duty = kDuty[static_cast<int>(fValues[kPulseWidth]) & 3];
            const float cycle = width / 3.0f;
            moveTo(left, top + height);
            for (int i = 0; i < 3; ++i)
            {
                const float cx = left + i * cycle;
                lineTo(cx, top);
                lineTo(cx + cycle * duty, top);
                lineTo(cx + cycle * duty, top + height);
                lineTo(cx + cycle, top + height);
            }
            break;
        }
        }
        strokeColor(kScreenFg);
        strokeWidth(2.0f);
        stroke();
    }

    void drawKnob(const Control& c)
    {
        const float cx = c.x + c.w / 2;
        const float cy = c.y + kKnobBox / 2;
        const float start = 0.75f * static_cast<float>(M_PI);
        const float end = 2.25f * static_cast<float>(M_PI);
        const float pos = start + normalized(c.param) * (end - start);

        beginPath();
        circle(cx, cy, kKnobRadius);
        fillColor(kBg);
        fill();

        beginPath();
        arc(cx, cy, kKnobRadius - 3, start, end, CW);
        strokeColor(kPanelEdge);
        strokeWidth(3.0f);
        stroke();

        beginPath();
        arc(cx, cy, kKnobRadius - 3, start, pos, CW);
        strokeColor(kAccent);
        strokeWidth(3.0f);
        stroke();

        beginPath();
        moveTo(cx + std::cos(pos) * 5.0f, cy + std::sin(pos) * 5.0f);
        lineTo(cx + std::cos(pos) * (kKnobRadius - 7), cy + std::sin(pos) * (kKnobRadius - 7));
        strokeColor(kText);
        strokeWidth(2.0f);
        stroke();

        fontSize(11.0f);
        textAlign(ALIGN_CENTER | ALIGN_TOP);
        fillColor(kText);
        text(cx, c.y + kKnobBox, kParamSpecs[c.param].shortName, nullptr);

        char buf[32];
        formatValue(c.param, buf, sizeof(buf));
        fillColor(kDim);
        text(cx, c.y + kKnobBox + 12, buf, nullptr);
    }

    void drawSegment(const Control& c)
    {
        const ParamSpec& spec = kParamSpecs[c.param];
        const int count = static_cast<int>(spec.max - spec.min + 1);
        const int selected = static_cast<int>(fValues[c.param] - spec.min);
        const float segW = c.w / count;

        for (int i = 0; i < count; ++i)
        {
            const float sx = c.x + i * segW;
            beginPath();
            roundedRect(sx + 1, c.y, segW - 2, c.h, 4);
            fillColor(i == selected ? kAccent : kBg);
            fill();

            fontSize(12.0f);
            textAlign(ALIGN_CENTER | ALIGN_MIDDLE);
            fillColor(i == selected ? kBg : kText);
            text(sx + segW / 2, c.y + c.h / 2, spec.labels[i], nullptr);
        }
    }

    void drawToggle(const Control& c)
    {
        const bool on = fValues[c.param] > 0.5f;

        beginPath();
        roundedRect(c.x, c.y, c.w, c.h, 4);
        fillColor(on ? kAccent : kBg);
        fill();
        strokeColor(on ? kAccent : kPanelEdge);
        strokeWidth(1.0f);
        stroke();

        fontSize(12.0f);
        textAlign(ALIGN_CENTER | ALIGN_MIDDLE);
        fillColor(on ? kBg : kText);
        text(c.x + c.w / 2, c.y + c.h / 2, kParamSpecs[c.param].name, nullptr);
    }

    void formatValue(uint32_t param, char* buf, size_t size) const
    {
        const float v = fValues[param];
        switch (param)
        {
        case kNoteLength:
            if (v <= 0.0f)
                std::snprintf(buf, size, "off");
            else
                std::snprintf(buf, size, "%.2fs", v);
            break;
        case kFadeOut:
            if (v < 0.5f)
                std::snprintf(buf, size, "hold");
            else
                std::snprintf(buf, size, "%d", static_cast<int>(v));
            break;
        case kOctave:
            std::snprintf(buf, size, "%+d", static_cast<int>(v));
            break;
        case kVibratoAmount:
            std::snprintf(buf, size, "%.2f st", v);
            break;
        case kVibratoSpeed:
            std::snprintf(buf, size, "%.1f Hz", v);
            break;
        case kPitchBendRange:
        case kChord1:
        case kChord2:
            std::snprintf(buf, size, "%d st", static_cast<int>(v));
            break;
        case kVolume:
        case kPhase:
        case kVShift:
        case kShape:
            std::snprintf(buf, size, "%d%%", static_cast<int>(v * 100.0f + 0.5f));
            break;
        default:
            std::snprintf(buf, size, "%d", static_cast<int>(v));
            break;
        }
    }

    float fValues[kParamCount];
    int fDragParam = -1;
    float fDragStartY = 0.0f;
    float fDragStartNorm = 0.0f;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SoundBoyUI)
};

UI* createUI()
{
    return new SoundBoyUI();
}

END_NAMESPACE_DISTRHO
