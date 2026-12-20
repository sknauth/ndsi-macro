# M3d.1c — Hardware regression investigation

The owner stopped acceptance on Nintendo DSi XL Macro. The comparison uses the [accepted M3d.1b build](stellads-m3d1b.md#published-candidate-and-resources) and the [published M3d.1c build](stellads-m3d1c.md#published-candidate-and-resources), with StellaDS sources `0c41492` and `89a993f` and the same libmacro revision `4510538`.

## Device observations

| Check | Result |
| --- | --- |
| `HWR-STL-05` | Quick Menu Reset reset the Beamrider score. Audio was then lost and fire appeared continuously asserted. |
| `HWR-STL-06` | Emulator Menu displayed the native Atari control panel. L+R+A returned to gameplay without audio. A later swap could freeze the emulator with `SNAPSHOT` displayed. The held Quit chord and short power-button press did not respond. A complete device restart was required. |

The owner suspended the remaining M3d.1c checks on the original candidate, including the same-build snapshot round trip and direct-launch path. The later corrected candidate received a separate hardware run.

## Confirmed ARM9 stack-budget regression

M3d.1c checks whether the matching `.sav` is a regular file each time Quick Menu computes availability, including when the user eventually selects Reset or Emulator Menu. The accepted M3d.1b menu performs no filesystem lookup for availability. The generated M3d.1c `RunQuickMenu()` reserves **1,136 bytes** for its frame, including the OAM backup. The nested `SaveStateAvailable(true)` uses `stat()` while that frame is live. Both ELFs place `__sp_usr` at `0x02ff3d00` and `__dtcm_end` at `0x02ff32c0`, leaving **2,624 bytes**. The startup code loads the foreground stack from `__sp_usr`.

For the linked internal-SD cache-miss path through `_FAT_stat_r`, FAT directory iteration and `sdio_ReadSectors`, the actual generated stack adjustments total at least **2,664 bytes** down to FIFO allocation. That is **40 bytes past the DTCM data boundary**, reaching `0x02ff3298`. The affected range includes `aptr` and `bptr`, the audio sample write pointers, along with `bHaltEmulation`, the display-frame counter and adjacent audio state. The particular backend, cache state and runtime writes on the reported device were not captured. The binary therefore establishes a real reachable stack-budget violation and a plausible mechanism for the audio failure. Attribution of the reported fire and screenshot behavior to that same violation remains open.

Use the pinned `arm-none-eabi-objdump -Cd` and `arm-none-eabi-nm -nC` on the preserved candidate `arm9/StellaDS.elf`, then run `python3 tests/stellads-m3d1a/arm9-stack.py --original arm9.dis arm9.sym`. The [diagnostic](../../tests/stellads-m3d1a/arm9-stack.py) reports the reviewed path and intentionally exits with failure for the published M3d.1c ELF. It checks this concrete path rather than estimating all possible storage-driver depths.

## Comparison of the other paths

- **Audio and foreground return.** The source and generated code for Reset and Emulator Menu reach the same channel-1 volume-127 send and `irqEnable(IRQ_TIMER2)` epilogue used after an active pause. The permanent mute branch still requires accepted Quit. Neither native action reconfigures Timer 2. ARM7 is byte-identical. The stream sample buffer moved from `0x022337d4` to `0x02233bd4`; startup still supplies its linked address to ARM7. The TIA write pointers sit at `0x02ff32bc` and `0x02ff32b8` in both builds. A volume restore and IRQ enable can execute with damaged sample pointers. The mock verifies the ownership and command sequence. Device register and FIFO state at the failure remain unobserved.
- **Keys and guest input.** `keysCurrent()` reads live ARM9 key registers plus the ARM7 input sample. The modal release gate still applies and the adapter samples held keys after native dispatch. The added host cases inject A and touch during Reset and panel handoff, check that they stay gated, then verify a fresh A passes. The native joystick loop recomputes fire on each normal gameplay iteration. The host cases reproduce no persistent fire with intact state and regular foreground return. They do not model corruption or a stalled native foreground.
- **Screenshot trigger and capture.** The native screenshot branch is byte-for-byte identical in source across M3d.1b and M3d.1c. The added host case runs the production counter and shows that L+R+A alone cannot request a screenshot. It also reproduces the inherited accumulation of L+R+Y samples while a shoulder stays held, so a later Y sample can complete an earlier partial sequence. Real Y input or corrupted state was not observed on device. `SNAPSHOT` is painted before entering the synchronous screenshot function. The native function can wait indefinitely for display capture or block on storage. The caption does not distinguish those sites. The normal Quick Menu path restores VRAM E to LCDC before guest input dispatch. The native screenshot subsequently uses capture bank D and the LCDC backup starting at E. No overlap is evident in the normal sequence, and the reported device's DMA and capture registers were not captured. The held Quit request requires foreground dispatch, so a blocked foreground can leave it unserviced. The power-button symptom remains unlocalized.

## Implemented correction

The adapter computes snapshot availability before acquiring the overlay lease and keeps it for that menu session. Reopening the menu refreshes the snapshot actions. Quit still checks SaveKey at each request. A separate non-inlined selector owns the OAM backup and both VRAM E pages. It returns after restoring the overlay resources. The foreground dispatcher then runs the selected native action. Its audio pause and quit-shortcut suspension continue across selection and dispatch. Reset confirmation and Quit retry remain within the selector. The existing physical-key sampling and release gate continue across the handoff.

The first revised ELF also showed that keeping the directory `stat` buffer live during libfat's `mkdir` left too little room for first-save directory creation. A non-inlined helper now finishes the directory lookup before `mkdir` begins. The path, directory selection rules and native serializer are unchanged. ARM7, the emulation core and the native screenshot code are unchanged.

The optimized linked binary allocates **32 bytes** in `RunQuickMenu()` and **1,128 bytes** in the separate overlay selector. Snapshot availability ran 40 bytes beyond the foreground stack boundary in the original binary on the reproduced SD cache-miss path. The corrected binary leaves **1,064 bytes** available on that same path. The deepest reviewed path is creation of a new snapshot file and leaves **56 bytes**. The first failing binary also fails the new host assertion that the availability probe runs with the overlay bank still mapped to LCDC. The corrected binary passes that check and the stack-budget check. See the [stack verification table and command](stellads-m3d1c.md#corrected-candidate-verification).

## Corrected candidate hardware outcome

On Nintendo DSi XL Macro, the project owner reported that both Beamrider retests, `HWR-STL-05` and `HWR-STL-06`, passed with `StellaDS-M3d1c2-native-actions.nds`. The remaining agreed checklist also passed after those retests. The original stack violation is confirmed by disassembly. Runtime state from the original failure remains unavailable, so attribution of each original symptom to the violation remains unresolved. [Hardware acceptance](stellads-m3d1c.md#hardware-acceptance) · [Review of the remaining stack margin](stellads-m3d1c.md#snapshot-creation-stack-margin)

If the symptoms recur, the original diagnostic targets are Timer 2 enable and IRQ state, TIA sample pointers, raw versus filtered keys, and the screenshot stages around FAT open, capture completion and writes.
