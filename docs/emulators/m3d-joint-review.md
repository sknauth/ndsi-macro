# M3d final joint review

The project owner granted final joint approval. M3d.2d and overall M3d are complete for the accepted Nintendo DSi XL Macro scope.

## Joint approval and closure

| Decision | Evidence for the agreed Macro scope |
| --- | --- |
| M3d.2d closed | All agreed GameYob hardware tests passed on `GameYob-M3d2d-full-quick-menu.nds`, revision `38d7b86b7d9c81f76814628f1ccbd9ac580d82e0`. The final review verified the exact local artifact and checked Reset, native menu handoff, resource ownership and restoration. [M3d.2d acceptance and review](gameyob-m3d2d.md#hardware-acceptance) |
| Overall M3d closed for the agreed Macro scope | StellaDS completed M3d.1 on `StellaDS-M3d1c2-native-actions.nds`, revision `02f0e26abeec7683dc7db68b50e265187910027a`. GameYob completed the agreed Macro hardware testing from the accepted hotfix baseline through the full Quick Menu. Both adapters passed the regression reruns with the shared libmacro tree. [StellaDS acceptance and review](stellads-m3d1c.md#hardware-acceptance) · [GameYob milestone record](../../ROADMAP.md#m3d2--gameyob-integration) |

## Architecture across the integrations

- **Shared frontend policy.** GimliDS established the libmacro pattern. StellaDS and GameYob reuse shared preferences, menu actions, confirmation and Quit policy. The adapters own the emulator-specific input arbitration, display transitions, audio and storage. [GimliDS shared menu](gimlids-m3b.md) · [StellaDS final review](stellads-m3d1c.md#architecture-and-code-review) · [GameYob final review](gameyob-m3d2d.md#final-architecture-and-code-review)
- **Native action ownership.** StellaDS retains its Atari reset pulse, touch panel and ROM-relative snapshot paths. GameYob uses the native deferred reset, Menu/Pause flow and selected state slot. Both release shared overlay ownership before invoking native snapshot I/O or native menu handoff. Quit readiness and SRAM or SaveKey behavior stay with the native adapter. [StellaDS native actions](stellads-m3d1c.md#architecture-and-code-review) · [GameYob Quit and snapshot boundary](gameyob-m3d2c.md#final-architecture-and-code-review)
- **Evidence.** The GameYob candidate matched its recorded hash and both pinned builds. Its 36 adapter cases and native snapshot I/O case passed again, as did the earlier GameYob runner variants, both GimliDS/libmacro suites, and the 26 StellaDS adapter cases and native snapshot-path case. The archived StellaDS linked-build stack check passed again with a 56-byte minimum margin on the reviewed internal-SD snapshot creation path. [GameYob build and verification](gameyob-m3d2d.md#reproducible-local-build) · [StellaDS linked check](stellads-m3d1c.md#snapshot-creation-stack-margin)

## Constraints carried forward

- **Hardware validation.** Intact dual-screen routing and upper-backlight coverage remain open. StellaDS also retains its detailed PAL/NTSC timing and halt-preservation variants, induced storage errors and dedicated SaveKey persistence checks. The GameYob hardware report covers the agreed Macro variants in aggregate. [StellaDS hardware deferrals](stellads-m3d1c.md#hardware-acceptance) · [GameYob hardware scope](gameyob-m3d2d.md#hardware-acceptance)
- **Native limitations.** StellaDS retains its native snapshot and SaveKey constraints and the linked ARM9 stack-budget check for future builds. GameYob retains in-place snapshot loading, direct overwrites, limited payload validation and limited SRAM write status. The GameYob native sound FIFO is asynchronous and its runtime stack high-water remains unmeasured. [StellaDS limitations](stellads-m3d1c.md#native-limitations-and-deferrals) · [SaveKey deferrals](stellads-m3d1b.md#savekey-boundary-and-deferrals) · [GameYob native review](gameyob-m3d2c.md#final-architecture-and-code-review)
- **Distribution and portability.** StellaDS retains its existing corresponding-source and notice obligations. The GameYob candidate and integration source remain local under the existing EZ-Flash and NiFi prerequisites. SDK independence still requires separate BlocksDS validation. [StellaDS publication record](stellads-m3d1c.md#corrected-candidate-and-resources) · [GameYob redistribution prerequisites](gameyob.md#redistribution-prerequisites-for-this-revision) · [Roadmap](../../ROADMAP.md#m3d2--gameyob-integration)
- **M4.** The backlog retains GameYob’s L-before-R observation and the evaluation of order-independent arbitration with native button functions preserved. M4 remains queued. [M4 backlog](../../ROADMAP.md#m4--consistent-in-game-experience)
