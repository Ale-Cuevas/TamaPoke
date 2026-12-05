# TamaPoke web installer

A one-click page that flashes the firmware onto a **Waveshare
ESP32-S3-Touch-AMOLED-2.16** and loads the sprites from the browser (Chrome/Edge),
with no Arduino or drivers. It uses
[ESP Web Tools](https://esphome.github.io/esp-web-tools/) to flash and **Web
Serial** to push the sprites to the SD with the firmware's `PUT` protocol (the
same one as `tools/send_sd.py`).

## Contents

- `index.html` — the page (flashing + sprite loader).
- `manifest.json` — ESP Web Tools config (points at the firmware).
- `firmware/tamapoke.bin` — combined firmware for the AMOLED-2.16, flashable at
  `0x0` (bootloader, partition table, boot_app0 and app in one image).
- `sprites-kanto.pak`, `sprites-johto.pak`, `sprites-hoenn.pak` — the sprites of
  each region in one bundle (TPAK; each also carries `thumbs.bin`), plus
  `sprites.json`, the list the page reads. **Generated** by `tools/pack_bundle.py`
  (since v4.0; one pack per region keeps every file under GitHub's limits).

## Regenerate

After changing the firmware or the sprites:

```bash
bash tools/build_web.sh        # recompiles -> firmware/tamapoke.bin AND rebuilds the sprites-*.pak packs
```

It builds with PlatformIO (`pio run -e tamapoke`, versions pinned in
`platformio.ini`) and copies the merged `firmware.factory.bin` the platform
produces.

## Test locally

Web Serial and ESP Web Tools need a **secure context**: `https://` or
`http://localhost`. To test:

```bash
cd web && python3 -m http.server 8000
# open http://localhost:8000 in Chrome/Edge
```

## End-user flow

1. **Install TamaPoke** → flashes the firmware (pick the USB port; tick "Erase
   device" for a fresh board).
2. **Connect board** + **Load sprites** → downloads the ticked region packs
   (all three by default, about 120 MB) and copies them to the microSD over USB
   (progress bar, roughly 10–15 min for all three). Close the step-1 install tab
   first: only one program can use the port at a time.
3. Restart (PWR button) → choose your starter and play.

A hidden "pick them manually" option lets advanced users send their own `.bin`.

## Hosting the sprites

The three packs (about 45, 30 and 44 MB) are **committed** and served from Pages
next to `index.html`, because the page needs them on the same origin (GitHub
Release assets send no CORS headers). They are only rebuilt on major updates.

All sprites are from PMD SpriteCollab, CC BY-NC (non-commercial sharing with
attribution is allowed); see [`../CREDITS.md`](../CREDITS.md).

## Deploy (GitHub Pages)

1. Repo settings → Pages → serve from `main`, folder `/web` (or move `web/` to
   `docs/`). Pages gives HTTPS automatically.
2. URL ends up at `https://<user>.github.io/<repo>/`.

> **Pages on private repos** needs GitHub Pro/Team. If you make the repo
> **public** to use Pages for free, decide about the sprites first (see above and
> CREDITS).

## Limitations

- Desktop **Chrome/Edge** only (Web Serial isn't in Firefox/Safari).
