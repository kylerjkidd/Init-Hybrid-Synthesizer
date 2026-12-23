# Init: hybrid synthesizer

A synthesizer with digital oscillators and an analog signal path. An STM32G491 generates two voices in real time, then analog hardware does the filtering, shaping, and mixing. This repo holds the firmware. The desktop app is in [Init-GUI](https://github.com/kylerjkidd/Init-GUI).

<!-- PHOTO / AUDIO: a photo of the hardware and a short sound clip belong here. This is the project where a demo matters most. -->
![Init configurator](images/configurator.png)

## Signal path

```mermaid
flowchart LR
  MIDI[MIDI / USB] --> MCU
  subgraph MCU[STM32G491]
    O1[Oscillator 1]
    O2[Oscillator 2]
  end
  O1 & O2 -->|I2S, DMA| DAC[Audio DAC]
  DAC --> AN[Analog path:<br>mixer, low-pass filter, VCA]
  AN --> OUT[Headphone out]
  LFO -.modulates.-> AN
  ENV[Envelope] -.modulates.-> AN
```

- **Two oscillators:** sine, PWM, triangle, sawtooth, trapezoid, and a triangle/saw blend. Each has semitone offset, detune, phase, and volume.
- **FM synthesis** on the sine oscillators, with adjustable index and ratio.
- **Digital control of analog parts:** 11 digital potentiometers over SPI set the filter, LFO, envelope, VCA, and mixer levels.
- **Five preset slots** in EEPROM, each protected by a checksum.

## Firmware notes

- **Clean sample timing.** The 32.768 MHz clock multiplies up to 163.84 MHz, an exact multiple of the 32 kHz sample rate.
- **Double-buffered audio.** DMA streams one half of the buffer while the CPU fills the other.
- **Click-free notes.** Amplitude ramps up and down across several buffers at note-on and note-off.

## Control protocol

Every message is three bytes, over USB serial or the MIDI port. If the first byte is 0x80 or higher, it is treated as MIDI (note on and note off). Otherwise it is a command: a letter, an ASCII digit for the parameter, and a data byte.

| Letter | Block | Letter | Block |
|---|---|---|---|
| `A` | VCA | `P` | Presets |
| `E` | Envelope | `R` | Reset |
| `F` | Filter | `S` | System settings |
| `M` | Mixer | `X` / `Y` | Oscillator 1 / 2 |
| `O` | LFO | `Z` | FM |

The device replies `ACK` or `ERR`. The handlers in [serial.c](Init-Synth/Core/Src/serial.c) are the full reference.

## Where things are

- [note.c](Init-Synth/Core/Src/note.c): oscillators and audio buffers
- [synth.c](Init-Synth/Core/Src/synth.c): control of the analog hardware
- [preset.c](Init-Synth/Core/Src/preset.c): preset storage

To build it, open `Init-Synth` in STM32CubeIDE.

## License

Apache 2.0
