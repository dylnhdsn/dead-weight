# Dead Weight | Animation and rendering

The first read is the incoming threat. The next is the escape route. At a glance a defender should know which fighter sets guard height, where a spell will land and whether the exit is usable. Build the spectacle around those questions.

This is an art and playtest specification. The move timings below come from [DWSim.h](../Source/DeadWeight/DWSim.h) and [DWSim.cpp](../Source/DeadWeight/DWSim.cpp). The pose drawings, effects budgets and test thresholds are proposals for this game. They have yet to be validated with players.

## Draw the move from the side first

Capcom planned a normal attack in drawings before motion capture. The brief considered range, links, cancels and advantage. A fighter who could act early had to end in a posture that looked ready to act. SNK's motion team describes the complementary challenge of giving dozens of fighters distinctive light punches. [Capcom’s motion planning sheet](https://game.capcom.com/cfn/sfv/column/132209?lang=en) · [SNK animation staff interview, in Japanese](https://www.snk-corp.co.jp/recruit/interview/int11.php)

Give each move four silhouettes in a single strip. Draw the first commitment, motion immediately before contact, furthest effective reach and first punishable recovery. Put a small vertical ruler at the effective range measured between fighter roots. Draw the opponent at the ruler. A blade should meet flesh or shield there. Drawing the blade to the ruler itself can sink it halfway through a torso.

| Move | Active ages or release | Last age | Proposed poses at 60 ticks per second |
|---|---:|---:|---|
| Jab | 5–7 | 16 | Ages 1–2 bring the elbow forward. 3–4 tighten the wrist. 5–7 expose the point. 8–11 pull to the ribs. 12–16 settle over the front foot. |
| Cleave | 22–25 | 46 | On 1–5 set the heel. 6–16 hold a window between the blade, head and shoulder. 17–20 lift the elbow. 21 shows the edge turning. 22–25 cut down. 26–36 stay folded over the knee, then recover. |
| Sweep | 10–12 | 29 | By age 3 the hip drops below the opposing belt. On 4–8 turn the toes. On 9 compress the line. Keep the blade below the knee on 10–12. The hand brushes stone on 13–19. |
| Bolt | 15 | 39 | Show a level stock by 6. Aim through 14. At 15 separate the shot from the bow. The shooter recoils as the shot travels independently. |
| Pillar | 21 | 49 | An open palm rises on 1–12. On 13–20 the fingers close. At 21 the floor takes over. The footprint alone shows the remaining delay. |
| Throw | 7–8 | 34 | The open hand replaces the weapon as the leading shape. Commit the hips on 4–6. Grip at 7–8. On whiff, show the extended empty hand long enough to invite punishment. |

Ages are one-based, with startup including the first active tick. Hitstop suspends those ages. A bolt starts 45 cm ahead and moves 15 cm on its creation tick. Match the first visible projectile to that 60 cm position. Pillar starts with 40 life ticks and falls to 39 on spawn. It warns for ages 21–50, can first damage on age 51 and stays dangerous through 59 if untouched. Its caster has already finished the 49-tick animation. The visible area must survive the caster returning to neutral.

### Show the cost of a relic

A jab blocked on age 5 leaves two active ticks and nine recovery. Ten ticks of blockstun put the attacker one tick behind. The pommel extends blockstun to 13, giving two ticks of advantage and pushing the defender 45 cm in total. With 90 cm initial separation, the next 120 cm jab falls 15 cm short before wall or movement adjustments. Show that gap with two clear foot shadows. A shield bell adds 65 cm of attacker recoil on melee block away from walls. Keep the shield readable while its owner slides. Favor an early shoulder recoil over a giant flash.

