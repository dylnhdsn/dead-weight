# Salt Oath equipment

The five OBJ files are ready for rigid attachment. Coordinates are Blender world centimeters in the Peasant rest pose, +X forward, +Z up. Each vertex line carries XYZ and normalized sRGB. Faces are triangles with one-based vertex indices. Apply the posed bone matrix times its inverse bind matrix before converting to engine space. Use two-sided shading for the mantle's cloth panel.

| File | Bone | Triangles | Includes |
| --- | --- | ---: | --- |
| Quarrel.obj | spine_02 | 14,516 | Cuirass, harness, back-mounted crossbow and bolt |
| Mantle.obj | spine_02 | 29,552 | Crimson train, folded collar and pauldrons |
| Sword.obj | knife | 4,792 | Falchion covering the original knife |
| Shield.obj | hand_l | 5,860 | Sunburst buckler with offset grip |
| Crown.obj | head | 10,614 | Closed horned helmet |

SaltOath.blend contains a copy of the Peasant rig with all five meshes in the Salt Oath collection. Switch the armature from Rest Position to Pose Position to preview animation. The Peasant materials reference ../Peasant/Textures. Equipment color is stored in Patina. The studio shaders add roughness, relief and reflectivity for the Blender previews.

Side, Front and Back are rest overlays. Jab, Overhead and Guard show frames 138, 177 and 242 of the included timeline. The shoulders and train move rigidly with the torso. The attack poses can show sleeve overlap at the pauldron and waist separation during a deep lean.

Run from this directory with Blender 4.1 on PATH.

```powershell
blender -b ../Peasant/Peasant.blend --python-exit-code 1 -P forge.py -- render motion
blender -b SaltOath.blend --python-exit-code 1 -P verify.py
```

The first command regenerates the five OBJ files, assembled scene and renders. The second checks positions, pigments, triangle indices, rigid weights and linked image paths.
