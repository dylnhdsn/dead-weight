# Dead Weight combat lab

**Start at 90 cm.** Equip the Quarrel. Land a jab and immediately buffer a bolt. The pair deals 129 damage to an unarmored solo. Start 1 cm farther away and the defender can block the bolt. At either distance, a defender who anticipates the jab and holds away can change the route.

This is the kind of choice to build loot around. A fighter finds a new conversion, learns its range and starts watching how the other player moves when struck.

**Current build** refers to [the move table](../Source/DeadWeight/DWSim.h) and [the 60 Hz simulation](../Source/DeadWeight/DWSim.cpp). Examples marked **tested** have cases in [CombatTests.cpp](../Tests/CombatTests.cpp). Values marked **experiment** are proposed tuning. [CombatResearch.md](CombatResearch.md) records the earlier design hypotheses.

Press **F3** in the hideout to enter the lab. For the drills below, Light is **J**, Heavy is **K**, Shoot is **U**, Cast is **I** and Down is **C**. Hold **Left Shift** to guard and add **C** for low guard.

**The [training setup](../Source/DeadWeight/DWLab.h) equips both fighters with every item.** At the initial 90 cm spacing, try **J** into **U** against the idle dummy. Its Crown reduces the two hits to 55 and 54 damage, for **109 total**. Against a standing guard, your Pommel and the dummy's Bell turn the same opening jab into +2 at 200 cm separation. The table and drills below use unarmored solo fighters unless they specify an item.

## What to take from YOMI Hustle