Keep attack motion and hit resolution separately inspectable. Late contact can improve advantage even though the attack animation has the same end. Capcom also describes developing a shared fighter data tool to compare character edits across disciplines. Our equivalent review should pair move data, a strip of poses, contact sounds and a replay of each item combination. [Capcom on late contact](https://game.capcom.com/cfn/sfv/column/131611?lang=en) · [Capcom’s Fighter Tool report, page 1](https://www.capcom.co.jp/ir/english/data/pdf/annual/2023/annual_2023_tech.pdf#page=1)

## Make individual poses carry the motion

Arc System Works technical artist Junya Motomura describes selecting individual poses, withholding interpolation and adjusting proportions and perspective for each drawing. This explains why merely running a smooth animation at a lower frame rate often looks choppy. The artist decides what information each held image conveys. [GDC presentation, pages 27–29](https://media.gdcvault.com/gdc2015/presentations/Motomura_Junya_GuiltyGearXrd.pdf#page=27)

1. Keep simulation, translation, projectiles and camera updates independent of the drawing cadence. In the current [procedural fighter](../Source/DeadWeight/DWFighterArt.cpp), the attack reaches full extension around phase 0.35. The [scene update](../Source/DeadWeight/DWScene.cpp) maps that point to each move’s first active tick and holds it through the active window. A generic 35 percent timestamp on a 46-tick cleave would put the key pose almost six ticks early.
2. Try 4–6 ticks per breathing pose, 2–3 ticks through windup, a one-tick change just before impact, then a held contact. Choose those ages in a table per action. Snapping the entire rig to every fourth tick can skip the jab completely at a low render rate. When a new snapshot skips contact, preserve the impact event and its true age. Leave simulation time untouched.
3. Keep the lead edge, glove and head apart at the apex. In the side view, enlarge the striking glove by up to 8 percent or shorten the rear forearm by up to 6 percent before adding an extra light. Test a flat black silhouette. A scarf must never form a second apparent weapon tip.
4. Freeze attack and reaction poses through their local stop. Suppress breathing and foot-cycle drift for the involved fighters. Let loose cloth settle by at most a few pixels. Snow, the neighbor’s duel and the extraction timer each keep their own clock.
5. For a skeletal-mesh pass, store key poses in UE Pose Assets or sample a sequence at explicit ages. Drive a Sequence Evaluator from the combat clock. Keep collision, facing and item triggers in simulation so skipped animation events cannot change a hit. [Epic on Pose Assets](https://dev.epicgames.com/documentation/unreal-engine/animation-pose-assets-in-unreal-engine) · [Epic on explicit evaluation time](https://dev.epicgames.com/documentation/en-us/unreal-engine/BlueprintAPI/Animation/Sequences/SetExplicitTime)

## Keep the body readable on either side

Capcom’s retrospective documents situations where a reverse attack can occur before a character has turned following a cross-up. It is a useful warning about the difference between looking toward someone and resolving contact from their side. [Capcom on reverse hits](https://game.capcom.com/cfn/sfv/column/132437?lang=en)

- Drive the visible lead shoulder from the simulation’s facing. At a committed turn, exchange the lead and trailing shapes in a single tick, retaining the planted heel and a continuous head height. Allow scarf and coat tails to trail for 3–5 ticks. A long spin briefly hides the shield and falsely suggests vulnerability.
- Draw the primary marker over the threat that actually determines guard height. Draw a separate line under the hero’s lead foot showing facing. The two can truthfully disagree during an attack commitment. Preserve the attack’s launch direction through a crossover. Keep the screen fixed when the fighters trade sides.
- Resolve front or rear visually by projecting the incoming contact direction into the defender’s facing at impact. A secondary attacker can stand beside the primary. The current [effects pass](../Source/DeadWeight/DWFX.inl) assumes a secondary guard is always behind and a single latest cue can replace the primary. Store impact side, point, move, lane and frame with the cue. Play both marks if two attacks arrive together.
- Preserve grip and shield identity under mirroring. For skeletal assets, map paired bones, curves, markers and named notifications together. Test an asymmetric helmet, a directional insignia and one armored arm. Keep lettering legible and put item attachments on their intended sockets after reflection. [Epic’s mirror data tables](https://dev.epicgames.com/documentation/unreal-engine/mirroring-animation-in-unreal-engine)

### Plant feet and solve weapons

Author the line from hip to head before solving hands and feet. The procedural mesh has a two-link solution with a selected bend direction. For a skeletal implementation, use Two Bone IK with a hand effector at the hilt and an explicit elbow target behind the body. Give each knee a forward or rear target distinct from the other leg. A straight chain near full extension can reverse its elbow. Leave a small bend, check both facings, and move the shoulder a few centimeters when a grip is out of reach. [Epic on effector and joint targets](https://dev.epicgames.com/documentation/unreal-engine/animation-blueprint-two-bone-ik-in-unreal-engine)

Lock the heel in world coordinates during each planted interval. Solve back to local space after the world root has moved. Start with a 2 px slip budget at 1080p during the plant. Deliberate knockback moves both feet together. A jab can pull the cloth and shoulder forward without dragging the heel. A released projectile keeps the origin of its launch, even if recoil pulls the hand away.

## Camera geometry and overlapping fights

SNK’s original two-line fighting layout used foreground and background planes, including cooperative play. Its useful precedent for a raid is a visible change of combat plane. The three-lane geometry, contact rules and extraction cues below are specific to Dead Weight. [SNK’s original lane description, in Japanese](https://www.snk-corp.co.jp/official/akeakaneogeo/fatalfury/)

For the [causeway geometry](../Source/DeadWeight/DWStage.cpp), lane centers are 430 cm apart. At 17 degrees down, the projected separation is 430 × sin(17°), or 126 cm. A 190 cm standing fighter projects to about 182 cm. At the current combat width of 1650 cm on a 1920 px image, adjacent feet are 146 px apart while the apparent body height is 211 px. Two aligned fighters overlap by roughly **65 px**. Zooming multiplies both distances equally. Depth cues must handle the overlap. [Epic’s orthographic camera controls](https://dev.epicgames.com/documentation/en-us/unreal-engine/orthographic-camera-in-unreal-engine)

1. Keep the player’s feet and the marked attacker’s leading hand inside the middle 80 percent of the image when possible. Bias the camera toward the space between threats only while both can reach the player. A retreat should pull the frame promptly toward the exit. Avoid camera cuts during contested extraction.
2. At exact X alignment, reduce the contrast of the intervening off-lane character within the overlapping silhouette. Retain its foot shadow and attack tell. Restore full contrast immediately on entry to the player’s lane. Place the focus marker and the local player’s contour above cosmetic effects.
3. On an 18-tick lane shift, leave the solid foot mark on the source for ages 1–8 and put a hollow landing mark on the destination. Exchange solid and hollow marks at age 9. An interrupt before age 9 resolves at the source. Camera motion and the arcing body should never be the only indication of which lane is live.
4. On a 22-tick tag, exchange the active identity on tick 12. Catch the departing silhouette with the replacement’s planted foot. Keep the reserve silhouette faint and short-lived. An emergency swap after a knockout already begins at age 12, so show the incoming identity immediately.
5. Keep every lane visible at 16:9 and check the top of a 200 cm jump in the far lane. Re-evaluate vertical safe space on wider displays. Use a distant plate with slow parallax, broken arches at medium speed and a full-speed floor. Pin UI to projected feet. Recalculate the cancellation for depth offsets if the pitch changes. The current puppet offsets height by roughly −0.306 cm per cm of layer depth, the negative tangent of 17 degrees.

**Boundary test.** The scene currently changes plates when camera X crosses −1480 or 1510 cm. Turning can change the desired camera lead from +94 to −94 cm, moving it across a threshold without moving the fighter. Repeatedly turn near each threshold during a duel. If the scenery flickers, use player progress for region selection and leave the previous region only after the player crosses a second threshold 120 cm beyond the boundary. Hide the change behind passing architecture or a short sky-only blend.

## Light the silhouette and then add detail

Motomura describes controlling a cel shader’s threshold, light direction and surface normals. The team set a dedicated light for each fighter during play, supplied shadow colors intentionally and used different approaches for exterior contours and interior seams. [Arc System Works, GDC pages 17–25](https://media.gdcvault.com/gdc2015/presentations/Motomura_Junya_GuiltyGearXrd.pdf#page=17)

Today [M_Ink](../Content/Art/M_Ink.uasset) uses two-sided unlit geometry, painted vertex values and a [2048 × 2048 engraving tile](../Art/Materials/T_Etching.png). It keeps the broad shapes independent of stage lighting. The tile is multiplied by its inverse mean linear brightness, approximately 1.519, to retain the painted values. UVs follow mesh vertices through the animation. Recheck when equipment changes the mesh topology. Keep the gate and character contour legible with the detail tile disabled.

| Surface | Treatment to try | Failure to catch |
|---|---|---|
| Bone mask | Keep the brow warm ivory and the eye cavity deep plum. Break the jaw line with one cold accent. | The entire face merges with a pale sky when looking toward the eclipse. |
| Iron plate | One broad dark mass, one blue-gray light plane, one very narrow nick facing the key. Let a few nicks disappear at distance. | Lots of tiny facets glitter when arms turn. |
| Cloth | Reserve the saturated color for an uninterrupted patch at the neck or shoulder. Use a cooler, deeper fold color. | An equipped mantle hides the near hand or reads as flame. |
| Stage | Warm the back courses, darken the undercroft and keep the middle ground broader and quieter than the fighters. | Window tracery and high-contrast rubble appear to join an attack animation. |

For a later skeletal material, paint normal corrections on the cheek, visor and upper arm. Use a spare channel to bias the light threshold in creases. Compare both facings with the same screen-space key. Start with a 2 px outer contour for a 190 px fighter, tapering at the sword tip, and a 1 px line for a selected seam. Keep the fine etching out of the normal map so it cannot repeatedly tip a face across a shadow threshold. Use edge strips on the existing open procedural plates. A normal-expanded inverted hull is easier to evaluate once the replacement body is closed.

## Sell impact without hiding the next decision

Capcom connects impact, guard effects, stop and reaction to the attack, with weight varying by strength. Masahiro Sakurai discusses how brief stops emphasize selected moments. An SNK art director also describes debating an elaborate ground effect against showing a foot making contact. In an extraction fight that tradeoff becomes stricter because an unrelated attacker can already be moving. [Capcom on damage reactions](https://game.capcom.com/cfn/sfv/column/131545?lang=en) · [Sakurai on hitstop](https://www.youtube.com/watch?v=OdVkEOzdCPw) · [SNK’s effects discussion, in Japanese](https://game.snk-corp.co.jp/official/kof-xiii/blog/archives/2010/06/post_17.html)

The prototype assigns seven ticks of local stop to a resolved cleave or throw, four to the other regular impacts. A projectile stops the target while the caster remains free. Use that time as an animation surface. Anchor impact on the pre-push contact point, then let the flash separate from the fighter’s recoil. When rendering a new network snapshot, play an already-aged effect at that age and suppress a duplicate with the same frame, source, target and move.

| Outcome | First 2 ticks | Ticks 3–7 | By tick 16 |
|---|---|---|---|
| Normal strike | A compact ivory cut across the struck surface | A narrow fan of amber chips points along the impulse | Fragments vanish clear of the next hand |
| Primary block | One continuous crescent at hand or shin height | Compress the arc, then send three sparks back toward the attacker | Shield returns to its resting edge |
| Secondary cover | A broken pair of arcs on the contact side | Leave the primary arc and its elevation visible | No extra stun or false turning reaction |
| Counter or punish | One long oblique slash for a counter, a broken double slash for a punish | The hurt silhouette remains visible through the gap | Both outcomes remain distinct with color removed |
| Partial hit or throw escape | A short nick for glancing damage, opposed halves of a ring for a throw break | Small debris or outward separation | No giant strike flash |

Allow a single short camera impulse on a local heavy hit as an option. Try 2 px for two ticks at 1080p, returning to zero on the third. Allow complete reduction to zero. Keep other fights, pickups and off-screen impacts out of the camera channel. The raid timer and channel progress should stay steady.

## Extraction is another attack to read

The caster’s circular floor mark claims 86 cm on either side of the center. Keep both ends visible, with inward-moving heat and a vertical eruption. Draw the gate with upright architecture and an upward-moving progress notch. A chest gets a low, stationary glint. These shapes and motions should remain distinct with the HUD hidden. Keep the world-facing exit symbol visible through combat. Suppress verbose item descriptions as soon as a near opponent commits, retaining the pickup prompt if usable.

Channeling takes 90 ticks, or 1.5 seconds. Key the kneel at the first tick. At 30 and 60 raise a mechanical latch. A local player and an observer must see the same amount remaining. Stop the rising shape on interruption. Only the confirmed escaped state should produce the exit flare. A defeat near the gate must read as a dropped bag, even if the previous channel had reached 89.

### Proposed acceptance tests

Record both facings at 720p, 1080p and 2160p. Review paused frames for alignment and full-speed footage for recognition. Repeat on the eclipse, chapel and cinder plates. Include at least one player unfamiliar with the prototype.

| Setup | Pass condition |
|---|---|
| Jab at 120 and 121 cm, cleave at 185 and 186 cm, sweep at 156 and 157 cm | Range-end contact looks plausible. Outside range there is no impact spark. Test the shadow and root positions before pushback. |
| One opponent swings high, a second sweeps from behind, then repeat with both in front | A viewer identifies the controlling opponent, attack height and side of each impact in at least 18 of 20 randomized clips. Ask what they saw after each clip, without requiring a reaction in five ticks. |
| Two fighters stack at equal X, third changes lane during a pillar warning | The occupied lane, spell edges and intended destination remain visible. Hits on shift ages 8 and 9 resolve in the expected lanes. |
| Equip all five items, mirror, swap, then make a full strike in front of a bright window | No floating hilt, sudden change of shield ownership, texture sliding across the mask or weapon crossing the face on its held pose. |
| Replay a single recorded exchange at 30, 60 and 120 rendered frames per second | Contact tick, damage, recoveries and channel result match. At 30 Hz a one-tick event may fall between images. Preserve a visible reaction without extending the simulation. |
| Opponent interrupts extraction on tick 89 while another duel continues | No extraction flare or banked loot. A spectator can locate the live exit and distinguish the nearby spell. |
| Desaturate the clip, mute it and hide labels | At least 9 of 10 trials distinguish standing block, low block, cover, hit and interrupted channel by geometry and motion alone. |

Start with the first, second and last tests. If players confuse attacks, adjust the arm, shoulder and weapon shapes first. If they understand the attack but miss the source, fix the contact anchor and marker priority. Only add effects after the underlying pose stays readable.
