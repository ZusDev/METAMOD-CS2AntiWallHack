<div align="center">

<img width="96" height="auto" alt="332" src="https://github.com/user-attachments/assets/87ce35ec-7e90-4a0e-a61b-09e184a05bca" />

  
# CS2 AntiWallHack

### A Counter-Strike 2 AntiWallHack metamod plugin.

**It does not detect cheats, issue bans or replace a complete anti-cheat system.**

[![Protection](https://img.shields.io/badge/protection-WallHack-6f42c1?style=for-the-badge)](#features)
[![Framework](https://img.shields.io/badge/build-Metamod-2ea44f?style=for-the-badge)](https://github.com/swiftly-solution/swiftlys2)
[![License](https://img.shields.io/badge/license-GNU%20GPL%20v3-2ea44f?style=for-the-badge)](LICENSE)
[![Discord](https://img.shields.io/badge/Discord-Join-5865F2?style=for-the-badge&logo=discord&logoColor=white)](https://discord.gg/d5uvMmUpuE)

This AC feature is taken from [CS2 AntiCheat Defense](https://github.com/ZusDev/CS2-Anticheat-Defense)
</div>

## Showcase

<table>
<tr>
<td width="50%" align="center">
<img src="img/AntiWallHack_showcase_de_mirage.gif" width="100%" alt="CS2 AntiWallHack blocking wallhack on Mirage"><br>
<strong>Showcase on Mirage</strong>
</td>
<td width="50%" align="center">
<img src="img/AntiWallHack_showcase_de_dust2.gif" width="100%" alt="CS2 AntiWallHack blocking wallhack on Dust2"><br>
<strong>Showcase on Dust2</strong>
</td>
</tr>
<tr>
<td width="50%" align="center">
<img src="img/dd2showcase.gif" width="100%" alt="CS2 AntiWallHack blocking wallhack on Dust2"><br>
<strong>Showcase on Dust2</strong>
</td>
<td width="50%" align="center">
<img src="img/smoke_occlusion.gif" width="100%" alt="CS2 AntiWallHack blocking wallhack on Vertigo"><br>
<strong>Showcase on Vertigo</strong>
</td>
</tr>
</table>

### A wallhack cannot render player data that has not been transmitted by the server.

AntiWallHack aims to reduce the enemy information available to wallhacks. When an enemy is completely hidden behind solid cover, the plugin can stop sending that enemy and their equipment to a player's game client. Once a visibility check finds a clear path, normal transmission is allowed again.

</div>

---

> [!NOTE]
> Teammates, dead or spectator viewers, warmup, freeze time and ended rounds are not filtered. Bots can be enemy targets, but the plugin does not filter what bot viewers receive. Enemies outside the selected nearest group are left untouched.

## Requirements

[![Metamod:Source](https://img.shields.io/badge/Metamod:Source-2d2d2d?logo=sourceengine)](https://www.sourcemm.net)

## Features

- **Checks solid cover** using the game's line-tracing API.
- **Anticipates movement** to help reduce sudden appearances around corners.
- **Keeps recently visible enemies available briefly** to reduce flickering.

## How it works

1. **Check for a clear path.** Rays run from the viewer's eyes to several points around each selected enemy.
2. **Check ahead when moving.** Additional rays use estimated future positions based on current movement speed and direction.
3. **Keep visible enemies available.** One clear or uncertain result is enough to allow normal transmission.
4. **Hide fully blocked enemies.** If every tested path is blocked and the grace period has expired, the plugin withholds that enemy and their collected equipment from that viewer.

<img src="img/wh.png" width="1200" alt="ACD (AntiCheat Defense)">

## Installation

1. Get the `antiwallhack` and `maps` packages .
2. Extract the antiwallhack package to your server's `game/csgo/addons` directory.
3. Extract VIS maps to your server's `game/csgo/addons/antiwallhack` directory.
3. Restart the server.

## How to bake map visibility

VisBaker is published separately at [ZusDev/VisBaker](https://github.com/ZusDev/VisBaker).
You do not need to download the AntiWallHack source project to build this tool.

## Configuration

```text
game/csgo/cfg/AntiWallHack.cfg
```

The included config.jsonc contains:

```
// AntiWallHack configuration. Reload the plugin after editing.

Enabled                      1       // Enable visibility filtering.
Debug                        0       // Temporary startup/map diagnostic breadcrumbs.
SmokeOcclusion               1       // Enable smoke checks.
VisibleGraceTicks            20      // Visibility hold.
BoundsPadding                28      // Wall sample padding.
CornerPrediction             1       // Bounded, wall-clipped viewer input/velocity prediction.
CornerPredictionSeconds      0.2     // Viewer horizon, 0..0.2 seconds.
CornerMaxDistance            64      // Maximum viewer lead, 0..64 units.
```

| Setting | Value | What it does |
| :--- | :---: | :--- |
| `Enabled` | `1` | Turns visibility filtering on or off. |
| `SmokeOcclusion` | 	`1` | Smoke filtering. |
| `VisibleGraceTicks` | `20` | How long an enemy stays available after a clear check. |
| `BoundsPadding` | `28` | Helping reveal corner peeks earlier. Measured in game units. |
| `CornerPrediction` | `1` | Bounded, wall-clipped viewer input/velocity prediction. |
| `CornerPredictionSeconds` | `0.2` | Viewer horizon, 0..0.2 seconds. |
| `CornerMaxDistance` | `64` | Maximum viewer lead, 0..64 units. |

## Build
```
python -m pip install git+https://github.com/alliedmodders/ambuild
python native/setup.py
mkdir native\obj
cd native\obj
python ../configure.py --sdks=cs2 --targets=x86_64 --enable-optimize --mms_path=../deps/metamod-source --hl2sdk-root=../deps --hl2sdk-manifests=../deps/metamod-source/hl2sdk-manifests
ambuild
```

### Adjusting corner pop-in

Larger `BoundsPadding` and `CornerPrediction` values can make enemies available earlier. A longer `VisibleGraceTicks` period delays hiding them again. These settings trade stricter hiding for smoother appearances and prediction is an estimate not a guarantee.

## Performance

Open paths can finish after one ray, fully blocked enemies can need all 12 sample rays, plus another 12 for predicted positions when players move.

The plugin reuses visibility decisions within the same tick. If the shared trace budget runs out, it leaves affected enemies available instead of hiding them without a completed check. A smaller budget can reduce trace work but also reduce filtering coverage.

<img src="img/awh.png" width="1200" alt="ACD (AntiCheat Defense)">

## FAQ

### Does this stop every wallhack?

No. It limits transmission of hidden enemies and their equipment. It does not filter sound, radar messages or all other information a cheat might use.

### Does smoke hide enemies from transmission?

Yes. Smoke is part of the plugin's visibility checks.

## Discord
<a href="https://discord.gg/d5uvMmUpuE"><img src="img/discord.png"></a>
