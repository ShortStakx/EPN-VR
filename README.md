# EPN-VR

Full-body VR for [Echo Point Nova](https://store.steampowered.com/app/1836730/). By Stak Creations. Unofficial fan mod, not connected with the makers of the game.

**Download:** [Releases](https://github.com/ShortStakx/EPN-VR/releases/latest) or [epn-vr.netlify.app](https://epn-vr.netlify.app)

This is the source of the launcher, version 1.8.2, and of everything inside it. Controls and settings are in [mod/profile/README.md](mod/profile/README.md).

## Why does my antivirus complain?

The launcher is not code-signed, and it loads a DLL into another program. Viruses do that too, so some scanners flag it on sight. It is how every UEVR mod gets into its game. The code that does it is one short file: [launcher/src/starter.hpp](launcher/src/starter.hpp). It only ever opens `Greylock-Win64-Shipping.exe`, the game.

## What it does on your PC

| | Where to look |
|---|---|
| Finds the game: reads Steam's folder from the registry. It never writes to the registry | `launcher/src/core.hpp`, `steamDir` |
| Downloads UEVR from its own GitHub page and checks it against a fixed SHA-256 | `launcher/src/core.hpp`, `install` |
| Writes to three places: `EPN-VR` in the game's folder, UEVR's settings folder for this game (`%APPDATA%\UnrealVRMod\Greylock-Win64-Shipping`), and its own settings in `%LOCALAPPDATA%\EPN-VR`. Plus a desktop shortcut you can turn off | `install` |
| Reads the guns' shapes and animations from your copy of the game. They stay on your PC | `unpacker/` |
| Looks for a newer version on epn-vr.netlify.app and checks it against the SHA-256 given there. Can be turned off | `launcher/src/update.hpp` |
| Loads UEVR and the mod into the game when you press Play | `launcher/src/starter.hpp` |
| Deletes all of it again: Fix > Delete the mod | `uninstall` |

It does not ask for administrator rights, collect anything about you, or change the game's own files. The only addresses it talks to are github.com and epn-vr.netlify.app, and bHaptics Player on your own PC (127.0.0.1) if you have a haptic vest.

## Check it yourself

Every release lists the SHA-256 of its launcher, and `latest.json` on the website gives it for the download there. Compare it with yours:

```
certutil -hashfile "EPN-VR-Launcher.exe" SHA256
```

Then build it from this source on Linux (or WSL). The same tools give the same file, byte for byte:

```
pip install ziglang==0.17.1
rustup toolchain install 1.100.1 --component rust-src
sh build.sh
```

GitHub also builds every change here in the open: see the Actions tab.

## What is where

| Folder | |
|---|---|
| `mod/` | The mod: body, hands, guns, movement, menus. A UEVR plugin, `epnvr.dll` |
| `launcher/` | The launcher |
| `unpacker/` | Reads the guns from your copy of the game. `assets/poses.txt` holds the hand poses |
| `desktop/` | A pretend headset for "Test on this screen" |
| `fingers/` | Finger tracking for Index controllers |
| `website/` | The website |

No game files are in here, and UEVR isn't either.

## Licence

MIT, see [LICENSE](LICENSE). Third-party parts: [THIRD_PARTY.txt](THIRD_PARTY.txt). Echo Point Nova and its art belong to Greylock Studio. UEVR is by [praydog](https://github.com/praydog/UEVR).
