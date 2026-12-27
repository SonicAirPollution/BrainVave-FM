# BrainVave FM & Co. 1.3 — release rebuild verification
27 December 2026

PASS: fresh staged release source was compiled in the established native JieLi Linux build environment using tools/build_brainvave_release.py. It reproduced the earlier candidate byte for byte.

- Package: BrainVave-FM-1.3.fwsc, 612216 bytes
- Identity: FM-1_944
- SHA-256: 008a92f760a2348999304fc39760adbc82e00ebdb7da3764059ee085c9c34396
- Native app: 565932 bytes; loader: 9060 bytes
- RAM data + BSS: 68736 / 73728; pool: 338112 / 368640
- Single core; RAM interrupt path 962 instructions, no calls; hardware register boundary check passed.
- 443 existing source/asset/licence entries byte-checked against the original source archive.
- Firmware Hub public catalog consulted 27 December 2026; no exact FM-1_944 match. Recheck immediately before submission.

This is a local clean source rebuild, NOT a GitHub Actions attestation and NOT a real FM-1 hardware certification. The exact candidate must still pass the physical release checklist before the Hub submission. No publication or external submission has taken place.
