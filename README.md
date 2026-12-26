# SkyAI · Japanese voice badges

[Download SkyAI for Windows x64](https://github.com/yjywybb/SkyAI/releases/latest) · [Original Japanese voice pack](https://www.nexusmods.com/trailsintheskysecondchapter/mods/64)

![AI badge](https://raw.githubusercontent.com/yjywybb/SkyAI/main/badge.png)

SkyAI adds a small **AI** badge beside the speaker’s name in *Trails in the Sky 2nd Chapter*. It appears in dialogue and in the message log, so you can check a line even after the audio ends. The badge uses the game’s inline icon renderer and inherits the name color. It looks darker in the log.

The badge means **the line uses a voice entry added by the Japanese pack**. The pack also reuses some recorded reactions. SkyAI checks voice IDs and cannot tell how each individual clip was produced. Lines without a speaker name have no badge.

## Before you install

| Requirement | Where to get it |
| --- | --- |
| Windows x64, Steam game | AOB scanning verified offline on **1.6.0.0**. Other builds require matching code and data layouts. |
| Voiced Party Members and NPCs (Japanese) **2.0.0** | [DeathTheReaper9 on Nexus Mods](https://www.nexusmods.com/trailsintheskysecondchapter/mods/64?tab=files) |
| sora2looseload | Included in the Japanese voice pack as `xinput1_4.dll`. [Updates by lmaple0](https://github.com/lmaple0/sora2looseload/releases/latest) |
| An x64 ASI loader | [Ultimate ASI Loader by ThirteenAG](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/latest). The tested setup uses the x64 loader as `d3d11.dll` beside the game executable. |

LooseLoad handles the files. The ASI loader runs the plugin. If you already load ASI mods, keep your working setup. **Do not overwrite an existing proxy DLL** from ReShade or another mod. Neither loader is bundled here.

## Install

1. Close the game. In Steam, select **Manage → Browse local files**.
2. Extract **SkyAI-v1.1.0-win64.zip** into that folder. Check that `SkyAI.asi` is next to `sora_2nd.exe`.
3. Start the game and set **Voice Language** to **Japanese**. Try a conversation added by the pack and open the message log.

No installer, Python or separate texture download is needed. On first launch SkyAI reads your local `pac/steam/image.pac`, adds the badge to empty slot 220 and writes a compressed LooseLoad override at `asset/dx11/image/icons.dds`. It never overwrites an existing atlas. The original archives, executable on disk, voice files and saves stay unchanged.

## Troubleshooting and removal

- **No SkyAI.log** — check the x64 ASI loader and game folder permissions.
- **Inactive** — check the game build and the pack’s `table/t_voice.tbl`. The plugin checks the executable and three call sites before enabling the hooks.
- **Ready: text only** — another icon mod, a different archive or a read-only folder can prevent badge creation. SkyAI uses `[AI]` instead. A missing LooseLoad installation can also leave the icon invisible.
- **After a game update** — check the generated override before testing a new build. LooseLoad can still load the old atlas even if SkyAI disables itself. Remove the generated file if the original icons have changed.
- **Uninstall** — close the game and remove `SkyAI.asi` and `SkyAI.log`. Remove `asset/dx11/image/icons.dds` only if SkyAI created it. Keep shared loaders and other mods.

The generated file has SHA-256 `fb7f6df0c19ac8fe6024794833afc6012cfc4dae61e04b399aeaab1107f9aeb9`. Do not replace it with a raw DDS. This game path requires an LZ4 frame.

## For mod authors

The plugin looks up names beginning with `nv` followed by a digit in the Japanese voice table. It appends `<I220>` to the displayed name for matching IDs in two dialogue paths and the main log. SkyAI scans the executable .text section at startup without a version allowlist. It requires unique matches for three name calls, two callers and two global references. It checks stack frames and the shared call target before patching. If a signature fails, send SkyAI.log with the game and pack versions. Changes to the voice table, object layouts or icon archive may still need an update. The English voice pack is outside the scope of this build.

To build on Windows, place [Zig 0.13.0](https://ziglang.org/download/) on PATH. Copy `lz4.c` and `lz4.h` from [LZ4 v1.10.0](https://github.com/lz4/lz4/tree/v1.10.0/lib) into a local `lz4` folder and run `./build.ps1` in PowerShell. The output is `SkyAI.asi`. The embedded badge in `badge.inc` is a 48 × 48 BC7 tile. Changing it requires regenerating the compressed size, content checksum and output CRC in the source.

This unofficial companion includes the LZ4 codec by Yann Collet under the terms in LZ4-LICENSE.txt. It contains no game archive, voice pack or loader.