The starting reference is [Mizuumi’s YomiHustle glossary](https://mizuumi.wiki/w/YomiHustle/Glossary). It describes a turn-based game in which knowing when either player can next act is part of choosing a move. In an open raid, time must continue for everyone else. The useful question is which **decisions** to preserve. The developer notes below describe particular patches.

| Decision in the reference | Application in Dead Weight |
|---|---|
| **Initiative and IASA.** Initiative can change the value of a move against an uncommitted opponent. IASA identifies when a move can be interrupted into a new action. The developer added separate initiative, hit-frame and combo indicators. [Ivy Sly, 1.9](https://www.ivysly.com/hustle/patchnotes/1.9.0.html) | **Current.** Startup stays constant. Striking enemy startup adds 15% damage and four stun ticks. A recovery punish gets its own feedback. **Experiment.** Display the first tick the player can guard, walk and cancel separately in training. |
| **Free, hit, whiff and burst cancels.** The glossary separates an advance commitment to a possible cancel from a conversion after contact. Its whiff cancel costs 75% of burst and restricts the follow-up. A burst cancel spends the full resource. Patch 1.9 also penalized its regeneration during a combo. [Mizuumi glossary](https://mizuumi.wiki/w/YomiHustle/Glossary) and [Ivy Sly, 1.9](https://www.ivysly.com/hustle/patchnotes/1.9.0.html) | **Current.** A free jab cancel has a narrow list of follow-ups. A 45-meter cancel needs a clean strike or a missed strike committed to another attack. An escape costs 60. Spending offensively from full meter temporarily gives up that escape. |
| **Directional influence and proration.** DI is the defender’s chosen direction when hit. Proration scales a combo according to how it began. Patch 1.10 made light and projectile starters build DI strength earlier. [Ivy Sly, 1.10](https://www.ivysly.com/hustle/patchnotes/1.10.0.html) | **Current.** The attacker chooses the opening, the victim steers each impact, and the first hit fixes the scaling curve for that victim’s combo. Different lanes each keep their own reactions. |
| **Parry, guard and push block.** Patch 1.8 let either guard height block ordinary attacks, penalized the wrong prediction and made pushing and parrying mutually exclusive. [Ivy Sly, 1.8](https://www.ivysly.com/hustle/patchnotes/1.8.0.html) | **Current.** The primary opponent retains real overhead and low threats. Guard covers secondary height conflicts. **Experiment.** Trade the Bell’s passive recoil for a deliberate choice between keeping punish range and creating safe space. |

## Frame data in the current build

One tick is 1/60 second. Startup includes the first active tick. An uncancelled move lasts **startup + active + recovery − 1**. On a melee hit or block, both fighters pause equally. For active tick **k** counting from 1, advantage is **stun − remaining active ticks − recovery**. A positive value means the attacker acts first. A later active contact improves this value one tick at a time. [Capcom’s explanation of late hits](https://game.capcom.com/cfn/sfv/column/131611?lang=en) and [its guide to link range](https://game.capcom.com/cfn/sfv/column/131617?lang=en) describe why timing and spacing need separate checks.

| Action | Startup / active / recovery | Reach | Solo damage | First hit | First block | Defense |
|---|---|---|---|---|---|---|
| Jab | 5 / 3 / 9 | 120 cm | 65 | +4 | −1, or +2 with Pommel | Either guard |
| Cleave | 22 / 4 / 21 | 185 cm | 158 | +6 | −9 | Stand |
| Sweep | 10 / 3 / 17 | 156 cm | 95 | +3 | −7 | Crouch |
| Throw | 7 / 2 / 26 | 96 cm | 172 | +5 | Bypasses guard | Jump or contest the throw |
| Bolt | 15 / 1 / 24 | Travels 15 cm per tick | 86 | −1 at spawn | −7 at spawn | Either guard, jump or change lanes |
| Pillar | 21 / 1 / 28 | Aim up to 570 cm, radius 86 cm | 147 | +31 on tick 51 | +24 on tick 51 | Either guard or leave the marked area |

The ranged rows use the cast’s release frame in the active column. A bolt actually starts 60 cm ahead after its first movement step. It hits within a strict 44 cm horizontal tolerance. A pillar marks the floor at tick 21, threatens ticks 51–59 and leaves its caster free on tick 50. Only the victim takes four ticks of ranged hitstop. At contact on tick **t**, subtract the shooter’s first free tick from **t + 1 + 4 + stun**. Interruptions, other contacts and cancels change the result.

### Three drills

1. **Tested · Confirm the jab.** Press Light on tick 1. It hits on tick 5. Queue Shoot in hitstop on tick 6. The cast starts on tick 10 and the bolt reaches 60 cm on tick 24. At 90 cm with neutral DI the jab puts the target at 103 cm. The 43 cm gap qualifies. At 91 cm the gap is exactly 44 cm and the bolt waits until tick 25. The defender can guard then. The second hit deals 64 after scaling. A normal jab into the earliest cleave leaves six full ticks to respond after hitstun. At close range a five-tick jab can interrupt it.
2. **Tested · Kill 16 frames.** Start 140 cm apart. On tick 1 the defender jumps vertically. A direct cleave attacks on ticks 22–25 while the target is above its 184 cm ceiling. Instead, whiff a jab, then press Heavy on tick 17. Cleave reaches the descending target on tick 38. Horizontal drift or a different lane invalidates the setup. The glossary also uses frame kill for very short turns in YOMI. This drill uses the conventional [intentional timing whiff](https://glossary.infil.net/?t=Frame+Kill).
3. **Tested · Switch height under pressure.** Cast Pillar at 90 cm, then Cleave on tick 50. The defender crouch-blocks the eruption on 51. They can switch to standing guard during blockstun to stop the overhead on 71. Staying low loses. A throw overlapping the last locked tick cannot grab the defender until they have a choice to jump or contest it.

### Plus frames and punish distance

At 90 cm an ordinary blocked jab leaves 100 cm. The Pommel gives three extra ticks of blockstun but adds 35 cm of separation. At 135 cm a second jab misses. Walking 7 cm per tick takes three ticks to get back in range, spending the entire +2 lead and one more tick. Bell adds another 65 cm of recoil against melee. When a wall absorbs ordinary block pushback the attacker takes the excess.

The same arithmetic matters on defense. A blocked cleave at 90 cm leaves 132 cm. Walk forward for two ticks and retaliate with a five-tick jab inside the nine-tick punish window. The furthest starting gap for that jab punish is **106 cm** because four steps plus the jab use all nine ticks. Wearing Bell gives up that punish even at close range. This calculation assumes no intervening fighter, wall or cancel.

## Directional influence and combo limits

**Current.** Hold Left or Right before contact, in world space. The direction is sampled on impact. Holding both cancels the steering. Later input during hitstop cannot steer that hit. At equal contact distance, holding away adds 8 cm to the initial launch and holding inward removes 8 cm, down to a 5 cm minimum. Walking on the contact tick can also change the initial distance. The **90 cm** jab-to-bolt limit becomes **82 cm** with outward DI or **98 cm** with inward DI, measured after movement and before impact.

| Starter | Second hit damage | Third hit damage | Extra separation per follow-up | Second hit DI range |
|---|---|---|---|---|
| Jab or Bolt | 75% | 65% | +16 cm | ±16 cm |
| Sweep, Throw or Pillar | 85% | 75% | +12 cm | ±14 cm |
| Cleave | 95% | 85% | +8 cm | ±12 cm |

Damage drops another ten percentage points per hit to a 30% floor. Extra separation accumulates to 56 cm. Steering strength is 8 cm plus half the current extra separation, capped at 24 cm. The wall transfers blocked **extra** melee launch to the aggressor. Each defender tracks their own starter until they can act. A second attacker cannot restart this progression during the reaction.

**Tested.** Start at the 73 cm body separation limit. Two immediate paid jab conversions do 65, 48 and 42 damage. With no steering on the first two hits the gap reaches 115 cm. Outward DI on the third sends it to 184 cm. The attacker spent 90 meter for 155 damage and significant distance. The defender could instead have held outward on earlier hits to break the route sooner.

**Experiment.** The current build has no hard combo-duration cap. Before introducing launch loops, test a limit of 90 consecutive world ticks without a normal defensive decision. Count hitstop, team handoffs and pins. If the limit is reached, allow a six-tick strike-protected recovery with an immediate choice of guard or lane movement. Disable attacking, loot and extraction during those six ticks. Record attempted loops that reach the limit. A wall, summon or new player must never reset the counter.

## Spending meter and escaping

| Input | Current result | Risk |
|---|---|---|
| Jab into Heavy, Shoot or Cast | Free on contact through jab age 11, including a block. Equipment and cooldowns still apply. | The follow-up can have a gap. A missed jab has no free conversion. |
| **R** after a clean jab, sweep or cleave | Spend 45 to return to action. Buffer during hitstop or press in the remainder of the strike. Add a follow-up input to act immediately. | A guarded strike cannot buy that reset. Hitting one body while another blocks the same swing also denies it. |
| **R + Light** or **R + Heavy** in missed melee recovery | Spend 45 and commit to a new melee strike. Down + Light selects sweep. | A neutral reset, projectile, guard or lane escape is unavailable from this whiff cancel. |
| Burst | Spend 60 for a 21-tick action with 16 invulnerable ticks. Shove enemies within 268 cm in the current lane by 200 cm. | A whiff leaves five vulnerable ticks. Several bursts on the same target in one tick displace once. A pulse cannot overwrite an existing reaction. |

Meter starts at 100, returns one point every 12 world ticks and grants 11 on an ordinary damaging primary hit taken. From full, a paid conversion leaves 55. The next five passive grants take up to one second. A hit can restore the escape sooner. Arc System Works describes the same strategic tension in its [developer discussion of shared Burst spending](https://www.guiltygear.com/ggst/en/news/post-2013/).

## Fighting on two sides

**Current.** A focused enemy can make the defender choose between standing guard, crouching guard and throw defense. Secondary strikes count as mids against guard. A covered melee attacker recoils 50 cm. A secondary throw is repelled. During an unguarded reaction, the first additional hit can do 35% of its adjusted damage. It cannot extend the reaction, add hitstop, relaunch or turn the victim. Another extra hit in that reaction does nothing. An actual primary follow-up can continue the combo. Defending the wrong primary height still takes damage. Both directions and simultaneous lethal trades have automated coverage.

Move between lanes in 18 ticks. The hurtbox belongs to the old lane on ticks 1–8 and to the new lane from tick 9. A jump lasts 40 ticks, peaks at 200 cm, and travels up to 6 cm per tick. A sweep misses above 32 cm. The bolt misses from 94 cm up. Cleave reaches much higher, and Pillar checks the lane and horizontal area regardless of altitude.

**Current team rules.** Choose a pair with **T** in the hideout. Solo has 1,200 HP and full damage. A pair gets two 700 HP bodies at 88% damage with one active at a time. In a raid, **T** starts a 22-tick tag. Health switches on tick 12, then further tags lock for 300 ticks. If the active fighter takes lethal damage, a living reserve automatically takes over. The active fighter and reserve share loot and meter. This is one player managing a reserve. Independent squadmates still require separate design and testing.

## Route planning and extraction

**Hold M** to read the [map](../Source/DeadWeight/DWMapHUD.inl). Each of the seven regions spans 40 metres. Each boundary closes one lane. A blocked lane cuts off melee, bolts and pillar targeting across that barrier. It also stops forced movement, so the wall recoil rules apply there. Leave at least 72 cm between you and a barrier in your destination lane before shifting into it.

| From the Causeway | First crossing | Second crossing | Third crossing | Exit |
|---|---|---|---|---|
| Left with **A** | Near blocked into Tithe Deep | Far blocked into Widow's Teeth | Mid blocked into Drowned Lock | Far lane |
| Right with **D** | Far blocked into Rain Forge | Mid blocked into Hide Chapel | Near blocked into Cinder Tithe | Near lane |

**Tab** opens the live bag. Drag items to move them and press **R** while dragging to rotate. Right-click or use **1–5** to change equipment while idle. Stowing removes an item's combat effect. Both equipped and stowed loot are at risk until extraction. **P** in the hideout lets you try on gear.

**There is no raid timer.** Press **E** in the gate's lane less than 115 cm from its center. A fresh press collects nearby loot first. Continue holding to channel for 90 ticks. Damage resolves before banking. A lethal hit on tick 90 drops the carried gear and leaves it available to the victor. **Tested.** Both gates require the full channel. A ten-minute raid still allows extraction, and gear banked before the raid survives the next reset.

### Experiments worth prototyping next

| Situation | Proposed test | Failure to watch for |
|---|---|---|
| Parry versus shield | On a correctly timed guard within three ticks of an incoming primary melee hit, test a choice between taking four fewer blockstun ticks or spending 20 meter for extra separation. | A rear minion, reflected shot or lingering field triggering a parry reward on the main attacker. |
| Soft and hard knockdowns | Give sweep a 20-tick fall with a choice to stand or roll. Give a committed throw a fixed 28-tick fall and two ticks of throw protection on rising. Test a strike active on the first actionable tick, a meaty. | A delayed spell automatically catching every recovery option, or a roll crossing lanes without warning. |
| Armor and autoguard | Compare one strike of armor that absorbs damage without interruption against a guard that stops the move on contact. Give a projectile ward a separate one-shot charge. | An assisted overhead plus a projectile breaking all three defenses simultaneously with no readable answer. |
| Resets and team pressure | After a deliberate combo drop, show the first legal guard tick and count the next hit as a fresh starter only after a real decision. Keep the same defensive budget across a tag. | Extra bodies restarting DI, refilling meter or pinning a defender through an extraction interruption. |
| Movement and landing cancels | Allow one air attack to recover in six landing ticks. Compare it with a deep jump that retains full recovery. | A shallow hop making the move universally safe or preserving an active airborne hitbox after the fighter changes lanes. |

For every experiment, reverse sides, swap player indices, repeat at both walls, then add a cultist and a delayed spell. Log contact tick, primary owner, guard height, pre-impact distance, DI, starter, meter, first free tick and final position. A setup is fair only if the available response is visible to the player and survives the extra actors.
