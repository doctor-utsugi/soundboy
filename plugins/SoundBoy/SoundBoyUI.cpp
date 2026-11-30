#include "DistrhoUI.hpp"
#include "DistrhoPluginUtils.hpp"
#include "SoundBoyParams.hpp"

#include <cstdio>
#include <string>

START_NAMESPACE_DISTRHO

namespace {

enum ControlType { kKnob, kToggle, kPad, kMenu, kLight };

enum ChannelMask : uint8_t {
    kMaskPulse = 1 << 0,
    kMaskWave  = 1 << 1,
    kMaskNoise = 1 << 2,
    kMaskAll   = kMaskPulse | kMaskWave | kMaskNoise,
};

enum SkinImage {
    kImgPanelPulse, kImgPanelWave, kImgPanelNoise,
    kImgEnv, kImgOct, kImgSelector, kImgPitch, kImgPitchRed, kImgPitchBlue,
    kImgAb, kImgAbBlack, kImgAbBlack16, kImgStart, kImgStartBlack,
    kImgToggle, kImgPower, kImgCursor,
    kImgCount,
    kImgNone = -1
};

const char* const kSkinFiles[kImgCount] = {
    "panel.png", "panel_wave.png", "panel_noise.png",
    "env_knob.png", "oct_knob.png", "wave_knob.png", "pitchbend_knob.png", "pitchbend_red.png", "pitchbend_blue.png",
    "ab_knob.png", "ab_knob_black.png", "ab_knob_black16.png", "start_knob.png", "start_knob_black.png",
    "toggle.png", "power_light.png", "pad_cursor.png",
};

struct Control {
    uint32_t param;
    ControlType type;
    float x, y, w, h;
    uint8_t mask;
    int image;
    const char* label;
};

// Positions follow Soraboy's editor layout so that its installed skin lines up with the controls.
const Control kControls[] = {
    { kVibratoSpeed,   kKnob,   24, 185,  64,  64, kMaskAll,   kImgEnv,        "SPD" },
    { kVibratoAmount,  kKnob,  280, 185,  64,  64, kMaskAll,   kImgEnv,        "AMT" },
    { kVibratoSpeed,   kPad,    93,  84, 184, 168, kMaskAll,   kImgCursor,     nullptr },
    { kPlaying,        kLight,  36, 124,  32,  32, kMaskAll,   kImgPower,      nullptr },
    { kChannel,        kMenu,   16, 296, 100,  20, kMaskAll,   kImgNone,       nullptr },
    { kOctave,         kKnob,  121, 315,  64,  64, kMaskAll,   kImgOct,        "OCT" },
    { kNoteLength,     kKnob,  185, 315,  64,  64, kMaskAll,   kImgEnv,        "LEN" },

    { kPulseWidth,     kKnob,   58, 402,  32,  32, kMaskPulse, kImgSelector,   nullptr },
    { kPitchBendRange, kKnob,   24, 505,  64,  64, kMaskPulse, kImgPitch,      "BEND" },
    { kInitAmp,        kKnob,  227, 392,  64,  64, kMaskPulse, kImgAb,         "AMP" },
    { kFadeOut,        kKnob,  289, 364,  64,  64, kMaskPulse, kImgAb,         "FADE" },
    { kChord1,         kKnob,  106, 476,  50,  50, kMaskPulse, kImgStart,      "CHORD1" },
    { kChord2,         kKnob,  169, 476,  50,  50, kMaskPulse, kImgStart,      "CHORD2" },
    { kPulsate,        kToggle,153, 400,  41,  18, kMaskPulse, kImgToggle,     "PULS" },
    { kPlok,           kToggle,153, 432,  41,  18, kMaskPulse, kImgToggle,     "PLOK" },

    { kSignal,         kKnob,   58, 402,  32,  32, kMaskWave,  kImgSelector,   nullptr },
    { kPitchBendRange, kKnob,   24, 505,  64,  64, kMaskWave,  kImgPitchRed,   "BEND" },
    { kPhase,          kKnob,  227, 392,  64,  64, kMaskWave,  kImgAbBlack,    "PHASE" },
    { kVShift,         kKnob,  289, 364,  64,  64, kMaskWave,  kImgAbBlack16,  "VSHIFT" },
    { kChord1,         kKnob,  106, 476,  50,  50, kMaskWave,  kImgStartBlack, "CHORD1" },
    { kChord2,         kKnob,  169, 476,  50,  50, kMaskWave,  kImgStartBlack, "CHORD2" },
    { kPhaseResync,    kToggle,153, 400,  41,  18, kMaskWave,  kImgToggle,     "SYNC" },
    { kPhaseMod,       kToggle,153, 432,  41,  18, kMaskWave,  kImgToggle,     "PMOD" },

    { kShape,          kKnob,   42, 386,  64,  64, kMaskNoise, kImgPitchBlue,  "SHAPE" },
    { kPitchBendRange, kKnob,   24, 505,  64,  64, kMaskNoise, kImgPitchBlue,  "BEND" },
    { kInitAmp,        kKnob,  227, 392,  64,  64, kMaskNoise, kImgAbBlack,    "AMP" },
    { kFadeOut,        kKnob,  289, 364,  64,  64, kMaskNoise, kImgAbBlack,    "FADE" },
    { kChord1,         kKnob,  106, 476,  50,  50, kMaskNoise, kImgStartBlack, "CHORD1" },
    { kChord2,         kKnob,  169, 476,  50,  50, kMaskNoise, kImgStartBlack, "CHORD2" },
    { kShortNoise,     kToggle,153, 400,  41,  18, kMaskNoise, kImgToggle,     "SHORT" },
};

constexpr int kControlCount = sizeof(kControls) / sizeof(kControls[0]);

constexpr float kMenuItemH = 20.0f;

const char* const kMenuLabels[3] = { "PulseSynth", "WaveSynth", "NoiseSynth" };

const Color kBodyColors[3] = { Color(200, 198, 192), Color(178, 42, 46), Color(28, 72, 160) };
const Color kInkColors[3]  = { Color(40, 52, 110), Color(20, 20, 24), Color(20, 20, 24) };
const Color kBezel     (52, 58, 74);
const Color kScreen    (136, 192, 112);
const Color kScreenLine(118, 172, 98);
const Color kKnobBody  (44, 44, 50);
const Color kKnobRing  (130, 130, 138);
const Color kAccent    (196, 64, 92);
const Color kWhite     (240, 240, 240);
const Color kBubble    (20, 20, 24, 220);

bool fileExists(const std::string& path)
{
    if (FILE* const f = std::fopen(path.c_str(), "rb"))
    {
        std::fclose(f);
        return true;
    }
    return false;
}

std::string findSoraboySkin()
{
    std::string base(getBinaryFilename());
    for (int i = 0; i < 4; ++i)
    {
        const size_t pos = base.find_last_of("\\/");
        if (pos == std::string::npos)
            break;
        base.erase(pos);
    }

    const std::string candidates[] = {
        base + "/Soraboy.vst3/Contents/Resources/",
        "C:/Program Files/Common Files/VST3/Soraboy.vst3/Contents/Resources/",
    };
    for (const std::string& dir : candidates)
        if (fileExists(dir + "panel.png"))
            return dir;
    return std::string();
}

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
        loadSkin();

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
            if (i != kPlaying && i != kPadHeld)
                fValues[i] = kPresets[index].values[i];
        repaint();
    }

    void onNanoDisplay() override
    {
        const float scale = static_cast<float>(getScaleFactor());
        if (scale != 1.0f)
            this->scale(scale, scale);

        fontFace(NANOVG_DEJAVU_SANS_TTF);

        if (fSkinLoaded)
            drawImageFrame(fImages[kImgPanelPulse + channel()], 0, 0, DISTRHO_UI_DEFAULT_WIDTH,
                           DISTRHO_UI_DEFAULT_HEIGHT, 0);
        else
            drawFallbackBody();

        const uint8_t mask = currentMask();
        for (int i = 0; i < kControlCount; ++i)
        {
            const Control& c = kControls[i];
            if ((c.mask & mask) == 0)
                continue;
            switch (c.type)
            {
            case kKnob:   drawKnob(c); break;
            case kToggle: drawToggle(c); break;
            case kPad:    drawPad(c); break;
            case kLight:  drawLight(c); break;
            case kMenu:   drawMenu(c); break;
            }
        }

        if (fDragControl != nullptr)
            drawValueBubble(*fDragControl);
        if (fMenuOpen)
            drawMenuList();
    }

    bool onMouse(const MouseEvent& ev) override
    {
        if (ev.button != 1)
            return false;

        const float scale = static_cast<float>(getScaleFactor());
        const float mx = static_cast<float>(ev.pos.getX()) / scale;
        const float my = static_cast<float>(ev.pos.getY()) / scale;

        if (!ev.press)
            return endDrag();

        if (fMenuOpen)
        {
            const Control& menu = menuControl();
            const float top = menu.y + menu.h;
            if (mx >= menu.x && mx < menu.x + menu.w && my >= top && my < top + 3 * kMenuItemH)
                commit(kChannel, static_cast<float>(static_cast<int>((my - top) / kMenuItemH)));
            fMenuOpen = false;
            repaint();
            return true;
        }

        const Control* c = hitTest(mx, my);
        if (c == nullptr)
            return false;

        switch (c->type)
        {
        case kKnob:
            if (ev.mod & kModifierControl)
            {
                commit(c->param, kParamSpecs[c->param].def);
                return true;
            }
            fDragControl = c;
            fDragStartY = my;
            fDragStartNorm = normalized(c->param);
            fDragMoved = false;
            editParameter(c->param, true);
            repaint();
            return true;

        case kToggle:
            commit(c->param, fValues[c->param] > 0.5f ? 0.0f : 1.0f);
            return true;

        case kPad:
            fDragControl = c;
            editParameter(kVibratoSpeed, true);
            editParameter(kVibratoAmount, true);
            setPad(*c, mx, my);
            setValue(kPadHeld, 1.0f);
            return true;

        case kMenu:
            fMenuOpen = true;
            repaint();
            return true;

        case kLight:
            break;
        }
        return false;
    }

    bool onMotion(const MotionEvent& ev) override
    {
        if (fDragControl == nullptr)
            return false;

        const float scale = static_cast<float>(getScaleFactor());
        const float mx = static_cast<float>(ev.pos.getX()) / scale;
        const float my = static_cast<float>(ev.pos.getY()) / scale;

        if (fDragControl->type == kPad)
        {
            setPad(*fDragControl, mx, my);
            return true;
        }

        if (std::abs(my - fDragStartY) > 2.0f)
            fDragMoved = true;

        const float sensitivity = (ev.mod & kModifierShift) ? 800.0f : 160.0f;
        float norm = fDragStartNorm + (fDragStartY - my) / sensitivity;
        norm = norm < 0.0f ? 0.0f : (norm > 1.0f ? 1.0f : norm);

        const ParamSpec& spec = kParamSpecs[fDragControl->param];
        setValue(fDragControl->param, spec.min + norm * (spec.max - spec.min));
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
    void loadSkin()
    {
        const std::string dir = findSoraboySkin();
        if (dir.empty())
            return;

        fSkinLoaded = true;
        for (int i = 0; i < kImgCount; ++i)
        {
            fImages[i] = createImageFromFile((dir + kSkinFiles[i]).c_str(), 0);
            if (!fImages[i].isValid())
                fSkinLoaded = false;
        }
    }

    int channel() const
    {
        const int value = static_cast<int>(fValues[kChannel]);
        return value < 0 ? 0 : (value > 2 ? 2 : value);
    }

    uint8_t currentMask() const
    {
        return static_cast<uint8_t>(1 << channel());
    }

    const Control& menuControl() const
    {
        for (int i = 0; i < kControlCount; ++i)
            if (kControls[i].type == kMenu)
                return kControls[i];
        return kControls[0];
    }

    const Control* hitTest(float x, float y) const
    {
        const uint8_t mask = currentMask();
        for (int i = kControlCount - 1; i >= 0; --i)
        {
            const Control& c = kControls[i];
            if ((c.mask & mask) == 0 || c.type == kLight)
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

    void setPad(const Control& pad, float x, float y)
    {
        float nx = (x - pad.x) / pad.w;
        float ny = 1.0f - (y - pad.y) / pad.h;
        nx = nx < 0.0f ? 0.0f : (nx > 1.0f ? 1.0f : nx);
        ny = ny < 0.0f ? 0.0f : (ny > 1.0f ? 1.0f : ny);

        const ParamSpec& speed = kParamSpecs[kVibratoSpeed];
        const ParamSpec& amount = kParamSpecs[kVibratoAmount];
        setValue(kVibratoSpeed, speed.min + nx * (speed.max - speed.min));
        setValue(kVibratoAmount, amount.min + ny * (amount.max - amount.min));
    }

    bool endDrag()
    {
        const Control* c = fDragControl;
        if (c == nullptr)
            return false;
        fDragControl = nullptr;

        if (c->type == kPad)
        {
            setValue(kPadHeld, 0.0f);
            editParameter(kVibratoSpeed, false);
            editParameter(kVibratoAmount, false);
        }
        else
        {
            const ParamSpec& spec = kParamSpecs[c->param];
            if (!fDragMoved && spec.kind == kKindEnum)
            {
                float next = fValues[c->param] + 1.0f;
                if (next > spec.max)
                    next = spec.min;
                setValue(c->param, next);
            }
            editParameter(c->param, false);
        }
        repaint();
        return true;
    }

    int frameFor(const Control& c, int frameCount) const
    {
        if (frameCount <= 1)
            return 0;
        const int index = static_cast<int>(normalized(c.param) * (frameCount - 1) + 0.5f);
        return index < 0 ? 0 : (index >= frameCount ? frameCount - 1 : index);
    }

    void drawImageFrame(const NanoImage& image, float x, float y, float w, float h, int frame)
    {
        const Size<uint> size = image.getSize();
        const Paint paint = imagePattern(x, y - frame * h, size.getWidth(), size.getHeight(), 0.0f, image, 1.0f);
        beginPath();
        rect(x, y, w, h);
        fillPaint(paint);
        fill();
    }

    void drawKnob(const Control& c)
    {
        if (fSkinLoaded)
        {
            const NanoImage& image = fImages[c.image];
            const int frames = static_cast<int>(image.getSize().getHeight() / c.h);
            drawImageFrame(image, c.x, c.y, c.w, c.h, frameFor(c, frames));
            return;
        }

        if (c.param == kPulseWidth || c.param == kSignal)
        {
            drawFallbackSelector(c);
            return;
        }

        const float cx = c.x + c.w / 2;
        const float cy = c.y + c.h / 2;
        const float r = c.w * 0.3f;
        const float start = 0.75f * static_cast<float>(M_PI);
        const float end = 2.25f * static_cast<float>(M_PI);
        const float pos = start + normalized(c.param) * (end - start);

        beginPath();
        circle(cx, cy, r);
        fillColor(c.param == kPitchBendRange || c.param == kShape ? kAccent : kKnobBody);
        fill();
        strokeColor(kKnobRing);
        strokeWidth(2.0f);
        stroke();

        beginPath();
        moveTo(cx + std::cos(pos) * r * 0.25f, cy + std::sin(pos) * r * 0.25f);
        lineTo(cx + std::cos(pos) * (r - 3), cy + std::sin(pos) * (r - 3));
        strokeColor(kWhite);
        strokeWidth(2.5f);
        stroke();

        if (c.label != nullptr)
        {
            fontSize(10.0f);
            textAlign(ALIGN_CENTER | ALIGN_TOP);
            fillColor(c.param == kVibratoSpeed || c.param == kVibratoAmount ? kWhite : kInkColors[channel()]);
            text(cx, cy + r + 4, c.label, nullptr);
        }
    }

    void drawFallbackSelector(const Control& c)
    {
        static const char* const kPulseLabels[4] = { "12", "25", "50", "75" };
        static const char* const kWaveLabels[4] = { "SAW", "SQR", "TRI", "SIN" };
        const char* const* labels = c.param == kPulseWidth ? kPulseLabels : kWaveLabels;
        const float cx = c.x + c.w / 2;
        const float cy = c.y + c.h / 2;
        const float offsets[4][2] = { { 0, -26 }, { 30, 0 }, { 0, 26 }, { -30, 0 } };
        const int selected = static_cast<int>(fValues[c.param]);

        beginPath();
        circle(cx, cy, 40);
        fillColor(kKnobBody);
        fill();

        fontSize(10.0f);
        textAlign(ALIGN_CENTER | ALIGN_MIDDLE);
        for (int i = 0; i < 4; ++i)
        {
            fillColor(i == selected ? kAccent : kWhite);
            text(cx + offsets[i][0], cy + offsets[i][1], labels[i], nullptr);
        }

        beginPath();
        circle(cx, cy, 7);
        fillColor(kAccent);
        fill();
    }

    void drawToggle(const Control& c)
    {
        const bool on = fValues[c.param] > 0.5f;
        if (fSkinLoaded)
        {
            drawImageFrame(fImages[c.image], c.x, c.y, c.w, c.h, on ? 1 : 0);
            return;
        }

        beginPath();
        roundedRect(c.x, c.y, c.w, c.h, c.h / 2);
        fillColor(on ? kAccent : kKnobRing);
        fill();

        beginPath();
        circle(on ? c.x + c.w - c.h / 2 : c.x + c.h / 2, c.y + c.h / 2, c.h / 2 - 3);
        fillColor(kWhite);
        fill();

        fontSize(10.0f);
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
        fillColor(kInkColors[channel()]);
        text(c.x + c.w + 5, c.y + c.h / 2, c.label, nullptr);
    }

    void drawPad(const Control& c)
    {
        const float px = c.x + normalized(kVibratoSpeed) * c.w;
        const float py = c.y + (1.0f - normalized(kVibratoAmount)) * c.h;

        if (fSkinLoaded)
        {
            drawImageFrame(fImages[c.image], px - 8, py - 8, 16, 16, 0);
            return;
        }

        beginPath();
        circle(px, py, 6);
        fillColor(Color(30, 70, 40));
        fill();
    }

    void drawLight(const Control& c)
    {
        const bool on = fValues[kPlaying] > 0.5f;
        if (fSkinLoaded)
        {
            drawImageFrame(fImages[c.image], c.x, c.y, c.w, c.h, on ? 1 : 0);
            return;
        }

        beginPath();
        circle(c.x + c.w / 2, c.y + c.h / 2, 5);
        fillColor(on ? Color(255, 60, 60) : Color(70, 20, 20));
        fill();
    }

    void drawMenu(const Control& c)
    {
        if (fSkinLoaded)
            return;

        fontSize(12.0f);
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
        fillColor(kInkColors[channel()]);
        text(c.x + 6, c.y + c.h / 2, kMenuLabels[channel()], nullptr);
    }

    void drawMenuList()
    {
        const Control& menu = menuControl();
        const float top = menu.y + menu.h;

        beginPath();
        roundedRect(menu.x, top, menu.w, 3 * kMenuItemH, 3);
        fillColor(Color(245, 243, 238));
        fill();
        strokeColor(kKnobRing);
        strokeWidth(1.0f);
        stroke();

        fontSize(12.0f);
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
        for (int i = 0; i < 3; ++i)
        {
            const float y = top + i * kMenuItemH;
            if (i == channel())
            {
                beginPath();
                rect(menu.x + 1, y + 1, menu.w - 2, kMenuItemH - 2);
                fillColor(Color(200, 214, 236));
                fill();
            }
            fillColor(Color(30, 30, 40));
            text(menu.x + 8, y + kMenuItemH / 2, kMenuLabels[i], nullptr);
        }
    }

    void drawValueBubble(const Control& c)
    {
        char buf[48];
        if (c.type == kPad)
        {
            char speed[24], amount[24];
            formatValue(kVibratoSpeed, speed, sizeof(speed));
            formatValue(kVibratoAmount, amount, sizeof(amount));
            std::snprintf(buf, sizeof(buf), "%s / %s", speed, amount);
        }
        else
        {
            formatValue(c.param, buf, sizeof(buf));
        }

        fontSize(11.0f);
        Rectangle<float> bounds;
        textBounds(0, 0, buf, nullptr, bounds);
        const float w = bounds.getWidth() + 12;
        const float cx = c.x + c.w / 2;
        const float y = c.type == kPad ? c.y + 4 : c.y - 18;

        beginPath();
        roundedRect(cx - w / 2, y, w, 16, 4);
        fillColor(kBubble);
        fill();

        textAlign(ALIGN_CENTER | ALIGN_MIDDLE);
        fillColor(kWhite);
        text(cx, y + 8, buf, nullptr);
    }

    void drawFallbackBody()
    {
        const int ch = channel();
        const float w = DISTRHO_UI_DEFAULT_WIDTH;
        const float h = DISTRHO_UI_DEFAULT_HEIGHT;

        beginPath();
        rect(0, 0, w, h);
        fillColor(Color(24, 24, 28));
        fill();

        beginPath();
        roundedRect(2, 2, w - 4, h - 4, 18);
        fillColor(kBodyColors[ch]);
        fill();

        beginPath();
        roundedRect(18, 30, w - 36, 250, 12);
        fillColor(kBezel);
        fill();

        beginPath();
        rect(88, 79, 194, 178);
        fillColor(kScreen);
        fill();

        beginPath();
        for (float x = 98; x < 282; x += 12)
        {
            moveTo(x, 84);
            lineTo(x, 252);
        }
        for (float y = 89; y < 257; y += 12)
        {
            moveTo(93, y);
            lineTo(277, y);
        }
        strokeColor(kScreenLine);
        strokeWidth(1.0f);
        stroke();

        fontSize(20.0f);
        textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
        fillColor(kInkColors[ch]);
        text(126, 306, "SOUNDBOY", nullptr);

        beginPath();
        for (int i = 0; i < 5; ++i)
        {
            const float x = 250.0f + i * 18.0f;
            moveTo(x, 590);
            lineTo(x + 26, 520);
        }
        strokeColor(Color(0, 0, 0, 60));
        strokeWidth(6.0f);
        stroke();
    }

    void formatValue(uint32_t param, char* buf, size_t size) const
    {
        const float v = fValues[param];
        const ParamSpec& spec = kParamSpecs[param];
        switch (param)
        {
        case kNoteLength:
            if (v <= 0.0f)
                std::snprintf(buf, size, "Length off");
            else
                std::snprintf(buf, size, "Length %.2fs", v);
            return;
        case kFadeOut:
            if (v < 0.5f)
                std::snprintf(buf, size, "Fade hold");
            else
                std::snprintf(buf, size, "Fade %d", static_cast<int>(v));
            return;
        case kOctave:
            std::snprintf(buf, size, "Octave %+d", static_cast<int>(v));
            return;
        case kVibratoAmount:
            std::snprintf(buf, size, "%.2f st", v);
            return;
        case kVibratoSpeed:
            std::snprintf(buf, size, "%.1f Hz", v);
            return;
        case kPitchBendRange:
            std::snprintf(buf, size, "Bend %d st", static_cast<int>(v));
            return;
        case kChord1:
        case kChord2:
            std::snprintf(buf, size, "+%d st", static_cast<int>(v));
            return;
        case kPhase:
        case kShape:
        case kVolume:
            std::snprintf(buf, size, "%s %d%%", spec.shortName, static_cast<int>(v * 100.0f + 0.5f));
            return;
        default:
            break;
        }

        if (spec.kind == kKindEnum)
            std::snprintf(buf, size, "%s", spec.labels[static_cast<int>(v - spec.min)]);
        else
            std::snprintf(buf, size, "%s %d", spec.shortName, static_cast<int>(v));
    }

    float fValues[kParamCount];
    NanoImage fImages[kImgCount];
    bool fSkinLoaded = false;
    bool fMenuOpen = false;

    const Control* fDragControl = nullptr;
    float fDragStartY = 0.0f;
    float fDragStartNorm = 0.0f;
    bool fDragMoved = false;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SoundBoyUI)
};

UI* createUI()
{
    return new SoundBoyUI();
}

END_NAMESPACE_DISTRHO
