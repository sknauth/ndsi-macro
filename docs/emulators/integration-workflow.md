# Emulator integration and verification

## Development and validation workflow

1. **Implementation.** Work within the current milestone on the appropriate topic or integration branch. Keep changes focused and preserve native behavior outside the agreed scope.
2. **Automated regression tests and native build.** Run the relevant regression suite and build the native artifact with the pinned toolchain. Record the test and build commands, tool versions, results and artifact SHA-256. A successful build establishes a test candidate. Hardware validation is pending at this stage.
3. **Commit and push the test candidate.** Commit and push the tested source to the agreed branch in each participating repository. Verify that the pushed revisions contain the exact build inputs. If those inputs change, rerun the tests and build before handing off the candidate. Record the revisions and the artifact hash together.
4. **Hardware validation.** Test the published candidate using the [hardware regression suite](../testing/hardware-regression.md). Select cases and variants proportionate to the changes and affected behavior. Verify the artifact against the recorded SHA-256. In the milestone report record the device, configuration, selected test IDs and outcomes, including untested or inapplicable cases. Hardware validation applies to the tested artifact and the recorded scope.
5. **Joint architectural and implementation review.** Review the changes, trade-offs, regression coverage and hardware findings with the project owner. Publish corrections as additional commits on the appropriate branch. Run the relevant tests and build again, record the replacement candidate, and repeat affected hardware checks before concluding the review.
6. **Milestone completion.** Close the milestone after the joint review and agreement on the acceptance results. Update the roadmap and milestone report with the accepted revisions, artifact hash, known limitations and any explicitly deferred checks.

### Cross-repository build records

Use the milestone report or a linked build record to identify each source repository, its branch and its full commit SHA. Include the emulator, the project or `libmacro` checkout, and any other repositories used to build the artifact. Record the test-suite revision if it differs from those build inputs. Tie those revisions to the artifact filename and SHA-256, the build environment and the verification results. Keep earlier candidate records available so hardware findings remain attributable after a correction.

## Branch maintenance

- Keep each emulator fork's default branch (`main` or `master`) an upstream-only mirror. Fetch from `upstream` and use `git merge --ff-only upstream/<default-branch>` on the mirror branch. If it has diverged, investigate before changing its history. Update the published mirror only with the project owner's authorization.
- Keep project changes on focused topic branches. For an upstream update, create a dedicated integration branch from the current project branch and merge in the new upstream revision. Review the resulting diff against upstream and resolve conflicts at the emulator's integration points. After verification, merge the result into the project branch through the normal review process. Preserve published commits with merges and avoid rebasing or force-pushing published branches.
- Record the upstream base and keep earlier tested and validated revisions accessible. Add follow-up commits for corrections and preserve published history. GimliDS M2a's validated revision is `722699beebf1c42698558d5abe863287807d4e66` on `m2/native-macro`.
- Put new behavior in focused modules. Keep emulator-specific adapters local and connect them through the smallest practical changes to native input, display and lifecycle code. Check the upstream-facing diff after each update for unnecessary changes to the native core, timing-sensitive paths and build files.
- Keep generally useful upstream fixes in focused commits where practical. Submitting them is optional and requires project-owner approval. Local integration can proceed independently of upstream acceptance.

## Reproducible verification

Run the current regression tests against the integration checkout, build with the target emulator's pinned toolchain and record device checks where they apply. Preserve test sources and fixtures in version control. Compile the same production modules used by the target build where practical and keep host substitutes at SDK or hardware boundaries. Record the command, source revision, compiler or SDK versions and results. For native builds, also record the artifact hash.

GimliDS provides two commands that can be used as separate future GitHub Actions jobs.

- **Host regression suite.** Check out the project and the selected GimliDS revision into sibling directories, then run `python3 tests/gimlids-m2b/run.py ../GimliDS` from the project checkout. This runs the M2a tests and the M2b quit cases. Use `tests/gimlids-m2a/run.py` for the validated M2a revision. Both runners report failures through their exit status and build in a temporary directory. See the [M2b dependencies and coverage](gimlids-m2b.md#host-regression-tests).
- **Native build.** Check out the selected GimliDS revision in an isolated build directory and run the [pinned legacy Docker build](gimlids.md#legacy-build-and-repeatability). The upstream Makefile overwrites `GimliDS.nds` in that directory. A future job can retain the NDS, build log and SHA-256 as artifacts. Other emulators need their own pinned toolchains and existing native build entry points.

For M3a and later, supply the matching `ndsi-macro/libmacro` source tree to both jobs. Use `--libmacro libmacro` for the host runner and place the project checkout beside GimliDS or set `LIBMACRO_DIR` explicitly for the native build. The [M3a build command](gimlids-m3a.md#native-build) shows the separate read-only Docker mount.

Keep the [hardware regression suite](../testing/hardware-regression.md) current by updating relevant procedures when behavior changes and assigning new IDs to materially different checks. Keep individual runs in milestone reports and refer back to the catalog by test ID. Historical aggregate results retain the scope and granularity originally reported.

### StellaDS ARM9 stack budget

Run the [stack-budget check](stellads-m3d1c.md#corrected-candidate-verification) as part of native verification for every future StellaDS project build. Generate the disassembly and symbol listing from that build's linked ARM9 ELF with its pinned toolchain. Record the result and minimum measured headroom alongside the other build metrics before publishing the candidate.

The accepted M3d.1 build leaves only 56 bytes on the deepest reviewed internal-SD snapshot creation path. If compiler output, the memory layout or storage call chains change, review the affected paths and update the regression check as needed. Resolve a failed check before publishing the candidate. Keep the scope of the static measurement tied to the reviewed paths and storage backend. [Accepted build and stack assessment](stellads-m3d1c.md#snapshot-creation-stack-margin)
