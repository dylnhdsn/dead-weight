# Canvas interface kit

[`DWHUD.cpp`](../Source/DeadWeight/DWHUD.cpp) draws the current player view. `DWCombatHUD.inl` provides text, keycaps, gauges and prompts. When `ADWPlayer::Sheet()` is true, it includes `DWPackArt.inl` and **one** `DWOverlay.inl` for the pack, stash and fitting preview. `DWHideout.inl` adds the camp commands. During a raid, Tab leaves the camera and simulation running. The player sends neutral combat input while managing gear.

## Artwork and cuts

[`DWInkTextures.cpp`](../Source/DeadWeight/DWInkTextures.cpp) loads and caches sRGB PNGs from [`Content/UI`](../Content/UI), staged as UFS by `Config/DefaultGame.ini`. Call `DWArtwork` on the game thread. Spell art has a separate loader.

| Atlas | Parts | Where to change the cuts |
| --- | --- | --- |
| `Reliquary.png` | Panel with fixed arches, studs and central boss | `DWFrameArt.h` |
| `Fittings.png` | Socket, grid rails, divider, button, crest | `DWFrameArt.h` |
| `CombatFittings.png` | Plaques and keycaps, plus target, direction and meter markers | `DWFrameArt.h`, `DWCombatHUD.inl` |
| `CombatRelics.png` | Portraits, health and meter channels | `DWCombatHUD.inl` |
| `Loot.png` | Five item cutouts in equipment bit order | `DWPackArt.inl` |
| `LowMagic.png` | Spell frames with runtime alpha extraction | `DWSpellFrames.inl`, `DWInkTextures.cpp` |

[`DWFrameArt.h`](../Source/DeadWeight/DWFrameArt.h) is the reference for frame cuts. `Blit` takes source **pixel** coordinates and a destination rectangle in **design units**. `Compose` starts at a source origin and cuts consecutive rows and columns. For example, `Socket` starts at (90, 98) and samples 492 × 500 pixels. [`DWSlices.h`](../Source/DeadWeight/DWSlices.h) divides spare space among stretch bands by length. If the fixed parts cannot fit, stretch bands collapse and the fixed parts shrink proportionally.

Inside `DWCombatHUD.inl`, after the `Type` helper, a small prompt can reuse three pieces.

```cpp
const DWUI::FrameArt Prompt{*this, UI};
Prompt.Plaque({760, 920, 400, 50});
Prompt.Key({780, 929, 36, 32});
Type(TEXT("E"), 798, 945, 21, Bone, .5f);
Type(TEXT("Loot"), 832, 945, 25, Bone);
```

For new art, paint isolated parts with transparent gutters. Leave labels, counters and fills to code. Add a crop or band definition to the owning component. Keep ornaments fixed and stretch plain spans. Check for bleed at small sizes. `DrawLoot` takes screen pixels, so its overlay wrapper applies `UI` once.

## Layout and input

Use the centered 1920 × 1080 design area. Scale by the smaller viewport ratio. [`DWGame.h`](../Source/DeadWeight/DWGame.h) holds shared `DWUI` constants. `DWInventory.cpp` converts mouse coordinates back to design units and reverses `CampOffset` for the sockets and grid.

| Target | Raid | Camp |
| --- | --- | --- |
| Panel bounds (x, y, width, height) | 1383, 120, 514, 870 | 1383, 12, 514, 1040 |
| Socket centers | x = 1468, 1554, 1640, 1726, 1812 at y = 297 | Same x at y = 189 |
| 8 × 6 grid origin | 1432, 490 | 1432, 382 |
| Deploy or back button | Absent | 1432, 940, 416, 74 |

Sockets draw at 78 × 78 with a 38-unit hit radius on each axis. Grid cells are 52 × 52. `DWPack.h` checks rotated footprints. The server owns equipment changes. Pending remote stows reserve cells until confirmed or rejected.

## Verification

- `Tests/FrameTests.cpp` and `Tests/PackTests.cpp` check geometry and occupancy without Unreal.
- Run `.\Tools\Play.ps1 -Mode Review`. Compare `Saved/Progress/Box-21.png` (open), `Box-26.png` (closed) and `Box-27.png` (rotated drag). Check `DWReview pack` log entries for camera and placement failures. These are staged poses.
- Launch a standalone Development game with `-DWPackTest` for real controller input and live simulation checks in `DWPackTest.inl`. Expect `DW_PACK_PASS`. Manually check mouse targets at 16:9 and ultrawide, and confirm a remote rotated drop stays in its selected cells.
