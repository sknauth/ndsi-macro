# 01 — Hello NDS

This experiment introduces text output on the lower LCD and uses a new press of START to exit the main loop. The original greeting was `Hello NDS!`. The source now prints `Hello Macro!` after the project owner completed the guided exercise. The experiment uses only the Nintendo DS SDK and builds independently of the other experiments.

## How it works

- The ARM9 executable starts in the SDK runtime startup code, which initializes the runtime and then calls `main(void)`. The SDK supplies the ARM7 executable for the `.nds` package.
- `lcdMainOnTop()` routes the main graphics engine to the physical upper LCD, which puts the sub engine on the lower LCD. This sets the routing explicitly even if the launcher left the screens swapped. Backlight control is separate from routing. [libnds display routing](https://raw.githubusercontent.com/devkitPro/libnds/v1.8.3/include/nds/system.h)
- `consoleDemoInit()` sets up a tiled text background on the sub engine and maps VRAM bank C for the font and tile map. `printf()` writes the greeting to standard output, which libnds directs to the console. The tile map retains the text after the single call. [libnds console implementation](https://github.com/devkitPro/libnds/blob/master/source/arm9/console.c)
- `swiWaitForVBlank()` waits for the VBlank interrupt at the start of the interval between visible frames. Waiting once per iteration paces the loop to the display refresh. [libnds VBlank API](https://raw.githubusercontent.com/devkitPro/libnds/v1.8.3/include/nds/interrupts.h), [GBATEK Nintendo DS reference](https://problemkaputt.de/gbatek.htm#ndsreference)
- `scanKeys()` samples the buttons once per iteration. `keysDown()` returns a bit mask of buttons newly pressed since the previous scan. The bitwise `& KEY_START` tests the START bit, so a newly pressed START also works when other buttons are held. [libnds input API](https://raw.githubusercontent.com/devkitPro/libnds/v1.8.3/include/nds/arm9/input.h)
- `break` leaves the loop and `return 0` ends `main`. The SDK and launch environment determine where control goes next.

The greeting and the exit control are usable with only the lower LCD and physical buttons. The experiment leaves backlight policy to the launch environment.

## Build

From a Linux host with Docker, change to `experiments/01-hello-nds/` and run the [pinned legacy Docker command](../README.md#general-build-workflow). The command runs `make clean && make -j1` inside the container with this directory mounted as `/src`. To build directly with the matching SDK already installed, set `DEVKITPRO` and `DEVKITARM` to the SDK and compiler directories, then run `make clean && make -j1` here.

The devkitPro ARM9 template Makefile comes from the pinned legacy image. `TARGET` sets the output name consistently inside and outside the container. The Makefile compiles `source/main.c` into `build/`, links `01-hello-nds.elf` using `ds_arm9.specs` and `libnds9`, and packages `01-hello-nds.nds`. The SDK rules supply `libnds/default.elf` implicitly as the ARM7 executable. The project's earlier template check produced byte-identical `.nds` files with the implicit default and with that same ARM7 executable specified explicitly.

Run `sha256sum 01-hello-nds.nds` and record the hash before copying the file to the console's SD card. Launch it through your homebrew launcher.

## Build and hardware results

The project owner tested both builds on 2026-12-13 using a Nintendo DSi XL Macro. The test environment included TWiLight Menu++ v27.25.1 and nds-bootstrap v2.17.0. The toolchain was devkitARM `r65-1` with libnds `1.8.3-1`.

| Build | SHA-256 of `01-hello-nds.nds` | Confirmed result on the DSi XL Macro |
| --- | --- | --- |
| Initial build | `de77cc754d6d5adfd6d36c48784623ae810233e4a2942eab68d0754d47e4b968` | The build succeeded and displayed `Hello NDS!`. |
| Guided exercise rebuild | `01c1298bfdc6c525655104d08587ece0246dc38000e303de4900d29616161699` | The project owner manually changed the greeting to `Hello Macro!`, rebuilt successfully and confirmed the updated greeting on hardware. |

| Additional check | Expected result | Status |
| --- | --- | --- |
| Launch the experiment on an intact dual-screen device. | The greeting appears on the lower LCD only. | Outstanding. |
| Press and release A, then press START. | A leaves the greeting visible. START exits the main loop. Record what the launcher or console shows afterward. | Individual results for A, START and post-exit behavior were not reported. |

For each run, record the date, source revision, Docker image digest, `.nds` hash, console model, screen configuration, launcher version and observed results.

## Guided exercise

To repeat the original exercise, start from the `Hello NDS!` greeting in your working copy.

1. Change the string passed to `printf()` to `Hello Macro!\n`. Keep the newline escape at the end.
2. Predict which LCD will show the new message and which button will exit. Rebuild, record the new hash and launch the updated `.nds` file.
3. Check that the lower LCD shows `Hello Macro!` and that START still exits. Identify the two calls that determine where the text goes.
