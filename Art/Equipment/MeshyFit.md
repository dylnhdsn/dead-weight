# Meshy armor fit for Dead Weight

**Whitebox stays the gameplay default pending approval.** The orchestrator owns Meshy sourcing, credits and downloads. Work from its local delivery in Blender 4.1. This brief records checks on the existing [Salt Oath rig](SaltOath.blend) and [Peasant](../Peasant/Peasant.blend). A replacement Meshy armor set has yet to be fitted.

## What should survive at game distance

Use [Weathered Faces](../../Saved/Progress/Meshy-Inspection.png) for character and material cues. In profile the hooked nose, hollow cheek, receding hairline and projecting chin carry the face. Leave room for those features inside the visor. Preserve asymmetry, fatigue and stubble on exposed adults, including the occasional more attractive face. The reference shows a rolled, strained neckline, irregular holes and a sagging shoulder seam. Its 6,490,470-triangle bust has no UVs or skeleton. Use the existing actor for scale.

Keep the [side silhouette](Side.png) readable through a dirty oxblood mantle, dark pitted iron, worn horn and small traces of gilding. Show a repaired strap under tension, mismatched replacement rivets, compressed cloth beneath the collar and mud at the torn hem. Reserve polished edges for actual contact. Avoid clean gold outlines, weightless folds, perfect skin and oversized decorative spikes.

## Fit in Blender

1. Preserve the local Meshy source, UVs and maps. Separate any fused donor skin, hair, hands, weapons, mannequin or stand from the armor. Inspect cavities, strap backs and the underside of the pauldrons. Repair open rims, flipped faces, floating fragments and paper-thin metal before reducing topology. Keep large creases and silhouette damage in geometry. Bake small detail on a working copy.
2. Use the existing 22-bone armature in **Rest Position**. The stance is asymmetric. Blender uses centimeters per unit, Z up, +X forward and a camera at −Y. The clothed actor spans Z 0–174.27 cm. Match garment landmarks after importing, then apply scale to the accessory copy. Preserve the actor origin and bind transforms.
3. Start with the dressed torso. At Z 115, 133 and 140 cm, the measured front-to-back × lateral spans are approximately **39 × 33**, **42 × 40** and **45 × 44 cm**. These are sampled bands within 1.5 cm of each height, excluding sleeves. Fit the inner shell over the actual folds. Start with about 1 cm clearance, then check motion. Shoulder joints sit at right (−11.0, −15.9, 142.2) and left (21.7, 15.9, 139.6).

| Bit and file | Rigid bone and bind head XYZ in cm | Layer and fit check |
| --- | --- | --- |
| 1 · Quarrel.obj | spine_02 (4.91, 0, 129.76) | Cuirass over shirt. Seat the harness against the back with the mantle removed. Keep the stock clear of the nape and leave space around the bowstring. |
| 2 · Mantle.obj | spine_02 (4.91, 0, 129.76) | Collar over cuirass, train beneath stock, shoulders over sleeves. Split folds around the harness. Check both with and without the cuirass. Keep the leading pauldron short enough for the raised arm. |
| 4 · Sword.obj | knife (−40.46, −42.19, 94.21) | Use the grip as pivot. The blade axis runs toward (−13.01, −42.19, 84.68). Clear wrist, knuckles and trouser leg through the swing. |
| 8 · Shield.obj | hand_l (45.66, 12.72, 97.97) | Center the handle through the palm near (52.02, 10.12, 98.26). Check the grip and bowl independently against knee, visor and horn. |
| 16 · Crown.obj | head (19.07, 0, 155.48) | Fit the turned head and hair, approximately 27.3 × 21.8 × 30.5 cm in world axes. Check nose, ears, fringe, nape and chin with the scarf removed. |

**Keep the knife separate.** The current SK_Peasant contains 446 knife-weighted vertices in 350 faces with zero faces crossing into the body. On a working duplicate, separate that selection as its own object and preserve its knife weight. Preview knife alone and falchion alone in the same grip. The legacy study covers the embedded blade. A clean swap requires separate knife visibility in the approved integration. Never fuse a weapon into the hand or delete the knife bone.

## Where the current fit fails

The following are Blender measurements on the existing study. Surface intersections identify places to inspect, including hidden contacts. Floor values are minimum world Z before runtime offsets, sampled over all 407 frames of [Timeline](../Peasant/Clips.csv) at 60 fps.

| Frames | Finding and next check |
| --- | --- |
| 138 jab, 177 overhead, 214 low | The bare left hand already intersects the left thigh. The grip also crosses it. Flag the off-hand path for animation review before finalizing the shield. A smaller disc alone cannot clear this. |
| 214 low, 245 guard | The shield crosses the helm. A radius reduction from 26 to 20.8 cm about the existing dish center cleared guard. Even 15.6 cm still intersected the helm on low. Test a different angle around the palm and check the low pose again. |
| 169 windup, 180 follow-through, 212 low | Check both shoulder edges and the wrist. The sword reaches −1.96 cm at 180 and +0.78 cm at 212. Review point length and pitch before committing the blade. |
| 268 hit, 307–333 fall | The rigid train reaches −4.85 cm on hit and −59.95 cm at 314. The sword reaches −36.64 cm at 307 and the back rig −43.59 cm at 333. Review a shortened train and closer stock. A flexible train or alternate fall pose needs a separate rig decision. |

## Handoff checks

- Inspect the bare actor, each item alone, chest with mantle, mantle with helm, shield with helm, and all five together. Check all 32 visibility combinations at rest. Scrub attack anticipation, impact and recovery, then walk, hit, jump and fall. Compare both facings from the side and check hidden contacts in front and back views. Test the widest build and compressed guard. Look for visible gaps, exposed donor anatomy, floating straps and any loss of the weapon silhouette.
- For the current [accessory loader](../../Source/DeadWeight/DWBlender.cpp), retain one triangulated OBJ per bit in Blender world-space bind centimeters. Write normalized sRGB as `v x y z r g b` with one-based `f i j k`. Bake readable color variation to points. The loader derives UVs and ignores imported normals and texture indices. Preserve the textured source separately. [DWPeasant.cpp](../../Source/DeadWeight/DWPeasant.cpp) already applies the axis correction and inverse bind. Avoid a second mirror or socket offset.
- Record actual triangle counts against the current 65,334-triangle set for comparison. Reopen the working scene, verify the five weights, colors and face indices, and supply rest and motion overlays with unresolved intersections listed. Leave staging and Unreal integration to the orchestrator after approval.
