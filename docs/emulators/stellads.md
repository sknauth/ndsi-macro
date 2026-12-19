# StellaDS — Unmodified M3d.1 build baseline

The unmodified reference builds with the same pinned devkitARM image used by GimliDS. The project owner accepted the baseline on Nintendo DSi XL Macro. Intact dual-screen and dedicated SaveKey checks remain open.

The [StellaDS integration analysis](stellads-integration.md) compares this revision with the accepted GimliDS M3c implementation and records the agreed stages. The [M3d.1a report](stellads-m3d1a.md) tracks the first combined candidate separately.

## Source and build requirements

- Source revision `f8883d341727971e49e7ac4be88f5817d5b8236a`. The local checkout and the fork's `origin/master` were clean and at that revision. The baseline uses the exact audited commit. [StellaDS reference source](https://github.com/sknauth/StellaDS/tree/f8883d341727971e49e7ac4be88f5817d5b8236a)
- The commit, README release history and NDS banner identify 8.5. The in-app debug view uses `VERSION "8.4"` from `StellaDS.cpp`. Both labels are native to this revision. [Root Makefile](https://github.com/sknauth/StellaDS/blob/f8883d341727971e49e7ac4be88f5817d5b8236a/Makefile) · [In-app version](https://github.com/sknauth/StellaDS/blob/f8883d341727971e49e7ac4be88f5817d5b8236a/arm9/source/StellaDS.cpp#L52)
- The root Makefile builds custom ARM7 firmware with `dswifi7` and `nds7`, and ARM9 with `fat` and `nds9`. It uses devkitARM's `ds_rules`, `grit` for graphics, devkitPro's binary conversion rules for embedded assets and `ndstool` for NDS packaging. The source tree has no Git submodules. [ARM7 Makefile](https://github.com/sknauth/StellaDS/blob/f8883d341727971e49e7ac4be88f5817d5b8236a/arm7/Makefile) · [ARM9 Makefile](https://github.com/sknauth/StellaDS/blob/f8883d341727971e49e7ac4be88f5817d5b8236a/arm9/Makefile)

| Tool or SDK component | Installed version |
| --- | --- |
| devkitARM | r65-1 |
| Target compiler | `arm-none-eabi-gcc` 14.2.0 |
| devkitARM rules and C runtime startup | `devkitarm-rules` 1.5.1-1, `devkitarm-crtls` 1.2.6-1 |
| DS SDK | libnds 1.8.3-1, libfat-nds 1.1.5-1, dswifi 0.4.2-1 |
| Graphics and packaging | grit 0.9.2-1, ndstool 2.3.1-1 |

## Build and reproducibility

The initial clean build succeeded without source or Makefile changes, dependency downloads or compiler flag overrides. Both CPUs linked and `ndstool` packaged the result. The reproducibility runs used two separate archives of the exact source commit, each mounted at `/src` in a fresh container. They produced byte-identical NDS images and ARM9 and ARM7 ELF files. All three builds completed without warnings. `SOURCE_DATE_EPOCH` pins the compiler's embedded `__DATE__` to the source commit time, so the debug build date is consistent across build days. [GCC environment variables](https://gcc.gnu.org/onlinedocs/gcc/Environment-Variables.html)

```bash
revision=f8883d341727971e49e7ac4be88f5817d5b8236a
build_dir=$(mktemp -d)
git archive "$revision" | tar -xf - -C "$build_dir"
docker run --rm --network none \
  --user "$(id -u):$(id -g)" \
  -e HOME=/tmp \
  -e "SOURCE_DATE_EPOCH=$(git show -s --format=%ct "$revision")" \
  -v "$build_dir:/src" -w /src \
  devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a \
  sh -c 'make clean && make -j1'
sha256sum "$build_dir/StellaDS.nds"
```

Run the command twice from a StellaDS clone containing the revision to compare clean builds. The commit epoch is `1796909948` (2026-12-10 13:39:08 UTC). Use the generated `StellaDS.nds` in the isolated directory. The root Makefile's `clean` target removes that directory's copy of the upstream tracked NDS.

## Published hardware candidate

[Download `StellaDS-M3d-baseline.nds`](https://github.com/sknauth/StellaDS/raw/5231cad3d79c0d60b79693802f829054a38121f3/StellaDS-M3d-baseline.nds). The dedicated `test-builds/m3d-baseline` branch adds the candidate binary in commit `5231cad3d79c0d60b79693802f829054a38121f3` on top of the exact audited source revision. The fork's `master` remains at the upstream source commit.

| Metric | Baseline result |
| --- | --- |
| NDS SHA-256 | `f21c2bfefdcfccd551efeabef31ebd00c68e0621c4465301d6a28cef4db61953` |
| ARM9 payload, NDS header | 1,218,700 bytes |
| ARM7 payload, NDS header | 24,852 bytes |
| ARM9 ITCM, ELF and linker map | 31,504 of 32,512 bytes used, 1,008 bytes remaining |

The upstream tracked `StellaDS.nds` is available for comparison. Its SHA-256 is `541523ed405f5b7dd59cfc867cfbacc2042cd6420a414d7168abb39ac16a3e6d`. Its build environment has not been established.

## Hardware acceptance

The project owner reported that all tests in the agreed Macro baseline checklist passed on Nintendo DSi XL Macro using `StellaDS-M3d-baseline.nds`. The result applies to that run as a whole. Individual test results and a test count were not reported.

- Intact dual-screen validation, including native LCD Swap with both LCDs visible, remains open.
- Dedicated SaveKey write, exit and readback tests remain open. The Macro baseline result does not establish EEPROM persistence or quit-time write behavior.

## Hardware acceptance checklist

Use the [hardware regression catalog](../testing/hardware-regression.md) and record results against the following cases. Verify the candidate checksum first. Use authorized Atari 2600 media and disposable saves and configuration, and record the device, launcher, storage and clock mode. Compare with upstream's tracked NDS using the same media and settings, preferably starting on intact dual-screen hardware.

| Catalog ID | StellaDS baseline check |
| --- | --- |
| `HWR-GEN-01` | Launch from TWiLight Menu++. Open the native cartridge chooser and start a known-good game. Record standalone or flashcard startup separately if tested. |
| `HWR-GEN-02` | Open and leave a native options or state menu. Check that the normal view and controls return. |
| `HWR-GEN-03` | Exercise joystick, fire, START and SELECT. Compare audio and responsiveness in the same scene under matched settings, and label subjective observations as such. |
| `HWR-CAP-02` | On intact hardware, check the native arrangement and use **L+R+A** in gameplay to exercise LCD Swap in both directions. Check what remains visible and usable in a separate Macro-device run if available. |
| `HWR-GEN-04` | Exit through the native power or quit UI. Record the return destination and relaunch. |

For persistence baselining, save and reload a recognizable guest state in a disposable ROM directory. Check SaveKey readback separately if a known SaveKey title is available. The [native persistence analysis](../analysis/persistent-data.md#stellads--binary-state-and-savekey) describes the two mechanisms. Shared libmacro hotkeys and preference resolution are outside this baseline's scope.
