# The Sluice of Tithes

SM_Causeway is a single unlit bridge tile. Place origins 1200 cm apart on X at ground Z = 0. The stage is toward +Y. The 430 cm lanes are centered on Y = −430, 0 and 430. The dressing is non-colliding. Use the existing gameplay plane for collision.

* SM_Causeway.obj uses raw XYZ centimeters, normalized sRGB after each vertex position and one-based triangle indices with no slash fields. Face winding is Blender CCW. Decode sRGB once for a linear emissive shader.
* SM_Causeway.fbx uses centimeters, one mesh, one material, a color set named Patina and one projected etching UV set. Import vertex colors and bind the game's unlit shader.
* SM_Causeway.blend includes the emission preview, orthographic 17° camera and named vertex groups. The camera-facing relief and wear overlays are intentionally open surfaces.
* Causeway-Proof.png shows the complete tile. Causeway-Seam.png places the join at image center.

Rebuild in Blender 4.1 with the adjacent Python sources. Running the generator replaces the local outputs.

```
blender -b --factory-startup -t 6 --python-exit-code 1 -P causeway.py
blender -b SM_Causeway.blend -t 6 --python-exit-code 1 -P verify.py
```
