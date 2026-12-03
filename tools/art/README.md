# Banner art

The Nexus header and the guide's home banner are our own render of the game's pig mask model,
made from the player's own game files (no cover art, logos or game files in this repository).

1. Copy the mask's model and textures from the game (`pig_mask.DAE`, `pig_mask.png`,
   `pig_mask_nrm.png`, `pig_mask_spec.png`; the `.dds` textures converted to PNG) into a folder.
2. `python tools/art/dae_to_obj.py <folder>/pig_mask.DAE <folder>/pig_mask.obj`
3. `Blender -b --python tools/art/render_pig_mask.py -- <folder> <folder>/raw.png 256`
   (Blender 5, Cycles; 2600 × 744)
4. `python tools/art/compose_banner.py <folder>/raw.png banner.jpg` (the wordmark; macOS Didot)
