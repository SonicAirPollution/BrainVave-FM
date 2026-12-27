# BrainVave provenance and licences
BrainVave FM, SonicAirPollution, December 2026. AI-assisted implementation and documentation with Polka.
The original Braintrain/Twinwave application ran on Charles Vestal and contributors' fm1-base (MPL-2.0), which uses felucca-bsp. The first host integration uses Felucca 1.8.6 by Leo Kuroshita / Hügelton Instruments and contributors. No host firmware code or samples are included here. The module is extracted from the tested integration, with host-facing drawing/type names made generic and raw storage mapping removed. DSP and automation logic are unchanged.
- Module sources marked MPL-2.0 retain that licence; see LICENSES/MPL-2.0.txt.
- Optional harmonic-pull helper and host regression tests are GPL-3.0-only; see LICENSE.
- The complete repository as a combined distribution uses GPL-3.0, with individual file-level licences preserved.
- Preset/physical reference provenance: data/celestial-catalog.csv and docs/USER-GUIDE.md.
- Audio is procedurally synthesized; no third-party sample bank or recording is bundled.
M-VAVE/FM-1 and other product names are their owners' trademarks. This is independent software and not officially endorsed by M-VAVE, fm1-base or Felucca's maintainers.
