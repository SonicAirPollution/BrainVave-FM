# BrainVave FM
**A modular soundscape and stereo binaural beat engine for the M-VAVE FM-1 ecosystem.**

BrainVave FM is designed to complement existing FM-1 firmwares rather than replace them. It adds evolving ambient textures, stereo oscillators, harmonic interaction and extensive parameter automation, while allowing each host's native musical engine to retain its identity.

![BrainVave session screen rendered from the module](docs/session.png)

## Standalone edition
BrainVave FM also runs directly on fm1-base as its own ambient soundscape instrument. Standalone 1.3 has passed the native build and host simulator tests, including silent startup, calibrated stereo tones, rain/noise, automation persistence and simulated stereo USB capture. The developer confirmed Standalone 1.3 working on a physical FM-1 on 27 December 2026. The developer also confirmed a successful direct installation of Shrub over Standalone 1.3, without first reverting to stock. Save persistence, compatibility across hardware revisions, installation from official V15, and controlled interruption/recovery remain to be verified. The flash file and full corresponding standalone build source are available in the [Standalone 1.3 evaluation release](https://github.com/SonicAirPollution/BrainVave-FM/releases/tag/v1.3-standalone); the main branch remains reusable module source only. No Felucca synthesizer is included in the standalone edition.

## BrainVave FM & Co.
BrainVave began as the standalone Braintrain/Twinwave app on [fm1-base](https://github.com/charlesvestal/fm1-base), built on [felucca-bsp](https://github.com/hugelton/felucca-bsp). **BrainVave FM & Co.** is the series of independently developed host-firmware integrations, with [Felucca](https://github.com/hugelton/Felucca) as the first host. Integrations will be released separately via the [FM Firmware Hub](https://thefirmwarehub.com/), with their own complete corresponding source and licence. Additional integrations are planned, not currently available.

**This repository contains the BrainVave module only.** No Felucca firmware tree, bootloader, vendor SDK, host synthesizer, native flash driver or flashable firmware is bundled. The module needs a host adapter and is not directly flashable. The module uses a 44.1 kHz stereo audio interface. The first Felucca integration was compiled and locally rebuilt byte-for-byte; the exact candidate still awaits physical release-gate checks.

## Core features
- Independently adjustable stereo carrier (60–600 Hz) and beat difference (0–80 Hz), with musical pitch hints and per-ear level controls.
- White, pink, brown and ocean-shaped noise; continuous LFO morphing, envelope shaping, and pan/filter/width modulation.
- Physically inspired rain with drop size, density, velocity, wind modulation and separate ADSR.
- 29 automation lanes with 1–64 steps, seconds/minutes timebase, per-step enable, one/all-lane recording, loop and selectable interpolation.
- Celestial/EEG reference and weather presets, with measured, modelled and symbolic categories kept distinct.
- Animated brain, stereo phase and ocean visuals plus mathematical pitch-class LED levels. Optional harmonic reference functions for host pitch and LFO adjustment.

## Source layout
- [module/](module): portable C DSP, UI and automation; host callbacks in plat.h and public entry points in brainvave.h.
- [optional/](optional): GPL-3.0-only harmonic pull helper.
- [data/](data): celestial reference catalogue with source notes.
- [tests/](tests): module-only host regression tests, no hardware or firmware flash required.
- [Host API](docs/HOST-API.md) and [module controls](docs/USER-GUIDE.md).

Build the module by compiling module/port.c as one translation unit, and implement the callbacks specified in module/plat.h. Never separately compile module/app.c, because port.c includes it. Run the tests on a desktop C compiler using python3 tests/run_tests.py (set CC if needed). The module itself has no fixed flash addresses and delegates storage and display to the host.

## Credits and licensing
SonicAirPollution, with AI-assisted implementation and documentation by Polka. Many thanks to Charles Vestal and the fm1-base community, Leo Kuroshita / Hügelton Instruments and the felucca-bsp and Felucca contributors. No affiliation, endorsement or support obligation is implied. See [NOTICE](NOTICE.md), [MPL-2.0](LICENSES/MPL-2.0.txt) for the module files and [GPL-3.0](LICENSE) for GPL-marked optional helper/tests and combined distribution. All existing notices remain.

BrainVave is a musical sound-design module, not a medical treatment. The reference presets and visualizations do not measure EEG or establish a brain response. A host should start muted and encourage low-level stereo headphone audition.
