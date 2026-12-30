# Fighting on two fronts

**A combat experiment for Dead Weight**  
The first playtest should answer one question. Can a player identify the right defense against a swordsman in front, survive a second attacker behind, and still make a meaningful choice about escaping with loot?

Try this encounter first. A raider on the right raises a blade for an overhead. A cultist on the left sweeps at the same time. The player stands and guards. The blade strikes the shield. A second, smaller shield flashes behind the player, and the cultist recoils. The raider can still throw a passive defender on the next opening. The cultist can wait to intercept a lane change. Both enemies have a job, and the defender has one readable decision.

The sections below separate research from proposed playtest rules. All tuning values and scenarios are experiments. The project README describes the playable build.

## What the precedents establish

| Design question | Evidence | Implication for this raid |
|---|---|---|
| Can a brawler keep fighting-game inputs? | *Guardian Heroes* assigns plane changes to separate controls and preserves vertical inputs for fighting on each of its three planes. [Game Informer’s hands-on review](https://gameinformer.com/games/guardian_heroes/b/xbox360/archive/2011/10/12/guardian-heroes-review-a-beat-em-up-from-a-different-age) | Give movement in depth its own input. Let a crouching player buffer a special without drifting between lanes. |
| What does a ratio buy? | In *Capcom vs. SNK 2*, the four points are divided among chosen fighters. The team fights in successive one-on-one bouts. [Capcom’s Dreamcast manual, printed pp. 5–7, Japanese](https://bdjogos.com.br/manuais/677-capcom-vs-snk-2-millionaire-fighting-2001-dreamcast-manual-jpn.pdf#page=9) | Budget durability and damage before deployment. Introduce a separate rule for how teammates enter an ongoing exchange. |
| How does defense survive overlapping attacks? | *Skullgirls* added a visible shield for defensive protections, including cases where the second high or low is covered automatically. [Developer notes, April 28, 2021, VFX](https://store.steampowered.com/news/posts/?appids=245170&enddate=1623785794&feed=steam_community_announcements) | Show the protected impact to both sides. Otherwise a valid block can feel like a missed collision. |
| How can several players hit one victim? | *For Honor* patch 2.61 describes a first hit at full damage, a different attacker’s follow-up during stun at 75%, then further hits at 25% without added stun. Pins had to respect the same sequence. [Ubisoft’s anti-gank changes](https://www.ubisoft.com/en-au/game/for-honor/news-updates/3mTCXB1IYJZV6tbN1DL0Dp/patch-notes-2610) | Track the victim’s stun history across attackers, throws, magic and enemy AI. |
| Can a shield change the matchup? | *Marvel vs. Capcom: Infinite* lets a defender push a melee attacker out and reflect certain projectiles with precision timing. [Capcom’s battle manual](https://game.capcom.com/manual/mvsci/en/ps4/page/2/2/) | Distinguish a reliable spacing upgrade from a timing-sensitive ranged counter. |
| What keeps tagging interesting? | Riot tested a defensive push that shared the regular assist cooldown. Later the team documented low-risk retreat while recycling assists on wide stages. [Alpha Lab 2](https://2xko.riotgames.com/en-us/news/game-updates/whats-new-in-alpha-lab-2/) and [live balance analysis](https://2xko.riotgames.com/en-us/news/dev/2xko-live-balance-philosophy/) | Make offensive and defensive assists compete. Give a pursuer a chance to catch the incoming fighter on a missed tag. |
| How does extraction create a fight? | *Hunt: Showdown* exposes bounty carriers through an information mechanic and uses a countdown at the exit. [Crytek’s manual, Escape and Extraction](https://www.huntshowdown.com/manual#page=7) | Telegraph valuable cargo and a committed departure. Let a rival intercept the route or contest the gate. |

## Proposed rules for three continuous lanes

**Keep the world running.** Two duels can take place at opposite ends of the same lane. Give each fighter a personal focus target. No encounter walls, camera tether between opponents, or global pause on hit. An enemy walking away can lose a good position but stays in control of the route.

**Make the target visible.** Mark one same-lane threat with a bright chevron. Start with the nearest hostile within 260 cm. Retain that target until 360 cm, a lane departure, defeat or a deliberate switch in neutral. Hold facing through startup, active frames, recovery and stun. Once a primary strike connects, retain the source through the reaction and six subsequent simulation frames. Give an approaching third party a hollow chevron. A mid-height bolt crossing the camera edge gets a warning in its own lane.

**Resolve every contact on a tick together.** Read inputs and positions first. Collect legal contacts from those positions. For each defender apply the table below, then commit all results. A simultaneous jab trade should survive either order of actor iteration. Each attack instance can affect a given victim once per authored hit.

| Situation | Proposed resolution | Attacker’s answer |
|---|---|---|
| Marked opponent attacks | Guard covers mids. Standing guard stops overheads. Crouch guard stops lows. A grounded throw beats passive guard, with a six-frame escape input. | Vary the delay, throw or bait a reversal. |
| Second fighter attacks during a primary exchange | Treat the secondary strike as a mid from either side while guard is held. No secondary throw, added blockstun, hitstop or forced turn. Flash a split shield on that side. | Punish an unguarded commitment, occupy the exit or wait to become primary. |
| Secondary hit lands during hitstun | Allow one additional hit at 35% damage per continuous reaction. Further secondary hits spark harmlessly until recovery. Keep the original release frame and launch trajectory. | Stagger the next approach to catch the escape. |
| No valid marked opponent | For the first incoming strike, prefer an on-screen attacker in front, then shorter distance and a stable fighter ID. Projectiles retain their caster and launch lane. | Close distance so the defender must face a new threat. |
| Same caster overlaps a delayed spell with a low | Keep delayed attacks mid by default. If two height checks overlap, accept either matching guard for that tick. Blocked follow-ups within six frames preserve the first successful height defense. | Delay the second height check beyond the grace period. |

A mark on an idle enemy could otherwise grant permanent defense against an active rival. After six frames with no primary attack, stun or imminent hit, transfer focus to a new committed attacker during its wind-up. Require a visible wind-up before granting that opponent a height check or throw. A late incoming projectile alone cannot change facing. Apply these limits to AI and human attackers alike.

**Make a lane change punishable.** Try 18 frames. Frames 1–8 belong to the source lane and 9–18 to the destination. On frame 1 paint the landing shadow. A hit interrupts in the current logical lane. A single contact can never hit both lanes. Keep ordinary attacks in one lane. A spell crossing lanes must first mark the destination and spend time winding up. This gives ranged builds a way to herd players without firing through unrelated duels.

## Frame data as loot

Capcom breaks actions into startup, active time and recovery. Striking late leaves fewer active frames to finish. Follow-ups depend on distance as much as time. [Attack structure](https://game.capcom.com/cfn/sfv/column/131432), [late contact and advantage](https://game.capcom.com/cfn/sfv/column/131611?lang=en) and [link distance](https://game.capcom.com/cfn/sfv/column/131617?lang=en) explain the underlying interactions.

For an uncancelled strike at 60 simulation frames per second, count startup through the first active frame. Count stun and recovery after contact, excluding equal hitstop on both sides. If the collision occurs on active frame `k` starting at 1, the attacker’s advantage is `defender stun − (active frames − k) − recovery`. In a replay, verify it by subtracting the attacker’s first free tick from the defender’s first free tick.

| Proposed item | Actual change in a test loadout | What the opponent can do |
|---|---|---|
| Serrated pommel | A five-frame jab has three active frames, nine recovery, ten blockstun and fifteen hitstun. First contact gives −1 on block and +4 on hit. The pommel adds three blockstun and 35 cm of separation, making it +2 on first block and +4 on last block. | At +2, the next five-frame jab beats a five-frame counterjab, but guard still works. At 90 cm with 10 cm base push and 120 cm reach, the upgraded follow-up whiffs at 135 cm. |
| Bell shield | A push performed in the first three frames after a melee block adds 65 cm of recoil. Charge it from the same resource as an escape burst. A wall redirects any unspent separation onto the attacker. | Delay a throw or step back and punish the defender’s approach. |
| Bone quarrel | Gain a straight mid projectile. Each 12 cm of additional travel at 12 cm per frame adds one frame of effective advantage if the shooter’s recovery remains fixed. Permit only one live quarrel. | Jump it, switch lanes during startup or advance behind a timed deflection. |
| Ash seal | Gain a delayed floor eruption after 30 visible frames. Choose the lane on cast. Leave the caster vulnerable for the first 18 frames and cancel the seal if interrupted in that period. | Leave the mark, interrupt the cast or use the delay to approach behind guard. |

Give every fighter a free jab, low, overhead, throw, guard and escape. Offer the first found weapon technique as a new action. Further finds compete for that slot or modify an existing action. Show the old and new frame values, reach and guard height before equipping. Preserve the original stats of moves already underway. Check all legal combinations against a cornered dummy, including last-active-frame pressure. A repeated true blockstring must spend a finite resource or force separation.

## Team size, tags and the route home

Test four points per squad, assigned at deployment. A first tuning pass gives ranks 1–4 respectively **300 / 500 / 700 / 900 HP** and **100 / 104 / 109 / 115% damage**. Keep startup, movement and guard universal. A solo at rank 4 faces two rank-2 fighters with 1,000 combined HP. Before assists, overkill or healing, the solo needs about 870 base damage to win and the pair needs about 865. A 2+1+1 trio has 1,100 HP and more tactical options. Track trio outcomes separately. Never recalculate rank when a partner leaves or dies.

Let teammates gather loot or fight elsewhere. When two partners converge on one victim, only the marked fighter can force a defensive read. A partner in an adjacent lane can offer a tag within 220 cm horizontally. Both accept, exchange lanes over 18 frames and share a six-second cooldown with a defensive assist. An interrupt before the midpoint aborts the swap. A missed entry leaves the incoming fighter exposed for 12 frames. The outgoing player can immediately plan a flank or carry loot toward another gate. Gear and health stay with their owners.

At the gate, try a 120-frame channel announced by a bell and a visible pulse on all three lanes. Taking damage, moving or changing lanes interrupts it. Resolve damage before extraction on the final tick. Let each survivor bank only what they carry. On death, transfer the carried items to one lootable drop. Let the server settle a given item exactly once even if the player disconnects during the final tick.

## First playtest

| Setup | Pass criterion |
|---|---|
| Replay the opening overhead and sweep on both sides, with offsets from −6 to +6 frames. Reverse the actor order. | Guard matching the marked attack survives every protected overlap. Store the marked fighter, attack IDs, damage and first free tick. Reordering actors changes none of them. |
| Add a third attacker, a delayed spell, a throw and a monster pin during a jab combo. | Secondary effects never postpone the first free tick or reset the secondary damage allowance. A lone opponent still gets normal links and counter-hits. |
| Attack a switching fighter on frames 8 and 9 from both lanes. Repeat with a projectile and a tag. | Exactly one lane can hit per tick. No double damage or missed collision at the boundary. |
| Equip every legal pressure upgrade at point blank, maximum reach and the wall. Test first and last active frames. | The frame display agrees with measured recovery. Every repeatable pressure sequence exposes a defensive choice or consumes a limited resource. |
| Compare solo, duo and trio raids with the same routes and loot. Swap players between roles. | Record extraction rate per player, loot value per entrant, time unable to act and kills from unseen attackers. Tune health and assists separately. |
| Take lethal damage as an exit completes. Repeat with a disconnect and reconnect. | The item appears once in the world or once in the stash, with the death taking priority on an exact tie. |
