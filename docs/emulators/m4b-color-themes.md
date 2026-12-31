# M4b — Shared color themes

M4b is complete. The owner accepted the refined DSi XL-inspired color schemes (M4b r2) on hardware and reported no theme-related issues. The [two GameYob native display issues](gameyob-native-display-investigation.md) were reproduced on unmodified `ed65554` and are deferred outside M4b. Existing [GameYob redistribution restrictions](gameyob.md#redistribution-prerequisites-for-this-revision) remain in effect. The original RGUI-inspired builds remain in `../m4b-hardware/` with their report and checksums.

## Design

RetroArch's [RGUI guide](https://docs.libretro.com/guides/rgui/#themes) informed the original preset and color-role design. The refined presets use original RGB555 colors inspired by the Nintendo DSi XL shells, not exact shell color matches. The menu layout and palette installation are unchanged. No RetroArch code or assets were imported.

| Preset | Panel and focus |
| --- | --- |
| Blue (default) | Existing dark blue, white text and blue selection; lighter text only for a focused disabled row |
| Wine Red | Dark burgundy, pale rose text and a wine-red selection with pale text |
| Dark Brown | Dark espresso, warm ivory text and a chestnut selection with light text |
| Yellow | Dark ochre, cream text and a golden-yellow selection with dark text |
| Green | Dark leaf green, pale green text and a bright leaf-green selection with dark text |
| High Contrast | Unchanged black and white with a light gray selection and black text |

Host tests calculate relative luminance from RGB555 channels using an sRGB approximation and enforce at least 4.5:1 for enabled text and 3:1 for disabled text, both focused and unfocused. Disabled text remains less prominent than enabled text. These ratios are not measurements of the physical LCD.

Open **Quick Menu → X:OPTIONS → Global Settings → Color Theme**. A cycles through the presets; **Save Changes** stages the configuration in the existing device-wide INI. B discards the draft. The new palette applies on the next launch, not when selecting, saving or resuming; there is no live preview. The optional key is `theme=blue|wine_red|dark_brown|yellow|green|high_contrast` in `[global]`, in that cycle order. Version one is unchanged. An absent, unknown, retired (`amber_terminal`, `green_phosphor`, `dark_violet`) or duplicate key uses Blue without affecting the other preferences. Existing TWiLight and native settings are never written by the editor.

libmacro supplies one RGB555 palette for all shared panels, with separate normal/selected text and dimmed text roles. Each emulator installs it in the same 4bpp OBJ palette already leased by its overlay, now saving/restoring eight entries instead of six. Index zero remains transparent; no new VRAM banks, timers, IRQs, input bindings or ARM7 code are used. Native screens and menus are not themed.

## Local hardware candidates

The refined `.nds` files and `SHA256SUMS` are in `../m4b-r2-hardware/` relative to the project root. Verify them with `cd ../m4b-r2-hardware && sha256sum -c SHA256SUMS`.

| Artifact | Size (bytes) | SHA-256 |
| --- | ---: | --- |
| `GimliDS-M4b-r2-shell-themes.nds` | 892,416 | `83653f4397035802903b477d9a86799acec97cf21aefa931dc565a9a2156d2fc` |
| `StellaDS-M4b-r2-shell-themes.nds` | 1,285,632 | `74e814a88d8353bf322f7d507b519a38dd4c11d0e901416165c1c92e216c19a3` |
| `GameYob-M4b-r2-shell-themes.nds` | 428,544 | `3174826530a13ef9c80731a1b7da329dbff0dae779f82f8ac109ae8fd79a6358` |

The accepted binaries were built from clean base checkouts plus the patches below. At closure the exact tested source deltas were committed locally on `m4b/color-themes`, in the project and the isolated emulator checkouts under `../.m4b-r2-candidate.wltwzH/verified/`. The commits and binaries were not pushed or published. The original patches and `SHA256SUMS` are in `../.m4b-r2-candidate.wltwzH/sources/`. For byte-for-byte reproduction use the recorded base plus patch with the [pinned M4a build commands](m4a-global-settings.md#local-hardware-candidates): in particular, GameYob derives its banner from the checked-out Git revision.

| Repository | Build base commit | Patch SHA-256 | Local source commit |
| --- | --- | --- | --- |
| ndsi-macro (libmacro and tests) | `1b133dee8a2ec96d8b168e69944072685640c0a4` | `9e6a9b634f74c9ee041edf806446175e1de96f0709700231b32cd847df139c4e` | `6e26b5705e57110b6c4869f7a96d2efb555fab1c` |
| GimliDS | `ca4eedf977de4065ab9ce4475a740d5d0f53aed3` | `ec919c04f010dcbe75c1a69747a5e9942f7491f4fac0d1ac875f4425c3674978` | `433d3b157467c53ea11466bd2ad4bdf428d91e56` |
| StellaDS | `30a1e9d47ed7bb934c1b1408249d8059dd257823` | `06fd5582fba6416c6bb65fb05f6f7b45ab98f6e502cd8548840666520b553219` | `a8d7f4ba7232fefeb6ec2dfe398a0c5ad4c4f671` |
| GameYob | `f2e4f77e809784652d8ed7652dcde51a37466c08` | `32ff62677c527b29ddca2b93af16f4e83079977e782affc78e11398611118503` | `9809f69944c70f4b153adc586f10de1895a44416` |

All three native builds passed. ARM7 payloads (including GameYob ARM7i) match M4b r1 byte for byte. Build logs and the StellaDS linked check are in `../.m4b-r2-candidate.wltwzH/verified/`. The settings, shared menu and three emulator host suites passed using the [M4a host commands](m4a-global-settings.md#automated-verification). Tests cover the unchanged High Contrast palette, default Blue, six-preset round trip and wrap, retired/unknown/duplicate fallback, text contrast, save/cancel/relaunch and palette installation and restoration.

The StellaDS linked check passed. The minimum reviewed margin remains **56 bytes** on the native snapshot path. The Settings read/open path has **688 bytes**, and the save stack has **408 bytes** after the 1 KiB IRQ reserve on the deepest reviewed path. These are static internal-SD checks, not device high-water measurements.

## Hardware acceptance

The owner confirmed that M4b r2 hardware acceptance is complete and no theme-related issues were observed. Individual variants were not reported separately. The checklist below documents the planned coverage; it does not imply a separate result for each variant.

| Test | Selected variants | Result |
| --- | --- | --- |
| `HWR-CAP-18` | Check Blue against M4a2, accounting for the lighter focused disabled row. Cycle, save and relaunch Wine Red, Dark Brown, Yellow and Green. Inspect normal, selected and both disabled text states and a dialog. Test a retired theme ID on disposable media for Blue fallback. Test High Contrast and Blue on each emulator and cross-emulator theme readback on the same volume. Include GameYob scaled/unscaled, both GimliDS Macro views, and StellaDS gameplay/panel views. Check intact dual-screen routing if available. | Visual acceptance reported in aggregate; individual variants not reported. |
| `HWR-CAP-14`, `HWR-CAP-15`, `HWR-CAP-16` | Confirm theme-only saves and cancellation leave the other preferences unchanged; check the blocked staging path on disposable media and recover. | Not reported |
| `HWR-CAP-10`, `HWR-CAP-17`, `HWR-STL-07` | Verify menu/input/audio round trips, intact native appearance and a StellaDS same-build snapshot after a settings save. | Not reported |

See the [hardware regression catalog](../testing/hardware-regression.md#capability-dependent-tests). Record exact candidates, device and variants; host and linked checks do not substitute for hardware.
