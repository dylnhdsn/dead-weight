# Dead Weight

**An extraction fighter for Windows, built in Unreal Engine 5.9.** Fight a rival and roaming enemies across three connected lanes. Pick up a sword that changes whose turn it is after a blocked jab, grab a ranged technique, then decide whether to keep fighting or run for a gate. **Raids have no time limit.**

The default build is a **playable whitebox**. Articulated mannequins and neutral scenery make spacing, guard height and lane changes easier to judge. The prototype spans seven connected regions across 280 metres, with two player slots and 24 additional enemies.

[Playtest releases](https://github.com/dylnhdsn/dead-weight/releases) · [Combat lab](Docs/AdvancedCombat.md) · [UI kit](Docs/Interface.md) · [Testing and releases](Docs/CI.md) · [CI workflow](.github/workflows/ci.yml)

![Two tag teams on the Causeway](Docs/Screens/Tag.png)

[Live inventory](Docs/Screens/Inventory.png) · [Hideout](Docs/Screens/Hideout.png) · [Raid map](Docs/Screens/RaidMap.png) · [Frame lab](Docs/Screens/Lab.png) · [Starter art](Docs/ArtWorkflow.md)

## Play

**From a release** — Download `DeadWeight-Win64.zip` from a published playtest, extract the whole archive and start the top-level `DeadWeight.exe`. Keep its data and engine folders alongside it.

**From source** — Use Windows x64 with Unreal Engine 5.9, MSVC C++ build tools and the Windows SDK. Run this in PowerShell from the repository root.

```powershell
.\Tools\Play.ps1
```

[Play.ps1](Tools/Play.ps1) builds the Development editor target and launches the game in a window. It checks `UE59_ROOT`, the registered 5.9 installation and the default Program Files location. To select a particular installation, set `$env:UE59_ROOT` to the directory containing `Engine`, or pass `-EngineRoot` to the script. Add `-SkipBuild` on subsequent launches if the C++ sources are unchanged.

### Your first run

1. Press **Enter** in the hideout. Tap **E** immediately to collect the nearby Falchion. The first blocked jab now leaves you two ticks ahead, but it also pushes your opponent farther away.
2. Move with **A / D**. Tap **W** to move one lane farther into the scene or **S** to move one lane toward the camera. The new lane becomes vulnerable on tick 9 of the 18-tick move.
3. Hold **M** for the map. Gold chests mark loot, crossed bars block one lane and teal arches mark exits. To try the left exit, follow the middle lane through Tithe Deep. Once inside Widow's Teeth, tap **W** and follow the far lane into Drowned Lock.
4. At the gate, hold **E** for **1.5 seconds**. Releasing early, leaving the gate or taking a hit interrupts extraction. Survive the full channel to bank both equipped and stowed loot. Death drops both.
5. Press **Enter** or **H** on the solo results screen to return to the hideout. Pick banked items with **1–5** before deploying again. Selected gear leaves storage on deployment. Unselected gear stays safe.

Read the map from left to right. You start on the Causeway. Each boundary blocks one lane, so you can always go around.

| Far-lane exit | II | III | Spawn | V | VI | Near-lane exit |
|---|---|---|---|---|---|---|
| Drowned Lock | Widow's Teeth | Tithe Deep | Causeway | Rain Forge | Hide Chapel | Cinder Tithe |

## Keyboard controls

| In a raid | Action |
|---|---|
| **A / D** | Move left or right. Hold a direction at impact to influence knockback. |
| **W / S** | Shift one lane farther away or nearer. |
| **Space / C** | Jump / crouch. |
| **Left Shift** | Stand guard against overheads and mids. Hold **C** as well to guard lows and mids. |
| **Q** | Turn and select a threat on the other side while free to act. |
| **J / C + J** | Jab / low sweep. |
| **K / L** | Overhead cleave / throw. Contest an incoming throw with **L**. |
| **U / I** | Fire a bolt with the Quarrel / summon a delayed pillar with the Seal. |
| **R** | Spend 45 meter to cancel a clean melee hit. After a miss, press **R + J** or **R + K** together to commit to another strike. |
| **F** | Spend 60 meter to burst out of pressure and push nearby fighters away. |
| **T** | Tag the reserve fighter when playing a duo. |
| **E** | Tap to loot. Hold at a gate to extract. |
| **M** | Hold to read the raid map. |
| **Tab** | Open the live bag. The fight continues while you sort gear. |
| **F1 / F2** | Hold for combat help / toggle the HUD, including its hit effects. |

When surrounded, watch the **marked opponent**. Their overhead or low determines the required guard height. Holding either guard covers a second attack during the exchange. A secondary throw breaks, and a secondary strike during hitstun can add one reduced-damage hit without restarting the stun. Dropping guard still leaves you exposed.

In the hideout, **T** selects one fighter with 1,200 HP or a tag duo with 700 HP each and reduced damage. Both members share the same loot. **Z / X / V** cycle dye, skin and build. Use **P** to try on gear and **F3** to enter the combat lab.

### Packing and equipment

Press **Tab** in a raid to see your equipment, current stats and pack in a single overlay. The camera keeps following the fight. Enemies can hit you while you manage your gear. Close with **Tab** to resume combat input. The same panel shows your safe stash in the hideout.

Drag and drop gear on the **8 × 6** grid. Press **R** while dragging to rotate the item. Right-click to equip or stow it, or use **1–5** for quick selection. In a raid, wait until your fighter is idle to change equipment. Only equipped items grant their effects.

| Slot | Loot | What changes |
|---|---|---|
| **1** | Bone quarrel | Unlocks a straight projectile. Try **J** into **U** at close range. |
| **2** | Ash seal | Unlocks a delayed eruption in the caster’s lane. |
| **3** | Falchion pommel | Changes first-frame jab advantage on block from −1 to +2 and adds 35 cm pushback. |
| **4** | Bell shield | Recoils a melee attacker an extra 65 cm when you block. |
| **5** | Horned crown | Reduces incoming damage by 15% before integer rounding. |

A jab that connects or is blocked can cancel into cleave, bolt or pillar without spending meter. The [combat lab](Docs/AdvancedCombat.md) explains when the follow-up connects, how a defender changes the spacing and which mechanics have regression tests.

## Two-player playtest

Start a listen server, then join from a second Windows instance running the same revision. The second command uses loopback for a same-machine test. Substitute the host’s LAN address on a second PC.

```powershell
.\Tools\Play.ps1 -Mode Host
.\Tools\Play.ps1 -Mode Join -Address 127.0.0.1 -SkipBuild
```

On a second PC, omit `-SkipBuild` until that checkout has compiled. Packaged builds accept the same travel targets with `.\DeadWeight.exe /Game/Maps/Causeway?listen` and `.\DeadWeight.exe 127.0.0.1`.

Network play goes directly into the raid. The guest takes over the rival slot. The host runs combat at 60 ticks per second and sends display snapshots roughly 20 times per second. Expect latency on remote inputs. There is no rollback, matchmaking, account service or persistent online inventory. When neither player is active, **Enter** can start another round. Standalone progress lives in the project save directory as `Hideout.txt`.

## Development and verification

| PowerShell from the repository root | Result |
|---|---|
| `.\Tools\Play.ps1 -Mode Build` | Compile the editor target without launching it. |
| `.\Tools\Play.ps1 -Mode Editor` | Open the project. Press Play to spawn the scene in the empty Causeway map. |
| `.\Tools\Play.ps1 -Mode Smoke` | Run the 120-tick startup, pickup and movement check without rendering. Look for `DW_SMOKE_PASS` in the log. |
| `.\Tools\Play.ps1 -Mode Review` | Capture 28 scripted frames under `Saved/Progress`. Compare 21 (pack), 26 (closed) and 27 (rotated item) with the same camera. This mode skips the player profile. |
| `.\Tools\Play.ps1 -Mode Package` | Cook and archive a Win64 Development build under `Saved/Package`. |

The [simulation](Source/DeadWeight/DWSim.cpp) and [inventory grid](Source/DeadWeight/DWPack.h) run without Unreal. To run the [combat tests](Tests/CombatTests.cpp) and [packing tests](Tests/PackTests.cpp), use an x64 Visual Studio Developer Command Prompt at the project root.

```bat
cl.exe /nologo /std:c++20 /EHsc /utf-8 /W4 /I Source\DeadWeight Tests\CombatTests.cpp Source\DeadWeight\DWSim.cpp /Fe:"%TEMP%\CombatTests.exe"
"%TEMP%\CombatTests.exe"
cl.exe /nologo /std:c++20 /EHsc /utf-8 /W4 /I Source\DeadWeight Tests\PackTests.cpp /Fe:"%TEMP%\PackTests.exe"
"%TEMP%\PackTests.exe"
```

The [map tests](Tests/MapTests.cpp) and [lab tests](Tests/LabTests.cpp) use the same build command as the combat suite. Replace `CombatTests` with `MapTests` or `LabTests` in both the compile and run commands.

[CI](.github/workflows/ci.yml) runs the combat tests on pushes and pull requests to `main`. The [release guide](Docs/CI.md) covers packaging, testing a candidate ZIP on a hosted Windows machine and publication. Passing a headless test leaves rendering, control feel and two-machine play to be checked separately.

### Experimental art mode

Launch a packaged build with `.\DeadWeight.exe -DWArt` to try the illustrated environments with the same stand-in fighters. For a source launch after building, with `UE59_ROOT` set, use the following command.

```powershell
& "$env:UE59_ROOT\Engine\Binaries\Win64\UnrealEditor.exe" (Resolve-Path .\DeadWeight.uproject).Path -game -DWArt
```

In the local editor, the first fighter uses the optional Weathered mesh and nine motion clips if imported. Pass `-DWWhitebox` to compare against the original mannequin. The model has baked clothing and some moves share animations. Public builds exclude the Meshy files.

[Combat research](Docs/CombatResearch.md) explains the original design hypotheses. [Animation and rendering](Docs/AnimationAndRendering.md) covers the art experiments and visual tests. For current rules and exact frame values, use the [move table](Source/DeadWeight/DWSim.h) and [simulation](Source/DeadWeight/DWSim.cpp).
