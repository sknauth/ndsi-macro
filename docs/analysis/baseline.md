# Reference emulator baseline

Status: preliminary source review (AP01–AP03), 2026-12-12. No builds or hardware validation have been performed as part of this review. Tested binaries are not assumed to be identical to the source revisions below.

## AP01 — Source revisions and dependencies

| Emulator | Upstream | Reference revision | Tested version | Direct submodules |
| --- | --- | --- | --- | ---: |
| GimliDS | [wavemotion-dave/GimliDS](https://github.com/wavemotion-dave/GimliDS) | [667388958406896e40b220f55541c26943eabb5c](https://github.com/sknauth/GimliDS/tree/667388958406896e40b220f55541c26943eabb5c) | 1.8a | 0 |
| StellaDS | [wavemotion-dave/StellaDS](https://github.com/wavemotion-dave/StellaDS) | [f8883d341727971e49e7ac4be88f5817d5b8236a](https://github.com/sknauth/StellaDS/tree/f8883d341727971e49e7ac4be88f5817d5b8236a) | 8.5 release and NDS banner, 8.4 in the debug view | 0 |
| GameYob | [Stewmath/GameYob](https://github.com/Stewmath/GameYob) | [45599fbb2f08b2f8042e7f9f47578ef078f2e889](https://github.com/sknauth/GameYob/tree/45599fbb2f08b2f8042e7f9f47578ef078f2e889) | Unknown | 0 |
| S8DS | [FluBBaOfWard/S8DS](https://github.com/FluBBaOfWard/S8DS) | [2a986f77ff3f3ca01d57bf05a51613e6fa60d156](https://github.com/sknauth/S8DS/tree/2a986f77ff3f3ca01d57bf05a51613e6fa60d156) | 1.1.8 | 10 |
| NesDS | [DS-Homebrew/NesDS](https://github.com/DS-Homebrew/NesDS) | [73b881baa7f92efef75c3bdfa8dbea1ce5ffcd9d](https://github.com/sknauth/NesDS/tree/73b881baa7f92efef75c3bdfa8dbea1ce5ffcd9d) | 2.1 (embedded version string) | 1 |
| NitroGrafx | [FluBBaOfWard/NitroGrafx](https://github.com/FluBBaOfWard/NitroGrafx) | [38efdbb686845f12b75ad9bb642734410f783197](https://github.com/sknauth/NitroGrafx/tree/38efdbb686845f12b75ad9bb642734410f783197) | 0.9.0 | 2 |

GimliDS, StellaDS and NesDS have separate ARM7 and ARM9 build trees. GameYob separates common code from DS, 3DS and SDL platform code. S8DS and NitroGrafx use modular native emulation components and a shared frontend.

### Direct dependencies tracked as Git submodules

| Parent | Path | Pinned revision |
| --- | --- | --- |
| S8DS | source/ARMZ80 | 1ea42721b08d618db064ced7253c78d9b85caa62 |
| S8DS | source/ARMZ80CTC | 0ba94f89ada61676905e21a28ea96588bf318ec8 |
| S8DS | source/AY38910 | 15f3b3963718fa03e778684ad3ab4b06616dea82 |
| S8DS | source/CXD1095Q | 3dabcf10bafd79c85b7620bda4c71834e8b2365b |
| S8DS | source/PPI8255 | ee9f75aacfa5651ff0041745ce73a52f30c1bb7b |
| S8DS | source/SCC | d7f4acfce19f13c9933b331e162a38dec6f3eed5 |
| S8DS | source/SN76496 | 482b7a954b74f5207c396609e5a625775f62d463 |
| S8DS | source/SegaVDP | 18002f102d68166f8be7dcfdb2a20ced52a1fcd2 |
| S8DS | source/Shared | e5983976433169aa4e442507d87db812679ac419 |
| S8DS | source/YM2413 | 1e471bf90cfb76899b2b819047b0b410f0e356b6 |
| NesDS | arm9/source/RP2A03 (N2A03) | d9fa7faccff2e09b53e08849bba999aaf98c44a8 |
| NitroGrafx | source/ARMH6280 | f9586dcdba9d20f06d4991d49ad57d31a901726a |
| NitroGrafx | source/Shared | e5983976433169aa4e442507d87db812679ac419 |

Sources: Git trees and `.gitmodules` at the pinned revisions. NDS_Shared itself references Unzip (`63769d6d58ee5600293c1e1300e49e9031858fca`); N2A03 references ARM6502 (`ec08976566e823aec592e0c770065b1f5868277b`). This is not a complete recursive dependency audit.

Both S8DS and NitroGrafx use the same [NDS_Shared revision](https://github.com/FluBBaOfWard/NDS_Shared/tree/e5983976433169aa4e442507d87db812679ac419). This provides a useful controlled comparison of a common frontend across different cores. Its menu code includes emulator-local headers; it is not a fully independent library. ARMZ80 and ARMZ80CTC are candidates for further KC85-related research, not selected dependencies.

## AP02 — Build systems

| Emulator | SDK/toolchain | ARM7 | ARM9 link libraries (principal explicit entries) | Build entry |
| --- | --- | --- | --- | --- |
| GimliDS | devkitPro/devkitARM | Custom | mm9, fat, nds9 | root Makefile |
| StellaDS | devkitPro/devkitARM | Custom, links dswifi7 and nds7 | fat, nds9 | root Makefile |
| GameYob | devkitPro/devkitARM | Custom | fat, dsnifi9, nds9 | platform/ds/Makefile |
| NesDS | devkitPro/devkitARM | Custom | fat, dswifi9, nds9 | root Makefile |
| S8DS | BlocksDS/Wonderful | SDK arm7_maxmod.elf | mm9, nds9 | root Makefile |
| NitroGrafx | BlocksDS/Wonderful | SDK arm7_maxmod.elf | mm9, nds9 | root Makefile |

Sources: root and ARM9 Makefiles at the revisions above. The link-library column is not an exhaustive dependency list.

### Upstream CI evidence

- [NesDS workflow](https://github.com/sknauth/NesDS/blob/73b881b/.github/workflows/main.yml): `devkitpro/devkitarm:20241104`, recursive submodule checkout, `make`, packaging of NDS, DSi and CIA artifacts.
- [S8DS workflow](https://github.com/sknauth/S8DS/blob/2a986f7/.github/workflows/build.yaml) and [NitroGrafx workflow](https://github.com/sknauth/NitroGrafx/blob/38efdbb/.github/workflows/build.yaml): `skylyrac/blocksds:slim-latest`, recursive submodule checkout, `make`.
- No GitHub Actions workflow was found in the reviewed GimliDS, StellaDS or GameYob trees. This does not exclude other build automation.

Recommendation for evaluation: preserve both SDK families, use the upstream workflows as starting points, and pin verified image digests and tool versions before establishing build baselines. The NesDS dated image tag is more specific than `slim-latest` but is not an immutable digest. Compatibility of the same devkitARM image with other emulators is unverified. No toolchain or image has been selected yet.

## AP03 — Preliminary licensing review

| Component | Evidence | Status |
| --- | --- | --- |
| GimliDS | [README](https://github.com/sknauth/GimliDS/blob/6673889/README.md) refers to Frodo GPL-2.0-or-later | Component and asset audit pending |
| StellaDS | [GPLv2 text](https://github.com/sknauth/StellaDS/blob/f8883d3/LICENSE); [port-specific notice](https://github.com/sknauth/StellaDS/blob/f8883d3/arm9/source/StellaDS.cpp#L1-L12) | Reconcile source-specific notices and GPL version terms |
| GameYob | [MIT license](https://github.com/sknauth/GameYob/blob/45599fb/LICENSE) | Third-party components pending |
| S8DS | No project-wide license found in reviewed tree; Makefile marked CC0-1.0 | Overall terms unresolved |
| NesDS | [README.TXT](https://github.com/sknauth/NesDS/blob/73b881b/README.TXT#L425-L430) states public-domain release; bundled DSWifi has MIT notice; ARM7 player has PDS notice | Confirm scope for later contributions and third-party components |
| NitroGrafx | No project-wide license found in reviewed tree; Makefile marked CC0-1.0 | Overall terms unresolved |
| NDS_Shared | [MIT license](https://github.com/FluBBaOfWard/NDS_Shared/blob/e598397/LICENSE.txt) | Nested dependencies and assets pending |
| N2A03 | [LICENSE.md](https://github.com/FluBBaOfWard/N2A03/blob/d9fa7faccff2e09b53e08849bba999aaf98c44a8/LICENSE.md) contains public-domain/Unlicense language | Nested ARM6502 audit pending |
| ARMZ80, ARMZ80CTC, ARMH6280 | No dedicated license file found in the reviewed trees | Inspect source notices and clarify permissions before reuse |

A file-level license does not establish licensing for an entire repository. No third-party code has been imported. No libmacro license has been selected. Do not copy or redistribute code with unresolved permissions.

## Next steps

- Review and approve this baseline document.
- Check remaining licenses and recursive dependencies before importing code.
- Evaluate reproducible unmodified builds for both SDK families; validate on hardware.
- Continue AP04: program entry, main loop, timing and ARM7/ARM9 responsibilities.
- Keep implementation scope and architecture decisions open until comparative evidence is available.
