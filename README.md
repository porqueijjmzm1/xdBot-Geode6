# xdBot for Geode 6 (unofficial port)

Unofficial port of [xdBot](https://github.com/ZiLko/xdBot) by Zilko to **Geode 6 / Geometry Dash 2.2091**,
for Windows and Android.

## Additions in this port

- Draggable, semi-transparent floating button that opens the menu (Settings → Floating Button).
- Auto update from this repository's GitHub releases (Settings → Auto Update).
- Keybinds use Geode's built-in keybind settings.

## Known limitations

- Rendering through the FFmpeg API mod is not supported; Windows renders with `ffmpeg.exe`,
  Android rendering is disabled.

## Installing

Download `zilko.xdbot.geode` from the latest release and put it in your Geode `mods` folder.

## Publishing an update

The auto updater reads `https://api.github.com/repos/porqueijjmzm1/xdBot-Geode6/releases/latest`.
**The repository must be public** for this to work.

1. Bump `"version"` in `mod.json` (for example `v2.5.2`) and add a `changelog.md` entry.
2. Commit and push to `main`.
3. Publish a GitHub release whose tag is the same version (`v2.5.2` or `2.5.2`), not marked as
   pre-release. The `Release` workflow builds the mod and attaches `zilko.xdbot.geode` to it
   within a few minutes (you can also attach a file with exactly that name yourself).

Players with an older version get it on their next game start.

## Credits

xdBot was made by Zilko. This port is not affiliated with Zilko, RobTop Games or the Geode team.
