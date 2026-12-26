# Building the Windows .geode

This is the Geode 6 / GD 2.2091 port of xdBot. The Android `.geode` was built on Linux.
The Windows build has to be done on a Windows PC.

## 1. Install the tools

- **Visual Studio 2022 Build Tools (17.14 or newer) or Visual Studio 2026**, with the
  "Desktop development with C++" workload. Geode 6 needs MSVC 19.44+.
- **CMake 3.25+** and **Git** (both are in winget: `winget install Kitware.CMake Git.Git`)
- **Geode CLI 4.x**: download `geode-cli-*-win.zip` from
  https://github.com/geode-sdk/cli/releases and put `geode.exe` on your PATH.

## 2. Set up the Geode SDK (v6.0.0)

Open a new "x64 Native Tools Command Prompt for VS" and run:

```
geode sdk install
geode sdk update v6.0.0
geode sdk install-binaries --version 6.0.0
geode profile add --name gd "C:\Path\To\Geometry Dash\GeometryDash.exe" win
```

## 3. Build

From this folder:

```
geode build --config RelWithDebInfo
```

The result is `build\zilko.xdbot.geode`. The CLI also copies it into the profile's
`geode\mods` folder.

## Notes

- Rendering on Windows needs `ffmpeg.exe`. Set its path in the mod settings.
- The keybinds are now normal Geode keybind settings (mod settings → Keybinds).
