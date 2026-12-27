# Module controls and presets
The reference panel maps FM-1 controls through logical host callbacks. The integrated firmware determines access and physical bindings. On start keep the host master low; use stereo headphones to preserve L/R separation. PLAY starts/stops the module and FX mutes it. The module starts stopped. SELECT cycles eight pages.

| Page | Controls |
|---|---|
| HOME | K1 carrier 60–600 Hz; K2 stereo difference 0–80 Hz; K3 noise type; K4 noise level. PRESETS selects celestial / EEG reference; ALGORITHM selects weather. SEL toggles full/playable reference catalogue; OCT± group jump. |
| Noise LFO | K1 depth, K2 rate, K3 morph, K4 level/pan/filter/width; PRESETS toggles classic/ocean wave banks. |
| Noise ENV | K1 attack, K2 decay, K3 sustain, K4 release. |
| Rainmaker | K1 level, K2 density, K3 size, K4 velocity; PRESETS brightness, ALGORITHM tilt. |
| Wind LFO | K1 depth, K2 rate, K3 breeze/gust/turbulence/squall, K4 direction. |
| Rain ENV | K1 attack, K2 decay, K3 sustain, K4 release. |
| SEQ session | K1 automation source, K2 once/loop, K3/K4 dry L/R gain; ALGORITHM harmony pull amount. |
| EDIT lanes | K1 lane, K2 step, K3 value, K4 duration; SEL enables lane or held with K3 for fine value; PRESETS seconds/minutes, ALGORITHM square/line/round, GLO arm one/all, ARP fill. White keys tap to select/hold to toggle; black keys bank pages and 16/32/64 lengths; OCT± fine count. REC captures controls; SAVE stopped persists via host. |

New lanes have first and last steps active, intermediate steps disabled. Selecting a preset seeds matching lane initial values while retaining user-edited later points and timing/masks. Preset changes during recording are captured at the current step. Slow encoder turns are fine; fast turns accelerate continuous choices.

Celestial selections change only beat. Weather changes noise and rain only. The reference catalogue includes published models (not measurements), Earth nominal 7.83 Hz, symbolic radius ratios and no-data entries; the latter do not change playback. Values above 80 Hz are folded down by octaves. EEG band choices are conventional audio difference references, not verified effects on brainwaves. See data/celestial-catalog.csv for the underlying values.

Sources: NASA JPL planetary physical parameters https://ssd.jpl.nasa.gov/planets/phys_par.html ; satellite physical parameters https://ssd.jpl.nasa.gov/sats/phys_par/ ; discovery catalogue https://ssd.jpl.nasa.gov/sats/discovery.html ; modeled Schumann cavities Simões et al., Icarus 194 (2008), table 3 https://www.sciencedirect.com/science/article/pii/S0019103507004770 . EEG terminology IFCN glossary https://pmc.ncbi.nlm.nih.gov/articles/PMC6123891/ ; frequency bands vary. These are sound design references, not medical or neurological claims.
