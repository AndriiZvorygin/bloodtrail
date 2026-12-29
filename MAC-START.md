# BLOOD TRAIL on a Mac: what to do here

For Claude on the Mac. Answer the user in **Russian**. The app and the README are English.

BLOOD TRAIL is a small open-source CCleaner alternative written in Blood. It shows what apps do: memory, CPU, servers they talk to, junk, startup. The Windows version works. The Mac layer (`macos/`) was written on a Windows PC: it type-checks for `aarch64-apple-darwin` and its logic passes tests against a made-up Mac (`macos/tools/fake.c`). **`macos/mac.m` has never been compiled, and nothing has run on a real Mac.**

## The user's rules
- No delete code in this version. No admin rights, no telemetry, no network requests.
- Never read or list passwords, cookies or browser history.
- If a value can't be read, show "unknown", never 0. No fake data in the real app.
- Check that each cache folder exists on this Mac before listing it.
- Never copy code or rules from other cleaners.
- Compare the numbers with the system's own tools and show the user every mismatch.
- The app must stay light: measure its own CPU and memory and tell the user the numbers.
- Ask before installing anything. Publish nothing without a clear yes.
- Closing programs: test only on programs you started yourself. Never quit or kill the user's programs.
- Switching startup: test only on a launch agent you made for the test, and remove it afterwards.

## Layout
- `shared/`: screens, grouping, closing, text report. `windows/`, `macos/`: the system layer of each. Both have the same modules: `sys`, `rules`, `uses`, `junk`, `startup`.
- A change in `shared/` must also work on Windows. List such changes for the user, so they can be checked there.
- `bash macos/build.sh test` checks and tests. `bash macos/build.sh release` makes `out/macos/dist/BloodTrail.app`, `bt` and a zip.

## Steps
1. Look at the machine: `uname -m`, `sw_vers`, `xcode-select -p`, `blood --version`. Needed: Apple silicon, Xcode, Blood 0.0.25 (the version this was written with, https://blood-lang.org). If something is missing, ask the user before installing it.
2. `bash macos/build.sh test`, then `release`. Fix what doesn't compile, mainly in `macos/mac.m`.
3. `out/macos/dist/bt`: does the report make sense? Then `bash macos/tools/verify.sh`, and explain each mismatch.
4. Open the app and look at every tab. Compare with Activity Monitor. Take screenshots for yourself.
5. Close test programs: one that quits, one that refuses, one without a window (FORCE STOP).
6. Switch a test launch agent off and on. Check with `launchctl print-disabled gui/$(id -u)`.
7. Measure: app size, time until the window is there, own memory and CPU.
8. Tell the user what works, what doesn't and the numbers. Hand back the changed files.

## Look closely at these
- **CPU per process:** `proc_pid_rusage` is taken to count in mach ticks and is converted. On Apple silicon a mistake here is a factor of about 41.7. Compare with Activity Monitor.
- **Grouping:** Safari's page processes should join Safari through `responsibility_get_pid_responsible_for_pid`, which is not documented. If it is missing, they fall under "macOS and other".
- **Memory:** ours is the footprint, the same as Activity Monitor's Memory column. All apps can add up to more than "in use"; then "macOS and other" says unknown.
- **Permission prompts:** the app must not cause any. If one appears, find the folder and leave it out. The Trash is expected to be unknown without Full Disk Access.
- **Fonts:** Impact and Menlo come with macOS. The text must not run out of its columns (`MONO_FIT`, `MONO_UP` in `macos/sys.blood`).
- **Startup:** login items from System Settings cannot be read without admin rights. Is that said clearly enough on the screen?
- **Microphone:** only "in use now", from macOS 14.2. No history, and nothing about the camera: both say unknown.
- **Own cost:** `connections()` takes a second list of processes on every sample. If that is slow, pass the first one in.
- Cmd+Q, Cmd+W, resizing, full screen, a Retina display, and light or dark system style.
