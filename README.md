# Head Tracking for Amnesia: The Dark Descent

![Amnesia: The Dark Descent running with this mod](https://raw.githubusercontent.com/itsloopyo/amnesia-the-dark-descent-headtracking/main/assets/readme-clip.gif)

An unofficial head tracking mod for Amnesia: The Dark Descent that moves the view with your head while your mouse or controller keeps aiming, driven by a webcam, phone, or any OpenTrack compatible tracker, with no VR headset required.

> [!IMPORTANT]
> **I’ve moved all my modding to [HeadStart](https://github.com/itsloopyo/headstart).**
>
> Got a webcam? You’re ready to look around corners and lean into turns. Install HeadStart once, turn on **Auto head tracking**, and launch your games as usual. HeadStart kicks in whenever you switch to a supported game.
>
> It’s free on Windows and Linux, works with OpenTrack too, and even lets you play some games in stereoscopic 3D or VR. [Get HeadStart and see which games are supported](https://github.com/itsloopyo/headstart#supported-games).

## Features

- **Decoupled look and aim** - head tracking moves the view; the mouse still controls where you turn and what you reach for
- **6DOF tracking** - yaw, pitch and roll plus positional lean, peek and duck
- **Works with any OpenTrack compatible tracker** - free options available for PC, iOS and Android

## Requirements

- [Amnesia: The Dark Descent](https://store.steampowered.com/app/57300/), on Steam or GOG.
- A tracking source that sends the OpenTrack UDP protocol on port 4242: a webcam through [OpenTrack](https://github.com/opentrack/opentrack/releases), a phone app, or a VR headset.
- Windows 10 or 11, 64-bit. The game is a 32-bit executable and the mod is built to match it.

## Installation

### Standalone Installer

1. Download the latest `AmnesiaHeadTracking-vX.Y.Z-installer.zip` from [Releases](https://github.com/itsloopyo/amnesia-the-dark-descent-headtracking/releases).
2. Extract it anywhere.
3. Double-click `install.cmd`.
4. Configure OpenTrack to output UDP to `127.0.0.1:4242`.
5. Launch the game.

The installer detects Steam and GOG installs on its own. If it cannot find
yours, point it at the folder holding `Amnesia.exe` in either of these ways:

```powershell
# Set the path in the environment
$env:AMNESIA_TDD_PATH = "D:\Games\Amnesia The Dark Descent"
.\install.cmd

# Or pass it straight to the installer
.\install.cmd "D:\Games\Amnesia The Dark Descent"
```

### Manual Installation

To place the files by hand, extract `AmnesiaHeadTracking-vX.Y.Z-nexus.zip` into
the game folder, next to `Amnesia.exe`. It holds the mod and its loader, plus
licence and readme files:

- `wininet.dll` - the ASI loader. Amnesia imports `wininet.dll`, so that is the
  slot the loader goes into. If another mod already installed a loader under
  that name, keep the one you have.
- `AmnesiaHeadTracking.asi` - the mod.

The mod creates its settings file, `CameraUnlock.ini`, next to `Amnesia.exe`
the first time it starts.

## Setting Up OpenTrack

The mod listens for pose data on UDP port `4242`, on every network interface.
One datagram is six little-endian 64-bit floats in the order
`x, y, z, yaw, pitch, roll`: position in centimeters, rotation in degrees, 48
bytes in total. Anything that sends that to that port drives the view.
OpenTrack's **UDP over network** output sends exactly this.

1. Install [OpenTrack](https://github.com/opentrack/opentrack/releases).
2. Pick a tracker under **Input**, using the notes below.
3. Set **Output** to **UDP over network**, host `127.0.0.1`, port `4242`.
4. Press **Start**. Tracking and the game can start in either order.

Centering is done in your tracker: OpenTrack's **Center** bind, the CENTER
button in a phone app, or SteamVR's reset.

### VR Headset Setup

1. Connect the headset to the PC over Air Link, Virtual Desktop, or a link cable.
2. Start SteamVR and confirm the headset is tracking.
3. In OpenTrack, set **Input** to the SteamVR tracker.
4. Leave **Output** on **UDP over network**, host `127.0.0.1`, port `4242`.

### Webcam Setup

OpenTrack ships a `neuralnet tracker` input that reads a plain webcam, with no
markers to wear and no IR hardware to buy. Select it under **Input**, pick your
camera in its settings, and use the output settings above. How well it tracks
depends on your camera and your lighting, so try it before buying anything.

### Phone App Setup

A phone app can reach the mod directly, with no OpenTrack on the PC, if the app
sends the OpenTrack UDP datagram described above. Not every phone tracker does,
so check yours for an OpenTrack or UDP output option first. Point it at this
PC's IP address (run `ipconfig` to find it) on port `4242`.

What decides direct-send against going through OpenTrack is how much filtering
the app does before the packet leaves the phone. The mod's smoothing is sized to
take the edge off a clean signal rather than to rescue a noisy one, so a raw or
lightly filtered feed sent direct will jitter. The test takes a moment: send
direct, hold your head still, and watch the view. If it drifts or shakes, point
the app at OpenTrack's **UDP over network** *input* on another port, say `5252`,
and let OpenTrack's filters and curves clean the feed up before its output
forwards to `127.0.0.1:4242`. Route it through OpenTrack anyway if you want its
curve mapping.

I made [Headcam](https://headcam.app) so decent tracking was free for anybody
with a phone already in their pocket. It filters on-device, so it can send
direct. Any app that filters enough noise works exactly the same way.

Anything arriving from outside `127.0.0.0/8` counts as a remote connection and
is smoothed with `RemoteSmoothing` rather than `LocalSmoothing`. That includes a
tracker on this very PC that sends to the machine's own LAN address, because the
mod reads the source address and not the machine.

## Controls

| Action | Nav key | Chord |
|--------|---------|-------|
| Toggle tracking | `End` | `Ctrl+Shift+Y` |
| Cycle mode (6DOF / rotation / position) | `Page Up` | `Ctrl+Shift+G` |

The two columns are the same actions bound twice. Use whichever your keyboard
has: the nav-cluster keys, or the chords on a tenkeyless or laptop layout
without them. Both are entries in the `ToggleKey` and `CycleTrackingModeKey`
lists in `CameraUnlock.ini`, so either can be rebound there.

The tracking mode you pick is saved to `CameraUnlock.ini` and comes back at the
next start. Toggling tracking with `End` lasts for the session only: the mod
starts with tracking on or off as `EnableOnStartup` says.

## Configuration

Apart from creating `CameraUnlock.ini` at startup when there is none, the mod writes to it only when a hotkey changes the tracking mode. Edit it with the game closed.

<!-- cameraunlock:config -->
The mod reads its settings from `CameraUnlock.ini` in the game folder, and creates the file when it starts and finds none. Edit it with any text editor.

A setting set to `default` takes its value from `Defaults.ini`, which every head tracking mod that keeps its settings in `CameraUnlock.ini` reads. Head tracking mods that keep their settings in another file do not read it. Writing a value in place of `default` changes that setting for this game only. When the mod saves a setting that a hotkey changed in game, it writes the new value in place of `default`, so that setting no longer follows `Defaults.ini` in this game until you set it to `default` again.

`Defaults.ini` is `%AppData%\CameraUnlock\Defaults.ini` on Windows; `$XDG_CONFIG_HOME/CameraUnlock/Defaults.ini` on Linux, or `~/.config/CameraUnlock/Defaults.ini` where `XDG_CONFIG_HOME` is not set, under Wine and Proton too; and `~/Library/Application Support/CameraUnlock/Defaults.ini` on macOS. The mod's log, where it writes one, names the file it read.

When the mod starts and finds no `Defaults.ini`, it creates one holding the built-in values, unless Windows runs the game as a packaged app. The mod never changes `Defaults.ini` after that. Edit it with any text editor.

The built-in value of each setting set to `default` below:

- `UdpPort=4242`
- `EnableOnStartup=true`
- `RotationEnabled=true`
- `LocalSmoothing=0.0`
- `RemoteSmoothing=0.15`
- `PositionEnabled=true`
- `PositionLimitX=0.3`
- `PositionLimitY=0.2`
- `PositionLimitYDown=0.2`
- `PositionLimitZ=0.4`
- `PositionLimitZBack=0.1`
- `ToggleKey=End, Ctrl+Shift+Y`
- `CycleTrackingModeKey=PageUp, Ctrl+Shift+G`

With every setting at its default, the file reads:

```ini
; Amnesia: The Dark Descent head tracking settings.
; Comments start with ; and go on their own line. Text after a value is part of the value.
; Hotkeys are key names such as End, PageUp or Ctrl+Shift+Y. Separate several with commas; leave empty for none.
; A setting set to default takes its value from Defaults.ini, which every head tracking mod
; that keeps its settings in CameraUnlock.ini reads: %AppData%\CameraUnlock\Defaults.ini on
; Windows, $XDG_CONFIG_HOME/CameraUnlock/Defaults.ini (normally ~/.config/CameraUnlock) on
; Linux, under Wine and Proton too, and ~/Library/Application Support/CameraUnlock/Defaults.ini
; on macOS. The log names the file it read. Write a value instead of default to change that
; setting for this game only.

[CameraUnlock]
; Written by the mod. Leave this section in place.
ConfigFormat=1

[Network]
; UDP port the mod receives tracker data on (OpenTrack protocol).
UdpPort=default

[General]
; true: head tracking is on when the game starts. ToggleKey turns it on and off.
EnableOnStartup=default
; true: turning your head turns the view.
; Tracking mode at startup, with PositionEnabled. The mode hotkey changes both.
RotationEnabled=default

[Smoothing]
; Smoothing when the tracker runs on this PC. 0 is the least, 1 the most.
LocalSmoothing=default
; Smoothing when the tracker is another device on the network, such as a phone.
; 0 is the least, 1 the most.
RemoteSmoothing=default

[Position]
; true: moving your head moves the view.
; Tracking mode at startup, with RotationEnabled. The mode hotkey changes both.
PositionEnabled=default
; How far, in metres, leaning left or right can move the view.
PositionLimitX=default
; How far, in metres, raising your head can move the view.
PositionLimitY=default
; How far, in metres, lowering your head can move the view.
PositionLimitYDown=default
; How far, in metres, leaning forward can move the view.
PositionLimitZ=default
; How far, in metres, leaning back can move the view.
PositionLimitZBack=default

[Hotkeys]
; Turns head tracking on and off.
ToggleKey=default
; Changes the tracking mode: rotation and position, rotation only, position only.
CycleTrackingModeKey=default
```
<!-- /cameraunlock:config -->

## Troubleshooting

**Mod not loading**

- Look for `HeadTracking.log` next to `Amnesia.exe`. If it is not there at all,
  the loader never ran: confirm `wininet.dll` is in the same folder as
  `Amnesia.exe`.
- The log records whether the camera hook installed. If it reports that a
  signature was not found, the mod stays dormant and the game runs unmodified.
- If the game will not start, remove `wininet.dll` to rule the mod out.

**No tracking response**

- Confirm OpenTrack's **Output** is **UDP over network**, host `127.0.0.1`,
  port `4242`, and that you pressed **Start**.
- Press `End`, or `Ctrl+Shift+Y`, in case tracking was toggled off.
- Tracking only applies during gameplay. The main menu, the inventory, the
  journal and load screens all keep drawing the map behind them, and the view
  stays put in every one of them.
- The log records the first pose that arrives, so it answers whether any tracker
  data reached the mod at all.

**Jittery or unstable tracking**

- Raise `RemoteSmoothing` in `CameraUnlock.ini` for a phone or another device
  on the network, or `LocalSmoothing` for a tracker running on this PC.
- A raw phone feed sent direct will jitter. Route it through OpenTrack so its
  filters and curves clean it up first.
- For a webcam, add light. The neuralnet tracker gets noisy in a dim room.

**Wrong rotation axis**

- Correct the axis in your tracker. OpenTrack's **Mapping** page inverts any
  axis, and the mod has no inversion or sensitivity settings of its own.

## Updating

Download the new release and run `install.cmd` again. `CameraUnlock.ini` is kept.

## Uninstalling

Run `uninstall.cmd`. This removes the mod files and leaves `CameraUnlock.ini`,
and `HeadTracking.ini` from earlier versions, in place. The ASI loader is
removed only if this mod's installer put it there. Use `uninstall.cmd /force`
to remove it anyway.

## Building from Source

Requires Visual Studio 2022 with the C++ x86 toolset, CMake, and
[pixi](https://pixi.sh).

```powershell
git clone --recursive https://github.com/itsloopyo/amnesia-the-dark-descent-headtracking
cd amnesia-the-dark-descent-headtracking
pixi run update-deps     # vendor the x86 ASI loader
pixi run build-release
pixi run package         # build both release ZIPs
```

## Community & Support

- Discord: [Loop's Head Tracking Hangout](https://discord.com/invite/dxyZdyFNT9) - setup help, bug reports, and new-release announcements
- [Headcam](https://headcam.app) - free app that turns your iPhone or Android phone into the head tracker

## License

MIT License - see [LICENSE](LICENSE) for details. Bundled third-party components
keep their own licenses, reproduced in full in
[THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md), which ships in both release
ZIPs.

## Credits

- [Frictional Games](https://frictionalgames.com) - Amnesia: The Dark Descent and the HPL2 engine.
- [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) by ThirteenAG - loads the mod into the game.
- [OpenTrack](https://github.com/opentrack/opentrack) - the tracking protocol this mod speaks.
- [MinHook](https://github.com/TsudaKageyu/minhook) by Tsuda Kageyu, with the Hacker Disassembler Engine by Vyacheslav Patkov - function hooking.
- CameraUnlock Core - the shared head-tracking library behind these mods.

## Disclaimer

This mod is not affiliated with, endorsed by, or supported by Frictional Games.
Use at your own risk.
