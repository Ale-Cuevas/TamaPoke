# TamaPoke cuadríptico (Spanish gift manual)

A one-sheet manual for the gift board: A4 landscape, printed on both sides and folded
accordion-style into 4 panels. It is written in Spanish.

- **Side A (outside):** `src/Main.dc.html`. Left to right: cover, panel 2, panel 3, panel 4.
- **Side B (inside):** `src/Interior.dc.html`. Panels 5 to 8. Panel 8 sits behind the cover and is the back page.
- Print double-sided, flipping on the long edge.

| Side A | Side B |
|---|---|
| ![Side A](preview-cara-a.png) | ![Side B](preview-cara-b.png) |

## Source of truth

The live version is the Claude Design canvas **"TamaPoke cuadríptico"**:
https://claude.ai/artifact/K9YbBR2GbSqAj5WovjbMNs

Edit it there and print with **Export PDF**, with background graphics on. The files here are a copy of canvas
version `1796929994-8158` (2026-12-10):

- `src/`: the two artboards and `canvas.json` (board layout and the fold note), byte for byte as on the canvas.
- `assets/<id>.png`: every image the artboards use. The artboards point at `/_blob/<id>`; `<id>` is the file name here.
  - Most of them are crops of `tools/render` screenshots.
  - `dd1f8ac91d64eb380cc6dcca6af48114.png` is the board photo (box 1, La placa). PWR is the upper-right button and BOOT the lower-right one.
- `preview-cara-*.png`: local renders of both sides at 2x, with the default bone paper `#F4EFE6`.

## Viewing it offline

The `.dc.html` files need the canvas runtime only for the paper-colour tweak, so a plain browser shows them once the
image paths and the `{{paper}}` hole are filled in:

```bash
mkdir -p preview && for f in Main Interior; do sed -e 's#/_blob/\([0-9a-f]*\)#../assets/\1.png#g' -e 's#{{paper}}#\#F4EFE6#g' src/$f.dc.html > preview/$f.html; done
```

Run it from this folder, then open `preview/Main.html` and `preview/Interior.html`. Each artboard is 1123 × 794 px,
A4 landscape at 96 dpi. The `preview/` folder is not committed.

## Look decisions (keep them when editing)

- **Paper:** bone `#F4EFE6`. The paper tweak also offers light blue `#E9F0F7`, off-white `#FAF8F3` and white.
- **Box tints:** one pastel per theme group, and each small standalone box gets its own:

  | Boxes | Tint |
  |---|---|
  | 1 La placa | sky `#EAF2FB` |
  | 2–6, the basics | mint `#E8F5EA` |
  | Dos en casa | lavender `#F0ECFA` |
  | 7–8 | peach `#FDEEE4` |
  | 9–12 | aqua `#E3F4F3` |
  | 13–15 | rose `#FCEBF0` |
  | 16 | butter `#FBF5DD` |
  | 17 | lavender `#F0ECFA` |
  | Información secreta | stays dark |

- **Cross-references:** a section number inside the text is a red circle (`.ref`), not a number in brackets.
- **Swipe map in box 4:** it shows where each screen comes from, because swiping drags the view. Ajustes is up
  (swipe ↓), Tu página down (swipe ↑), La Caja left (swipe →) and the Pokédex right (swipe ←).
- **Wording:** the manual says "Pokémon"; the game UI says "mascota".
- **Box 15:** stresses that the Zone sets the wild type. It says 8 of 10, and all of them with a Cebo
  (`ENC_MAP_MATCH_PCT` 80 and `ENC_LURE_MAP_MATCH_PCT` 100 in `tuning.h`). Update it if those change.
- **Layout:** every panel is packed to the edge. After any text change, check that no box overflows before printing.
