# Emulator integration and verification

## Branch maintenance

- Keep each emulator fork's default branch (`main` or `master`) an upstream-only mirror. Fetch from `upstream` and use `git merge --ff-only upstream/<default-branch>` on the mirror branch. If it has diverged, investigate before changing its history. Update the published mirror only with the project owner's authorization.
- Keep project changes on focused topic branches. For an upstream update, create a dedicated integration branch from the current project branch and merge in the new upstream revision. Review the resulting diff against upstream and resolve conflicts at the emulator's integration points. After verification, merge the result into the project branch through the normal review process. Preserve published commits with merges and avoid rebasing or force-pushing published branches.
- Record the upstream revision, the tested integration revision and the verification results. Keep earlier validated revisions available so their builds and results remain traceable. GimliDS M2a's validated revision is `722699beebf1c42698558d5abe863287807d4e66` on `m2/native-macro`.
- Put new behavior in focused modules. Keep emulator-specific adapters local and connect them through the smallest practical changes to native input, display and lifecycle code. Check the upstream-facing diff after each update for unnecessary changes to the native core, timing-sensitive paths and build files.
- Keep generally useful upstream fixes in focused commits where practical. Submitting them is optional and requires project-owner approval. Local integration can proceed independently of upstream acceptance.

## Reproducible verification

Run the current regression tests against the integration checkout, build with the target emulator's pinned toolchain and record device checks where they apply. Preserve test sources and fixtures in version control. Compile the same production modules used by the target build where practical and keep host substitutes at SDK or hardware boundaries. Record the command, source revision, compiler or SDK versions and results. For native builds, also record the artifact hash.

GimliDS provides two commands that can be used as separate future GitHub Actions jobs.

- **Host regression suite.** Check out the project and the selected GimliDS revision into sibling directories, then run `python3 tests/gimlids-m2b/run.py ../GimliDS` from the project checkout. This runs the M2a tests and the M2b quit cases. Use `tests/gimlids-m2a/run.py` for the validated M2a revision. Both runners report failures through their exit status and build in a temporary directory. See the [M2b dependencies and coverage](gimlids-m2b.md#host-regression-tests).
- **Native build.** Check out the selected GimliDS revision in an isolated build directory and run the [pinned legacy Docker build](gimlids.md#legacy-build-and-repeatability). The upstream Makefile overwrites `GimliDS.nds` in that directory. A future job can retain the NDS, build log and SHA-256 as artifacts. Other emulators need their own pinned toolchains and existing native build entry points.

Keep physical-device results tied to the build revision and artifact hash. The [M2a hardware procedure](gimlids-m2.md#hardware-regression-procedure) covers device behavior such as LCD routing, touch, FAT volume selection and launcher handoff.
