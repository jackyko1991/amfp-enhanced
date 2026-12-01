# Saves and loading

## Your own saves

The original game saves only when its scripts decide to, mostly on arrival in a new area.
AMFP Enhanced adds **Save game** to the pause menu. Your own saves are kept until you delete
them; the game never removes them. In the load list each save says whether it is an
*Autosave* or a *Manual save*.

## Autosave

**Options > Enhanced > Autosave** adds saves of its own between the game's:

| Setting | What happens |
|---|---|
| Off | Only the game's own saves, as shipped. |
| Map change | Also a save after each map change. |
| Every 5 / 10 / 15 min | Also a save after each map change, and one every few minutes of play. |

The *Modern* preset uses **Every 10 min**.

An extra save only happens at a calm moment: you are in control and alive, no story scene,
menu or journal is open, and nothing is hunting you. If the moment is wrong, the save waits for
a better one. Any save, the game's or yours, restarts the clock.

**How many are kept.** Autosaves take turns among themselves; your own saves are never part of
this. With Autosave **Off**, the game keeps its usual 20 autosaves. With any other setting it
keeps the **newest 5**, so frequent saves do not pile up.

## Faster loading

The original game ships map caches in an old format that the released source code can no
longer read, so it rebuilt every map's geometry and physics on every load. AMFP Enhanced writes
its own caches the first time you enter a map and reuses them after that. A second visit is two
to five times faster:

| Map | First visit | Later visits |
|---|---|---|
| Cellar | 15.9 s | 2.9 s |
| Factory | 21.7 s | 4.6 s |

The caches live with your saves (in the game's folder under Documents, in `amfp_map_cache`),
never in the game folder. With every map visited they take about 1.2 GB; deleting the folder is
safe, it is simply built again. The physics after a cached load were checked to be identical to
a fresh one.

## Reading ahead

While you play, a quiet background task reads the files of the maps you are likely to visit next
(those behind the level doors and the story's next map) so that the disk has already done its
work when you get there. It only reads files, up to 1.5 GB, and stops before every load.

## The loading screen

- The label shows how far along the load is: **Loading (42%)...** It never goes backwards and
  only reaches 100 when the map is ready. The percentage learns how long each map took last
  time, so it gets more even with every visit.
- **Quick transitions** (on under *Modern*) shorten the fades around a map change from
  1.5 / 3 / 2 seconds to 0.75 / 1 / 1. Once the map is loaded, any key continues; if you wait,
  the loading text keeps its usual reading time.

{{ compare("loading-screen", "The loading screen while a map loads: the original label, and the framed, readable label with the percentage.") }}
