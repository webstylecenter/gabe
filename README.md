# Gale

Gale is a side-scrolling Unreal Engine game for Windows. Build a route in **Gale Studio · Level Editor**, publish it locally, then press **U** during Play to test it.

[Studio](#gale-studio) · [Installation](#installation) · [Controls](#controls) · [Angel Island](#angel-island) · [Art and rendering](#art-and-rendering) · [Tests](#development-and-tests)

## Gale Studio

Run [Start-Gale-Studio.bat](Start-Gale-Studio.bat). It starts a local Node.js server and opens [Gale Studio](http://127.0.0.1:48261/). Keep the server running. The launcher checks the local Codex runtime and then looks for Node.js on PATH. Use Node.js 20 or newer. After an update, restart the server and reload the page.

![A selected cave floor and a translucent map reference in Gale Studio](Preview/GaleStudioLayers.png)

### Build and test a route

1. **New** creates a single start block surrounded by open space. **Angel Island** opens an editable copy in a new tab. **Open playground** provides a short example. Drag tabs or use Alt+Left/Right to reorder levels. Open imports a file into a new tab.
2. Choose a tool and click or drag on the map. One unit is 4 cm. X increases to the right and Y increases upward. Drag the overview to navigate. Scroll to zoom, or hold Space and drag to pan.
3. Press **V** or right-click for Select. Drag an object to move it. Yellow handles modify shape or travel. Arrow keys move the selected node or object by one unit. Alt+click through an AI note to select the object underneath. Dragging also defaults to one unit. Choose a larger Grid value for coarser moves. Shift+Arrow uses at least eight units. Ctrl+D duplicates, Delete removes, Ctrl+Z undoes and Ctrl+Y redoes.
4. Place a **Test spawn** to try a specific section. Remove it to start at the beginning. New courses grow with your layout. They have no automatic finish. Angel Island keeps its original event positions, water zones, hollow tree and special puzzle logic.
5. Choose **Publish all** or press **Ctrl+S**. Click the running Play viewport and press **U** to restart with the latest published layout. Press **Shift+2** to load the original Angel Island. A layout change does not require a C++ build.

### Mystic Cave

The two editable maps are in `Examples/Mystic Cave 1.json` and `Examples/Mystic Cave 2.json`. Use **Open** to import either into another series. Select **Mystic Cave** under Environment to use the mine galleries, rail beds and cave lighting on a new course.

On **Background**, place a **Mine lantern** at its mounting point. Under **Properties → Attachment**, choose Floor, Ceiling, Left wall or Right wall. Each act has one **Daylight shaft** deep in the background. Its anchor positions a distant ledge with mossy rocks and ferns. Width and Height shape the light in Unreal’s volumetric fog. These objects have no collision.

The original switch mechanisms use Gale bridges, swings, lifts and springs. The second act ends with Gale's eight-hit guardian. Run `python Tools/MysticCave.py <downloads-folder>` with NumPy and Pillow to regenerate the two examples from the supplied maps, chunk atlas and `Sonic Source Code/SONIC2.zip`. Regeneration replaces the example files only.

![Mine lamps, rails and ferns in Unreal](Atelier/scene5.png)

### Palm models

Select a tree on its Background or Foreground layer. Under **Properties → Palm model**, choose Gale, Fan palm, Realistic or Animated. The thumbnail is a still preview. The animated tree plays its imported clip in Unreal. Width, height, support and monkey attachment stay with the tree. Existing trees default to Gale. The base snaps to the closest surface by height. Use **Support** to choose a specific floor on stacked routes. The trunk extends into the surface, and the branch and monkey grip follow the selected model. Older published levels resolve their tree heights during loading.

Open `Examples/Palm Grove.json` in a new tab to compare the three imported trees. Select **Publish all** and press **U** during Play. This example has no goal and is skipped during normal progression.

### Level music

Put MP3 files directly in `Content/Music`. Use **Refresh music** in the Course settings, choose **Level music** in each tab and click **Publish all**. Press **U** during Play to reload the selected level. The project stores the filename, so select it again after renaming a file. New songs do not need a number. The default is 04 for S2E1 and new levels, 05 for Peter Island and 08 for Angel Island. **No level music** leaves event music enabled.

Reserve one MP3 for each event prefix, for example `13. Boss Theme.mp3`.

| Prefix | Playback |
| --- | --- |
| 13 | Boss encounter, looping until defeat |
| 15 | Invincibility, looping while active |
| 16 | Act clear, once, then silence |
| 17 | Extra life, once per award from rings or a monitor |

Act clear ends other playback. Extra life interrupts invincibility, which takes precedence over the boss theme. Suspended music resumes where it paused if still applicable. Restarting or switching levels clears the queue. MP3s are staged as loose files for packaged builds.

### Playing a series

Publish all writes the tab order to Saved/Courses/Series.txt and stores editable levels in Series.json. Play starts with the first playable tab. Press **1–9** or **0** for tabs 1–10, including drafts. Both keyboard rows and the numeric keypad use the latest published order. Press **U** to preview the tab selected at publication or **Home** to restart the series. A free-ended draft without a pole or boss can be previewed and is skipped during progression.

Once the score finishes counting, press **A** on the controller or **Enter** for the next playable tab, wrapping at the end. **X** selects another level at random. Completed tabs are excluded until every playable level has been completed. This history lasts for the current Play session. Press **Home** to clear it.

### Building with blocks

![Independent floors and a curved platform](Preview/GaleBlocks.png)

- **New** starts with a single editable block. Leave gaps for pits. Stack blocks to form rooms and tunnels. Place a **Floor / wall**, **Leaf wall** or **Platform** with a click or drag. Each placement returns to Select. A platform lets the player jump through it straight up or diagonally and land on the way down.
- Choose **Add node** and click any block edge. Drag the new node, including vertically or back to the left. Click an edge to highlight it in yellow and scroll to bend it into a circular arc. Shift gives finer control. Split edge inserts a midpoint. Avoid crossing the outline through itself. Use separate blocks to enclose a void.
- Select a floor and choose **Set as start block** to move the start. A test spawn overrides this. Under **Course**, set **Death line Y** below the lowest route. A red **Death block** takes a life on contact, even with rings or a shield.
- Select a tree and scroll over it to resize it from its base. Ctrl+wheel over a loaded reference scales it around the pointer. Ctrl+Shift+wheel makes fine corrections. Place **3 rings** to create three independent rings, spaced 20 units apart.
- **Convert to blocks** converts an older custom course in the current draft. Each ground span becomes an independent block. Existing curved edges and cave cuts may produce extra points or small blocks. Review seams and supports before publishing. Ctrl+Z reverses the conversion. The scripted Level 2 template retains its original terrain.

### Freeform passages in legacy layouts

Open [Hidden chamber](Preview/ContourExample.json) with **Open** to edit the example. Export your current draft first.

![A passage with a vertical entry, a curved ceiling and a lift](Preview/GaleStudioContours.png)

1. Select **Gameplay → Contour**. Start at the lip of an entrance, click straight down, then work left along the ceiling. Round the back wall and draw the floor back to the right. End beyond the first node and press **Enter**. The space between the two end positions opens to the surface. The rest of the ceiling supports the upper route.
2. Click the first node instead for a closed room, or drag **Circle** from its center. Backspace removes the last point while drawing. Esc cancels an unfinished path. A closed room needs a matching entrance or a **Test spawn**.
3. Drag a node or select a red edge. Scroll over the yellow edge to bend it. Use **Split edge** to add a handle. Node coordinates are offsets from the contour origin. Two nodes can share X, including ordinary ground nodes. Ground nodes are sorted by X. Contour nodes keep click order.
4. Use at least 52 units of clearance. Avoid self-intersections and overlapping cuts. Shape a continuous passage as one contour. A circle carves a chamber. Use **Loop** for a running loop.

### Game camera and HUD

Choose **Course → Game camera** before publishing. **Wide · 240** is the Studio default for widescreen play. **Classic · 224** moves closer and **Open · 272** shows more of the course. The number is the approximate visible height in level units on the gameplay plane. These are Gale presets. **Gale · Dynamic** restores the original speed-based zoom. Scripted camera sequences can temporarily take over. The canvas zoom in Studio is independent.

The ring panel pulses red when empty. The clock counts gameplay time in minutes and seconds. Score and remaining lives appear below.

### Corkscrews and ground curves

Choose **Build → Corkscrew**. Drag right to set the width and up to set the height. Both ends are level. Connect them to a floor or platform and leave room for a run-up. Enter either end at three or more units per tick to roll through the full twist automatically. Slower approaches drop through the gap. The mint and gold line shows the side view of the 3D track.

On steep legacy ground, scrolling beyond the circular tangent tightens the bend into a quarter pipe. Entry speed and elevation determine how high you climb. Running and rolling at the same speed give the same climb. If you run out of momentum, you slide back. A vertical lip launches straight up. Steer in the air or release the controls to fall back. Use a separate ground node for intentional dips.

At a sharp drop on a shaped block, the runner leaves the edge with the incoming velocity. Roll into a steep bank at speed to launch diagonally where it meets a flat crest.

### Loop routes

Studio loops have a circular track with no automatic roof or support blocks. Build any surrounding platforms separately. Select an older loop and click **Configure entrances** to add editable leads. New loops start with two routes. Each route can be entered from either end. If routes overlap, an explicit entrance takes priority. Choose **Route 1** or **Route 2** and drag the **IN** and **OUT** handles to the floor ends. The lines meet the circle tangentially. The top handle changes radius. Coordinates are offsets from the bottom center. To enter vertically from below on the right, place IN one radius to the right of center and choose counterclockwise travel. Use **Share this exit** to copy the active destination to the other route. Use **Remove second route** to keep one reversible path. Enter at four or more units per tick.

### Marble Vale

Open [S1E3 Marble Zone](Examples/S1E3%20Marble%20Zone.json) in Gale Studio to recover the first act. Follow the upper path right, turn left under the hill and push the green block to the right from the suspended press. Drop through the opening, ride the raft and climb the presses to the exit. In Gale Studio, **Course → Open Marble Vale** creates an editable tab. Select **Marble Vale** in **Environment** to use the volcanic panorama on another course. The **Marble** tools also work with the other environments.

![The lava crossing in Unreal](Atelier/scene4.png)

- **Rising pillar** and **Piston** move from Y to Y + Rise. Use a pillar for a floor and a piston for an overhead obstacle. Cycle and phase are in ticks, with 60 ticks per second.
- **Lava pool** extends downwards from its top. Place **Fire drop** at the surface and adjust Rise, Cycle and Phase independently.
- **Spike press** has a safe platform on top and spikes underneath. Channel 0 slowly raises the platform and drops it fast. A positive channel waits for a **Pressure plate** with the same number.
- For the example puzzle, put a 32-unit **Push block** on the floor, leave a gap 40 wide and 32 deep and place a plate on its bottom. Push from either side. The plate stays down while the block rests on it.
- **Lava chase** starts when the runner reaches the yellow line inside its height range. Adjust Trigger offset from its left edge, Speed per tick, Height and Chase distance. Put a checkpoint before the trigger. Select the outline to edit the chase.

![The pressure plate and locked spike press](Preview/MarblePuzzle.png)

Rebuild the volcanic material with the same Unreal Python command as Spring Meadow, using `Tools/Marble.py` and `Tools/Marble.ush`.

### Environment

Choose **Course → Environment** in the right sidebar. The thumbnail is an example of the lighting and scenery in Unreal. Choose **Marble Vale**, **Spring Meadow**, **Sunbreak Coast**, **Angel Island · Jungle** or **Angel Island · Scorched** on a custom course. Spring Meadow adds a sandy bay, moving surf and cloud banks, distant ridges, gulls and 3D wildflowers. It hides the automatic coastal palms and turbines. Trees you placed remain visible. A Level 2 copy uses **Angel Island · Story** by default and changes scenery at its original fire event. A fixed jungle selection overrides that visual transition. All choices preserve the route, actors and collision. Publish and press **U** in Play to see your course.

Water zones include a curved far shore, a rippling surface, shoreline plants and submerged stones. The top border remains the gameplay waterline.

### Waterfalls and hazards

- In **Gameplay**, drag **Water zone** across the pool. The upper edge defines the waterline. Select a border to edit width or depth. The runner moves more slowly and falls more gradually underwater. **Waterfall** on the Background layer is visual only.
- Drag **Falling logs** down through a waterfall. The columns cycle every eight seconds. Adjust width, drop and count under Properties. A 624-unit drop works well with ten logs. Hold jump for height and jump again on landing to climb against the flow. Use **Motion** to preview spacing.
- Set **Width** and **Height** on floor and ceiling spikes or drag the yellow handles. Both start at 46 × 32 units and resize around the center of the base. Ceiling spikes point down.
- For a fish with **Default** behavior, drag the upper yellow handle or set **Jump height**. The dashed line runs from the starting point to the peak. Turn on **Motion** to preview the jump.
- Studio **Crumble** ledges support the runner for one second after landing. The free tip then gives way first.
- Select a **Boss** and set **Boss type** to **Airship** for aimed shots or **Fire Breather** for diving passes with three fireballs. Both release a finish pole after defeat.
- **Load published level** in Course restores the latest local publication. Ctrl+Z returns to the previous draft.

### Devices and goals

- Use **Side spring** or **Diagonal** and choose left or right under **Direction**. All springs share the same direction and impulse settings. Horizontal springs support the runner on top. Approach the colored face to trigger a launch.
- Drag a **Lift** to set travel. Drag its right edge or set **Width**. The other handle controls its destination.
- Place one **Finish pole** or **Boss**. Each replaces the previous goal. Set **Hits to defeat** and place the boss at the intended pole base. It flies above that point. After defeating it, touch the new pole to finish.
- Leave room for the finish pose on both sides of the pole. The runner stops 64 units past the sign. The board spins, then counts 100 points per ring and adds the time bonus to your score.
- Gale stores the fastest completed time for each compiled Studio layout in `Saved/CourseBest-*.txt`. The time comparison uses the previous personal best. A test spawn makes a run unranked. Changing the compiled layout starts a separate record. Older courses retain their finish until replaced or removed.
- Select **Boulder** and change **Rock height** or drag the upper handle to resize it from its base. The lower handle moves only the base. **Extend to floor** keeps the top in place and fits the base to the nearest surface below the center. **Rest on floor** preserves the height.
- **Crumble** automatically places the thick end against the closest supporting edge. Choose **Wall side** to override it when both ends touch a floor. The tip falls first.
- Place or drag a tree near the desired ground, floor or platform. **Support** lists surfaces at that X by height. Choose the surface that should hold the tree. A supported tree moves with its floor when you edit the layout. Select a tree and click **Attach monkey**. The branch and monkey follow the tree. Select a loose monkey and choose **Add tree under monkey** to fit a new background tree between its hands and the floor below. You can also attach it to the nearest tree. Drag the enemy away to detach it.

### Curves and underground routes in legacy layouts

- Add ground nodes at the ends of the section you want to shape. In Select mode, click the line between them. The selected edge turns yellow. Scroll up over it for a hill or down for a dip. Shift gives finer control. Ctrl+wheel zooms the view when no reference is loaded. You can also enter a signed **Midpoint offset** or choose **Reset curve**.
- The same controls work on floors, walls, platforms, ramps and cave floors. A ramp adds an upward impulse as you leave the right edge at speed. A platform allows entry from below. A solid floor also stops you from underneath.
- Drag **Cave** between two points on the surface for a curved underpass. Drag inside the soil to draw an underground segment. Match adjoining endpoints on the grid. Set **Clearance** to control headroom. The roof opens where it reaches the surface. Elsewhere the ground above remains playable. A fully enclosed room needs an entrance or a test spawn.
- For a fork, continue the surface with a platform over the opening or provide a jump to the upper lane. Keep adjacent passages separated by rock. Avoid crossing fixed level events and automatic tunnels. The editor cannot determine whether every jump or junction is playable.
- Use **Tunnel** for a guided ride. Match its entrance and exit to their respective floors. A map tunnel moves as one part. Move nearby rings and ground separately. Loops need a flat approach and sufficient speed.

![An underground route rendered in Unreal](Preview/GaleStudioCave.png)

### Layers and tracing

**Background** contains waterfalls, rock faces, trees and ferns. **Gameplay** contains collision, enemies, pickups, triggers and notes. **Foreground** places vegetation and rocks in front of the runner. Scenery does not collide. Select a layer to edit it. **Solo** hides other layers in the editor.

Choose **Reference** and load a PNG, JPEG or WebP. Change opacity from 0 to 100%, set the left and top coordinates and adjust width. **Fit course** matches the course width. **Move** lets you drag the image. Turn it off to resume editing. The image follows the map when panning and zooming. It stays in the current browser's local database. JSON stores its identifier and placement. Keep the original file for other browsers or devices. Unreal never renders the tracing image.

### Enemies, notes and saves

The 29 enemy previews use a first sprite frame and a substitute palette from the supplied Sonic 1 and 2 archives. Several sprites share a 3D model. Default behavior runs the selected model's existing routine. Other modes hold position, move one way or patrol on the ground or in the air. Drag to set a floor patrol. The dashed line shows its range. Ledges can cause earlier turns. The Motion preview is approximate.

Add **AI notes** at specific coordinates. Copy them into chat or refer to `Saved/Courses/Atelier-notes.txt` after publication. Notes do not execute commands.

The browser draft takes precedence on startup. Publishing replaces `Saved/Courses/Atelier.json`, `Atelier.track` and `Atelier-notes.txt` in the same folder. **Export** downloads a separate JSON copy. **Open** restores it. Keep backups outside Saved, which is ignored by Git and can be removed during cleanup.

### Classic Level Editor

[Classic Level Editor](ClassicLevelEditor.html) is the older standalone editor for simple .gale courses. Open it directly in Chrome or Edge. It embeds sample files and places rings automatically. For a first test, put a radius-130 loop at X 1900 and a boost at X 1610 on flat ground. Save a playable copy as `Saved/Courses/Custom.gale` or copy [NewCoast.gale](Examples/NewCoast.gale) there. Press **L** during Play to reload. A failed import keeps the previous course active. Packaged games use their own Saved directory.

## Installation

Install Unreal Engine 5.6 (tested on 5.6.1), Visual Studio with Game development with C++, MSVC v143, the Windows SDK and [Git LFS](https://git-lfs.com/). In WSL use a Windows-mounted directory such as /mnt/c/Games.

```sh
git lfs install
git clone https://github.com/webstylecenter/gabe.git Gale
cd Gale
git lfs pull
```

The repository is named gabe and the project is Gale.uproject. If assets under Content appear as tiny pointer files, run git lfs pull again.

1. Run **Start-Gale.bat** to build the Win64 editor and open Gale. For a custom engine location, check the launcher or use **Start-Gale-G.bat** for the configured G drive.
2. Wait for shader compilation. Unreal's Python plugin creates missing base materials on startup. No separate Python installation is required to play.
3. Select **Play → Selected Viewport** and click the game. The Entry map is empty before the game starts.

For a Visual Studio build, right-click Gale.uproject, generate Visual Studio project files and open Gale.sln. Build GaleEditor using Development Editor and Win64. For a Windows package, verify materials first, then use Platforms → Windows → Package Project. Keep the built-in course files in DirectoriesToAlwaysStageAsUFS.

## Controls

| Action | Keyboard | Xbox |
|---|---|---|
| Move or brake | A/D or arrows | Stick or D-pad |
| Jump attack, hold for height | Space | A |
| Roll or skip a spring on classic tracks | S or Down | B or Down |
| Charge a spin dash at rest | Hold S, tap Space, release S | Hold B, tap A, release B |
| Next / random after scoring | Enter / X | A / X |
| Restart | R | Menu |
| Pause and hide HUD | P | View |
| Published tab | 1–9, 0 for tab 10 | — |
| Original course | Shift+1–5 | RB cycles |
| Reload Studio / classic course | U / L | — |
| Toggle lightning | F | — |
| Toggle 75% / 100% render scale | Q | LB |

On Sunbreak Coast try D + S for the lower route. Release S at a spring for the upper route. Sunbreak spans 473.6 m horizontally. Angel Island spans 1,380.48 m. Actual travel varies by route. On classic courses the first lap of each loop earns 500 points. Aerial combos award 100, 200, 400 and up to 800 points. Each 100-ring threshold gives a life. A hit scatters up to 24 rings. With no rings a hit costs a life. Losing all lives restarts the run.

## Angel Island

![Angel Island entrance](Preview/IslandEntrance.png)

Press **2** to begin in the jungle. Land while holding Down to smash marked rocks. Roll into cracked walls at speed. Giant rings award 50 points. Jump onto a zip line and jump again to release. Jump again in the air for a fire dash, lightning jump or bubble bounce with the corresponding shield. Lightning attracts rings.

After three hits the first aircraft retreats and the forest burns. Either sluice switch drains the second-act pool. After the chase, the first shot breaks the left bridge. Defeat the boss and return to the center flag.

The terrain approximates the supplied maps. Tunnel sequences, bridge, goal and ring positions use supplied [Sonic 3 A.I.R.](https://github.com/Eukaryot/sonic3air) material by Eukaryot (GPLv3). Gale adjusts ring heights to its geometry. Boss timing, collision and the hollow tree are adaptations. The lower Knuckles route is omitted.

`python Tools/AngelIsland.py "<path to sonic3air_game.zip>"` generates Source/Gale/AngelData.inl from the ring tables, objects and foreground of layout_act2.bin. Generated data is included. The post-fire origin shifts by 0x2F00 and 0x80. The second map starts at 0x1080 in that frame. Straight tunnel sections follow 128-pixel blocks and S bends are interpolated.

| Sunbreak Coast | Amberwood Falls | Frostline Bay |
|---|---|---|
| ![Sunny coast](Preview/Weather-Sun.png) | ![Autumn foliage](Preview/Weather-Autumn.png) | ![Winter bay](Preview/Weather-Winter.png) |

## Art and rendering

The project uses DirectX 12, Shader Model 6, Lumen, hardware ray tracing, Virtual Shadow Maps and TSR. Check Rendering settings for hardware ray tracing, compute skin cache and path tracing. For performance tests use Standalone Game or a Development build at 3840 × 2160. Compare stat unit, stat gpu and stat scenerendering at both render scales. For stills pause with P, release the pointer with Shift+F1, select Lit → Path Tracing and let the view converge. Return to Lit and resume with P.

Weather.cpp controls lighting and precipitation. Tools/Weather.py contains weather and water shaders. CoastArt includes Nanite rocks and masked two-sided foliage. Studio.h constructs palm crowns, trunks and ridges. Height fog and transparent layers add depth. The older [coast preview](Preview/Coast-4K.png) shows an earlier version.

Poly Haven sources under [CC0](https://polyhaven.com/license) include [Rock Face 01](https://polyhaven.com/a/rock_face_01), [Rock Moss Set 01](https://polyhaven.com/a/rock_moss_set_01), [Coast Rocks 03](https://polyhaven.com/a/coast_rocks_03), [Fern 02](https://polyhaven.com/a/fern_02), [Grass Bermuda 01](https://polyhaven.com/a/grass_bermuda_01), [Cliff Side](https://polyhaven.com/a/cliff_side), [Leafy Grass](https://polyhaven.com/a/leafy_grass), [Mountainside](https://polyhaven.com/a/mountainside), [Palm Tree Bark](https://polyhaven.com/a/palm_tree_bark), [Aerial Grass Rock](https://polyhaven.com/a/aerial_grass_rock), [Brown Mud Leaves 01](https://polyhaven.com/a/brown_mud_leaves_01) and [Snow 02](https://polyhaven.com/a/snow_02).

For reimport, Tools/ImportCoast.py expects 4K FBX and JPG maps (diff, nor_dx, arm and foliage alpha) under Intermediate/CoastArt. Mountainside uses 8K. These files are only needed for import.

## Development and tests

Run **Test-Gale.bat** from an x64 Native Tools Command Prompt. With Node.js installed, the suite also tests editor conversion, the island layout, patrols, slopes, overhead clearance, cave traversal and moving platforms. Test layouts go to Intermediate/Checks.

- Sunbreak.h defines course geometry. Run.h and HillRun.inl handle movement and collisions at 60 Hz. GaleMode.cpp handles input, camera, HUD and scene construction. The renderer interpolates between steps and reuses nearby ring meshes.
- Atelier/compile.js samples ground curves and serializes the course for Source/Gale/Atelier.h. StudioScenery.inl builds cave walls using the same heights as gameplay.
- The Spring Meadow panorama uses the material in `Content/CoastArt/M_SpringMeadow.uasset`. To rebuild it after editing `Tools/SpringMeadow.ush`, run UnrealEditor-Cmd with the project path and `-run=pythonscript -script="<project>/Tools/SpringMeadow.py" -nullrhi -unattended`. Studio.h generates the foreground flowers and turf.
- For camera checks, run UnrealEditor.exe with the absolute .uproject path and `-game -windowed -ResX=1600 -ResY=900 -GaleLevel=2 -GaleStill`. Use `-GaleView=6490 -GaleSteps=57` for the tree, `-GaleView=11487 -GaleSteps=205` for the flamethrower, or X 12364 and 21750 for tunnel views. Use `-GaleLevel=6` for Studio. The editor-only flag `-GaleStudioPreview` reads Intermediate/Checks/Layers.track instead of the published course.
- Optional Blender previews use `cl /std:c++20 /EHsc /O2 Tools\Export.cpp`, then Export.exe and `blender -b -P Tools/Preview.py -- loop 1440` or `-- ride 1120`. These overwrite Coast.obj and Coast.mtl. Blender is not required for gameplay.

## Troubleshooting

- For build errors check the first compiler error and %LOCALAPPDATA%/UnrealBuildTool/Log.txt. Verify the SDK and engine version.
- For missing materials check Output Log for LogPython and ShaderCompileWorker. Enable Python Editor Script Plugin, Editor Scripting Utilities and Procedural Mesh Component. Run Content/Python/init_unreal.py through Tools → Execute Python Script. Rename incomplete materials first if you need to preserve them.
- For missing input use Play instead of Simulate, click the viewport and try D and Space. Check Windows controllers with joy.cpl.

[Visual Studio setup](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects?application_version=5.6) · [Path Tracer](https://dev.epicgames.com/documentation/en-us/unreal-engine/path-tracer-in-unreal-engine?application_version=5.6)
