# Display and graphics

The game was made for the screens of 2013. AMFP Enhanced corrects what goes wrong on today's,
without changing the look the artists chose.

## Widescreen text and menus

The original draws its menus and text on a 4:3 canvas and then stretches it to fit. On a
widescreen display every letter came out about 8 % too narrow. AMFP Enhanced keeps one unit of
the canvas square, so text has its true width, and centres the original 4:3 area.

{{ compare("display-gui-aspect", "A hint at 16:9. The original squeezes the text; Enhanced draws it at its true width.") }}

Also fixed:

- The pause dimmer now covers the whole screen, not just the 4:3 centre.
- The resolution list showed wrong entries and ignored the refresh rate; it now lists each
  mode correctly.
- On high-DPI screens (125 % to 200 % scaling) the window is sharp, not blurred or oversized.

## Smooth frame rate

With vsync on, the original's frame limiter slept on top of the screen's own wait and missed
every third refresh: 40 frames per second where 60 were possible. With vsync on, AMFP Enhanced
leaves the timing to the screen and holds a steady 60.

The game's physics, scripts and animations all run on a fixed 60 steps per second, so frame
rates above 60 are not offered: they would risk jittering cameras and stuck doors.

## Mouse

In the original, turning got slower the higher the screen resolution, and small movements were
rounded away. With **Same mouse speed at every resolution** on, the mouse feels the same at
1080p and at 4K, and slow movements are kept.

## Shadows and textures

| Option | What it does |
|---|---|
| Smooth shadow edges | Softens the hard, stepped edges of shadows. |
| Sharper shadows | Doubles shadow detail when shadow quality is High. |

The *Modern* preset also chooses better values for the game's own graphics options: High
shadows, trilinear filtering with 16× anisotropic filtering, the better parallax mode and more
ambient-occlusion samples. Any of them can be changed under **Options > Graphics**.

{{ compare("quality-cellar", "The same view with the Original preset and with the Modern preset: shadows, filtering, ambient occlusion.") }}

{{ compare("quality-factory", "A second scene with both presets.") }}

## Fog

Most levels lay a coloured haze, usually blue, over everything in the distance. Two sliders in
**Options > Enhanced** change it, and the picture changes while you drag:

| Option | What it does |
|---|---|
| Fog thickness | How thick the haze is. 100 % is the original; lower lets you see further and clearer. |
| Fog colour | How much of the haze's tint is kept. 100 % is the original; 0 % is a neutral grey of the same brightness, so the scene gets no darker. |

The *Original* preset keeps both at 100 %. *Modern* uses 35 % thickness and 0 % colour: the
blue veil is gone and the cellar keeps about three quarters of its brightness. Fog placed in
single spots, such as steam and dust, is not changed. Where a level hides distant parts behind
the fog, they are only hidden where the fog, as drawn, still covers them.

## Loading screen text

**Readable loading text** gives the loading label an outline, so it stands out from the picture
behind it. The text of the loading tip also turns light and gains an outline while the picture
fades, so it stays readable as it moves up instead of vanishing half-way.

See [Saves and loading](saves-loading.md) for what the loading screen shows now.
