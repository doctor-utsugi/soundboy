# SoundBoy

SoundBoy is a Game Boy style chiptune synth, built as a VST3 and CLAP plugin with [DPF](https://github.com/DISTRHO/DPF). It is a from-scratch reimplementation inspired by ShadowSora's [Soraboy](https://shadowsora211.itch.io/soraboy). It shares no code or assets with Soraboy, and the project is not affiliated with ShadowSora.

## Sound

SoundBoy is one monophonic instrument with three channel modes:

- Pulse: 12.5, 25, 50 or 75% width. Pulsate cycles through the widths, and Plok adds a fast pitch drop at the start of each note.
- Wave: a 32-step, 4-bit wave built from a saw, square, triangle or sine. Phase squeezes the cycle and V Shift offsets the levels with wrap-around, in the manner of LSDJ.
- Noise: a Game Boy LFSR. Shape sets the noise clock relative to the note, and Short Noise Mode switches to the 7-bit LFSR for pitched noise.

All three modes share a Game Boy volume envelope (initial amp 0 to 15, fade out pace, note length), pitch bend, vibrato, a two-note chord arpeggiator and an octave switch. Sixteen presets are included.

## Building

You need `make` and a C++ compiler. DPF is a git submodule:

```bash
git clone --recursive git@github.com:doctor-utsugi/soundboy.git
```

Native build for the current platform:

```bash
make
```

Windows build from Linux with MinGW-w64 (the `posix` thread model):

```bash
make windows
```

The plugins end up in `bin/`. For a Windows host, including FL Studio running under Wine, copy `bin/SoundBoy.vst3` to `C:\Program Files\Common Files\VST3\`.

## License

MIT, see `LICENSE`. DPF is under the ISC license.
