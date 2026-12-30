# Meshy test plan for the Drowned Lock coffer

**Planning only.** Meshy’s free `plan_job` estimated **30 credits** for one textured game prop. No task started, no credits were spent and no files were uploaded. The orchestrator owns any future generation and download. Keep the gameplay whitebox in place pending approval.

The [existing coffer](../Relics/Coffer.png) has a bowed lid, a central lock and four pointed arches. Those features should still identify a cache after years in a flooded gaol. Use the [Drowned Lock](../Environments/01-The-Drowned-Lock.png) for the waterline and palette. Use the [sculpt study](../../Saved/Progress/Meshy-Inspection.png) for how strongly the wear should read in plain grey. These are local review references.

## Prompt for the proposed reference image

> One closed medieval toll coffer salvaged from a flooded prison. A squat, broad oak chest with a shallow barrel-vaulted lid, four stubby feet and a narrow band of rubbed, tarnished brass along the lid seam. Four pointed arches in battered brass frame recessed oak panels across the front. Each holds a small dull oxblood enamel lozenge. A single heavy black iron hasp straddles the center seam, with a deep keyhole. One split corner has been mended with an uneven hand-forged iron strap and mismatched peened rivets. Swollen dark wood grain, chipped end grain, rust trails below fasteners, a broken chalky tide mark low on the boards, black silt around the feet. Handling has polished only the lip and the lock. Grounded, severe dark fantasy, believable weight and construction. Show the whole chest from slightly above, nearly front-on with the right side visible, on a plain neutral grey background in soft diffuse light. No pedestal, floor debris, loose props, figures, weapons, text, glow or treasure spilling out.

## Scale and placement

Measured from [Coffer.obj](../Relics/Coffer.obj) in project centimeters. The lock projects toward the camera. Keep that offset when setting the pivot.

| Axis | Existing bounds | Overall size |
| --- | --- | --- |
| X, width | −32 to +32 cm | 64 cm |
| Y, depth including hasp | −21.37 to +17.90 cm | 39.27 cm |
| Z, height | 0 to +44 cm | 44 cm |

Set height to **0.44 m** in the planned resize. In Blender 4.1 check the resulting width and depth before cleanup, since uniform scaling only fixes height. Put the origin at the center of the foot pattern on Z = 0 with the lock facing −Y. Keep the coffer separate from the repeating causeway mesh.

## Free planning result

| Proposed hosted step | Estimate |
| --- | ---: |
| Generate one reference from the prompt with `text_to_image` | 9 credits |
| Use that generated image in `image_to_3d` with `meshy-smart-topology-latest`, 9,000 triangles and Meshy N1 textures | 20 credits |
| Set height with `resize_model` | 1 credit |

The planning request specified 2K textures. Confirm actual texture dimensions on delivery. FBX is the proposed Blender inspection format. Review the generated reference for the four arches, closed lid and centered lock before committing to the mesh step.

## Blender review criteria

1. **Shape.** Compare grey front, side, back and three-quarter views. The lid seam, hasp, patched corner and feet must read in the geometry. Reject fused lock hardware, floating rivets, hollow backs or a warped base.
2. **Gameplay view.** From −Y looking toward +Y at 17° down, compare the old and new coffer side by side at identical scale. At 64 pixels wide, the lid arc, brass seam and dark lock should remain distinct. The red enamel should stay quieter than the lock.
3. **Wear.** Verify rust runs downward from iron, the tide mark crosses adjacent boards at a common height, and contact wear follows hands and ground. Reject even all-over grime, mirror gold, luminous stones and exaggerated toy proportions.
4. **Fit.** Target 44 cm high with all feet planted and width and depth within 5% of the measured spans. Check a triangulated copy against the existing 9,892 triangles. Aim for 9,000 with one material, usable UVs, outward normals and no loose fragments or flickering overlaps.
5. **Unlit check.** Preview base color through emission at the gameplay angle. If evaluating the current OBJ path, test a vertex-color bake locally in Blender and compare the lock, brass seam and tide mark again. Record any detail lost before proposing a replacement.
