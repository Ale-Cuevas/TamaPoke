# Credits

TamaPoke is a **non-commercial, personal-use** project. It does not sell or
commercially redistribute any copyrighted material. Pokémon and all related
names, designs and characters are trademarks and © of **Nintendo / Game Freak /
The Pokémon Company**.

This project is not affiliated with or endorsed by any of those companies.

## Sprites and data

| Resource | Source | Use in the project |
|---|---|---|
| **All sprites** (idle, walk, sleep, eat, hurt, attack…) | [PMD Sprite Collaboration (PMDCollab/SpriteCollab)](https://github.com/PMDCollab/SpriteCollab) | Mystery-Dungeon-style animated sprites used everywhere: main screen, stat card, minigame, and the Pokédex grid + detail view |
| **Base stats** (Gen 1–3) | [PokéAPI](https://pokeapi.co) | Real ATK/DEF/SPD/HP for each species |
| **Gen 2/3 species data and sprite tooling** (152–386, the modern type chart, `pack_pmd` / `make_thumbs` / `check_sprites` / per-generation `pack_bundle`) | [DylanPDao/TamaPoke](https://github.com/DylanPDao/TamaPoke) (MIT, itself a fork of upstream © Quique Tortosa) | Species rows, types, evolutions and the extended sprite pipeline were ported from there |

The **SpriteCollab** sprites are the work of its community of artists under their
own terms (Creative Commons Attribution-NonCommercial 4.0). Per-species/per-author
credit is in the original repository's
[tracker.json](https://github.com/PMDCollab/SpriteCollab/blob/master/tracker.json).
Huge thanks to that whole community for an enormous amount of work.

> **Important if you reuse this repo:** the packaged sprite files
> (`tools/sdcard/mons/*.bin`) are derived from the sources above. Don't
> redistribute them commercially. If you publish the project, the clean approach
> is to distribute **only the code and scripts**, and have each user download and
> package the sprites from the original sources with `tools/pack_*.py` (or the web
> installer).

## Yard backgrounds

| Asset | Author / source |
|---|---|
| Yard map tiles (`tools/yard/legends/sunnyside.txt`) | [Sunnyside World](https://danieldiggle.itch.io/sunnyside) by Daniel Diggle. Not in this repository: its licence forbids repackaging, so each builder downloads it into `tools/yard/tilesets/`, and the packed backgrounds only go to the SD card |

## Software / hardware

| Component | Author / source |
|---|---|
| GFX Library for Arduino | [moononournation](https://github.com/moononournation/Arduino_GFX) |
| SensorLib (CST9220 touch, PCF85063 RTC) | [Lewis He / lewisxhe](https://github.com/lewisxhe/SensorLib) |
| XPowersLib (AXP2101 PMU) | [Lewis He / lewisxhe](https://github.com/lewisxhe/XPowersLib) |
| U8g2 (CJK font data only) | [olikraus](https://github.com/olikraus/u8g2) |
| Board and pinout | [Waveshare ESP32-S3-Touch-AMOLED-2.16](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16): demo code and schematic ([waveshareteam/ESP32-S3-Touch-AMOLED-2.16](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.16)) and ESP-IDF board package ([Waveshare-ESP32-components](https://github.com/waveshareteam/Waveshare-ESP32-components)) |
| Original board | [Waveshare ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75), the round screen TamaPoke was designed for ([socquique/TamaPoke](https://github.com/socquique/TamaPoke)) |
| Bring-up firmware (`bringup/`) | adapted from the AMOLED-2.16 port of [Digipet](https://github.com/Ale-Cuevas/Digipet-fork) (MIT) |
| Web installer | [ESP Web Tools](https://esphome.github.io/esp-web-tools/) (Nabu Casa) |

TamaPoke's own code (firmware and tools) is original work.
