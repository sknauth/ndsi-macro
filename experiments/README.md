# Nintendo DS and DSi learning experiments

This independent learning path starts with running a homebrew program on the Nintendo DS and ends with a small emulator. It can be followed alongside the main project's emulator integration work. The experiments below are planned. Hardware test status for all steps is **Not tested**.

## Learning path

| Experiment | Concepts | Small exercise |
| --- | --- | --- |
| `01-hello-nds` | Homebrew startup, the SDK text console and `.nds` packaging | Change the greeting, rebuild and verify that the new text appears on the lower LCD. |
| `02-display-routing` | Main and sub display engines, physical LCD routing and backlights | Label each engine's output and use a button to swap the LCD routing. Predict which label the lower LCD will show after each swap. |
| `03-buttons-and-touch` | Pressed, held and released input states, and lower-screen touch coordinates | Count one press while a button is held down, then tap several visible targets and compare their positions with the reported coordinates. |
| `04-vblank-and-frame-timing` | Display refresh, vertical blanking (VBlank) and frame pacing | Count VBlanks between updates, then change the interval from one VBlank to two and compare the update counts over the same number of refreshes. |
| `05-interrupts-and-timers` | Hardware timers, prescalers and interrupt handlers | Change the timer reload value and compare the number of interrupts counted over a fixed number of display frames with your prediction. |
| `06-graphics-and-vram` | 2D layers, tiles, palettes and VRAM bank mapping | Change one palette entry and predict which tiles using that palette will change on the lower LCD. |
| `07-arm7-arm9-communication` | Division of work between ARM7 and ARM9, and FIFO message passing | Send a numbered message and display the reply sequence on the lower LCD. |
| `08-audio` | Samples, playback rate and sound channels | Play a short generated tone at two playback rates and compare the pitch and duration. |
| `09-simple-cpu-emulation` | Guest registers, memory and the fetch–decode–execute loop | Trace a tiny program by hand and compare its final register and memory values with the emulator's output. |
| `10-cycle-counting` | Guest instruction costs, cycle budgets and host display timing | Assign different cycle costs to two instructions and predict how many times a short loop runs within a fixed budget. |
| `11-simple-emulator-architecture` | Boundaries between the guest CPU, memory, timing and native input/output | Run the same guest program with live input and with the equivalent scripted input, then compare the final guest state. |

## Principles

- Keep code small and readable. Prefer explicit state and execution order so the owner can trace what happens on each frame, interrupt or guest instruction.
- Give each experiment its own source, Makefile and README. It must build from its own directory using the documented SDK, independently of other experiments, `libmacro` and emulator checkouts.
- Explain the relevant hardware and how the experiment uses it. Name the CPU or peripheral involved where ownership matters, cite the matching hardware and SDK reference sections, and include a small exercise with an observable result.
- Keep required output and controls on the lower LCD wherever practical for Macro hardware. Treat LCD routing, engine and layer enablement, and backlight control as separate concerns. Keep touch targets visible on the lower LCD. Document any check that requires an intact dual-screen device.

## General build workflow

Start with the legacy devkitPro Docker image from the [GimliDS build baseline](../docs/emulators/gimlids.md#legacy-build-and-repeatability). The baseline records devkitARM `r65-1` and libnds `1.8.3-1` for this image. Use the digest to select the same image for each initial experiment.

Once an experiment has a Makefile, change into its directory on a Linux host with Docker and run the following. The container runs with the host UID and GID so the build outputs belong to the local user.

```bash
docker run --rm \
  --user "$(id -u):$(id -g)" \
  -e HOME=/tmp \
  -v "$PWD:/src" \
  -w /src \
  devkitpro/devkitarm@sha256:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a \
  sh -c 'make clean && make -j1'
```

Each experiment's README should name its `.nds` output. Record that file's SHA-256 with `sha256sum` before copying it to the SD card and launching it on the device. When adding an experiment, include ignore rules for its generated files and directories, including `.nds` and `.elf` outputs, objects, and converted assets.

Modern devkitPro/libnds and BlocksDS compatibility are candidates for separate future experiments. Use the same observable checks when comparing toolchains, and record any build, API or runtime differences. [libnds 2.0 release notes](https://github.com/devkitPro/libnds/releases/tag/v2.0.0), [BlocksDS documentation](https://blocksds.skylyrac.net/docs/)

## Hardware test records

Write reproducible steps and the expected result before testing. In each experiment's README, record the test date, build revision, image digest, `.nds` hash, console model, Macro or dual-screen configuration, and launcher version. Record the observed result and mark each check **Pass**, **Fail**, **Partial** or **Not tested**. Keep host and emulator checks separate from physical-device observations.

| Planned hardware check | Expected result | Actual result |
| --- | --- | --- |
| Launch `01-hello-nds` on a Macro device. | The greeting is readable on the lower LCD. | Not tested. |

## References

- [GBATEK Nintendo DS reference](https://problemkaputt.de/gbatek.htm#ndsreference) covers memory maps, video, audio and peripherals. It also includes DSi-specific hardware information.
- [libnds v1.8.3 source and headers](https://github.com/devkitPro/libnds/tree/v1.8.3) are the SDK reference for the initial toolchain.
- [devkitPro Nintendo DS examples](https://github.com/devkitPro/nds-examples) illustrate SDK usage. Check API calls and build requirements against the pinned SDK before using an example.
