# Input Buffer (Geode mod for Geometry Dash)

Remembers jump clicks you make slightly too early and uses them the moment the game can, with a toggle for every gamemode. See [about.md](about.md) for what players see.

## Getting a build
Every push builds the mod on GitHub Actions for Windows, macOS, iOS and Android:

1. Open the **Actions** tab → the latest **Build Geode Mod** run.
2. Download **Build Output** and unzip it to get the `.geode` file.
3. Put it in your Geode mods folder (in game: Geode → Settings icon → *Open Mods Folder*, or drag the file onto the Geode menu), then restart GD.

To make a GitHub Release (needed for the Geode index), push a version tag:
```
git tag v1.0.0
git push origin v1.0.0
```

## Before publishing
Replace the placeholders in `mod.json`:
- `developer` → your Geode index username
- `id` → `yourgeodename.input-buffer` (lowercase)
- `repository` → your repo URL

## Code layout
- `src/main.cpp`: all the logic: hooks `GJBaseGameLayer::handleButton` to hold back early releases, `GJBaseGameLayer::update` to release them when the click is used or the window ends, and `PlayerObject::incrementJumps` / `PlayLayer::resetLevel` for bookkeeping.
- `mod.json`: metadata and settings (buffer window + per-gamemode toggles).

Targets Geode 6.1.0 and Geometry Dash 2.2091.
