![BLOOD TRAIL. See what your apps do behind your back.](docs/cover.png)

# BLOOD TRAIL

A CCleaner alternative that also shows what your apps do behind your back. Built from scratch in [Blood](https://blood-lang.org), for Windows, Mac and Linux (beta). Unofficial.

**[Download](../../releases)** · [What it shows](#what-it-shows) · [What it never does](#what-it-never-does) · [What it can't see](#what-it-cant-see) · [Build it yourself](#build-it-yourself)

![The TRAIL screen: 38 servers, and which apps are talking to them](docs/trail.png)

**It finds junk but doesn't delete it yet.** Cleaning comes in the next release.

The pictures here use made-up apps and addresses. The real app shows only what it reads from your computer, and says "unknown" when it can't read something.

## What it shows

- **TRAIL**: which apps use your memory and CPU, how many servers each one is connected to, and when it last used the microphone and camera. Click an app to see the server addresses.
- **TASKS**: every app with its processes grouped together. Sort them, open the app's page, or close it.
- **JUNK**: temp files, browser and Discord caches, the recycle bin, plus shader caches on Windows and developer caches on Mac and Linux. You see the size and the folder.
- **STARTUP**: what starts when you sign in. Click an item to switch it off or on.

| | |
|---|---|
| ![One app and the servers it talks to](docs/app.png) | ![All apps in a table](docs/tasks.png) |
| ![Junk by kind](docs/junk.png) | ![Apps that start by themselves](docs/startup.png) |

## What it never does

- It doesn't delete files.
- It doesn't make network requests, and there is no telemetry.
- It doesn't ask for admin rights.
- It doesn't read passwords, cookies or browser history.

It changes something only when you click and confirm: closing an app, or switching a startup item.

![The question before an app is closed](docs/close.png)

## Install

Download the file for your system from [Releases](../../releases).

**Windows** (tested on Windows 11): run `BloodTrail.exe`. There is nothing to install. The file is not signed, so SmartScreen may stop it: choose *More info*, then *Run anyway*.

**Mac** (macOS 15 or newer, Apple silicon and Intel): unzip and open `BloodTrail.app`. It is not notarized, so macOS blocks it the first time: go to *System Settings > Privacy & Security* and choose *Open Anyway*. It was tried by hand on an Intel MacBook Pro. On Apple silicon it has only run on GitHub's test machines, so treat that one as a beta.

**Linux, beta** (64-bit Intel or AMD, Ubuntu 24.04 or a system as new): unpack `BloodTrail-linux-x86_64.tar.gz` and run `./BloodTrail` in the folder. Keep the files together: the fonts and the drawing library lie beside the program. It needs a Vulkan driver, which current desktops have. It has only run on GitHub's test machines, which have no graphics card, so [tell me](../../issues) how it works on yours.

## How light it is

| | Windows 11 | Mac, Apple silicon | Mac, Intel | Linux |
|---|---|---|---|---|
| Download | 1.8 MB | 1.9 MB | the same file | 4 MB |
| Its own memory | 87 MB | 47 MB | 42 to 52 MB | 72 MB |

On Windows the very first launch takes about 98 MB, later ones 87 MB. With the window open and idle, it used between 0 and 1% of one CPU core on Windows, and about 2% on an Intel Mac with 418 processes; the more processes you run, the more it has to read. While the window is hidden or minimised, it looks ten times less often: 0.2% on the same Mac. Memory is private memory on Windows and the footprint on Mac. On Linux it is the program's own memory without shared files; a graphics driver may add to it.

The Mac figures come from GitHub's test machines, which have no Retina screen. On a Retina screen the window has four times as many pixels, and [one MacBook Pro measured 175 to 247 MB](https://github.com/YAN-XBT/bloodtrail/issues/4), most of it graphics memory.

## What it can't see

- Only TCP connections are counted, not UDP. That leaves out QUIC, which browsers use a lot.
- Windows: services and scheduled tasks are not listed. Startup items for all users are shown, but switching them needs admin rights, so it can't.
- Mac: servers are shown only for your own programs. Login items from System Settings are not listed. The microphone shows only "in use now", from macOS 14.2, and camera use is unknown.
- Mac: startup items that run on a schedule or watch a folder are listed and marked. Those that only wait to be asked are not.
- Mac: the Trash may show as unknown, because macOS protects it.
- Linux: the owner of a connection is known only for your own programs. Microphone and camera show only "in use now", and the microphone needs `pactl`, which most desktops have.
- Linux: system services are not listed, only autostart files and the services and timers in your own folders.
- Linux: under Wayland a program can't ask another one's window to close, so it offers to stop the program instead.

## Build it yourself

You need [Blood](https://blood-lang.org) 0.0.25 and Bash (Git Bash on Windows).

```bash
bash windows/build.sh test      # check and test
bash windows/build.sh release   # out/windows/dist/BloodTrail.exe

bash macos/build.sh test        # also runs on a Windows PC, against a made-up Mac
bash macos/build.sh release     # out/macos/dist, needs a Mac with Apple silicon and Xcode

bash linux/build.sh test
bash linux/build.sh release     # out/linux/dist, see .github/workflows/linux.yml for the packages it needs
```

`bt` (`bt.exe` on Windows) is built next to the app and prints the same report as text.

To compare the numbers with your system's own tools:

```bash
powershell -ExecutionPolicy Bypass -File windows/tools/verify.ps1 -Exe out/windows/dist/bt.exe
bash macos/tools/verify.sh
bash linux/tools/verify.sh
```

The code for the screens is in `shared/`; `windows/`, `macos/` and `linux/` hold what each system needs. `demo/` builds the self-playing window used for the pictures.

## License

[MIT](LICENSE). The app contains parts of Blood, and the Linux download also contains wgpu-native and the fonts Anton and DejaVu Sans Mono; their notices are in [licenses](licenses). Not affiliated with CCleaner, and no CCleaner code was used.
