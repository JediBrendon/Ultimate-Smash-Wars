# Ultimate Smash Wars

A fan-made, Smash-style platform fighter with Star Wars characters. 44 fighters (174 skins) (each a low-poly 3D character model in PS1 style, with a 17-move set, four alt specials and their own
Final Smash), 22 arenas with hazards, items, CPU rivals with 9 difficulty levels, Classic ladder, Survival, unlockable fighters and
records, training mode, per-fighter voices and sound effects, Darth Vader's breathing, arena ambience, and an original orchestral
soundtrack that loops. Everything (art, sound, music, code) is generated or written for this project: there are no ripped assets and no
film audio. Unofficial fan project, not for sale.

![screenshots](docs/screenshots.png)

## What is verified and what is not (please read)

| Part | Status |
|---|---|
| Game engine (`game.c`, `ai.c`) | Stress-tested: 880 CPU-vs-CPU matches (items on) across all 22 stages, about 2 million frames, built with AddressSanitizer + UBSan, 0 failures. Every one of the 43 Final Smash variants was fired and checked for damage. |
| Whole app (menus, modes, battle) | Scripted playthroughs with screenshots of the main menu, Classic, difficulty, character select (locked fighters), run screen and records, plus random-input runs under the sanitizers. |
| Sound and music | Synthesized in code; every fighter voice, 9 music tracks and 22 ambiences were rendered offline and measured (no clipping, no silent variants, steady levels). **Not listened to by a person**, so judge the musical quality yourself. |
| **PC window (SDL2)** | **Only smoke-tested**: compiled against a minimal stand-in header and run 900 frames with SDL's *dummy* video/audio drivers. Real window, audio, keyboard, mouse and gamepad were not tested. |
| **Nintendo 3DS build** | An earlier sprite-sheet version was built through GitHub Actions and ran well on a New 3DS XL, but its sprites glitched. **The current version draws every fighter as a PS1-style 3D model and has not been built or run on a 3DS yet**; it passed a syntax check against stub headers only. A fighter averages about 840 triangles at full detail (about 475 in FAST, at most 1,453 for Grievous). Matches with 3 or 4 fighters switch to the light models automatically, and Options has a Model detail switch (FULL / FAST). If the 3DS is slow, use FAST. |

## Play it

### Windows (.exe)
1. Install [MSYS2](https://www.msys2.org), open the **MSYS2 MinGW64** shell, then:
   `pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL2 make python mingw-w64-x86_64-python-pillow mingw-w64-x86_64-python-numpy`
2. `cd` into this folder, then `cd pc && make lsw`. That creates `lsw.exe` and `assets.pak` (run `python3 ../tools/pack_assets.py` first if `pc_assets/assets.pak` is missing).
3. To share it, copy `lsw.exe`, `assets.pak` and `SDL2.dll` (from `C:\msys64\mingw64\bin`) into one folder.

### Linux / macOS
Install SDL2 development files (`sudo apt install libsdl2-dev` or `brew install sdl2`), then `cd pc && make lsw && ./lsw`.

### Nintendo 3DS / New 3DS XL (Homebrew Launcher, or Citra emulator)
Full step-by-step guide: **`README_3DS.txt`**. Short version, pick one way to get `lsw.3dsx`:
- **GitHub (nothing to install):** upload this folder to a new repository (include the hidden `.github` folder), open **Actions -> Build 3DS -> Run workflow**, download the `lsw-3ds` artifact.
- **Docker:** Windows: double-click `BUILD_3DS_WINDOWS.bat`. Mac/Linux: `sh build_3ds_docker.sh`. Output: `SD_CARD_COPY_THIS/3ds/lsw/lsw.3dsx`.
- **devkitPro:** `dkp-pacman -S 3ds-dev`, then `make -f Makefile.3ds`.

Copy the `3ds` folder to the root of the SD card, then start **Ultimate Smash Wars** from the Homebrew Launcher (Citra also opens `lsw.3dsx`).
Sound needs `sd:/3ds/dspfirm.cdc` (dump it with DSP1 / Rosalina). Without it the game runs silently.
Saves go to `sd:/3ds/lsw/save.bin`. The New 3DS CPU speed-up is switched on automatically.

## Controls

| | 3DS | PC player 1 (left side) | PC player 2 (right side) |
|---|---|---|---|
| Move | Circle Pad / D-Pad | W A S D | Arrow keys |
| Jump (the only jump button) | X | H or C | / |
| Attack / confirm | A | F or Z | , (comma) |
| Special / back | B | G or X | . (period) |
| Shield | L, R, ZL, ZR | Q, E | Right Shift, Right Ctrl |
| Pause / start | START | Enter | Enter |
| Random pick | SELECT | Tab | Backspace |

Gamepads work on PC (A attack, B special, X jump, bumpers shield, triggers smash). Mouse clicks on the lower screen act as the touch screen. F11 = full screen, Esc = quit.
Menus accept every controller, so any pad can navigate. PC smash keys: P1 R or Left Shift, P2 ' (apostrophe) or Right Alt.

Moves (21 per fighter): attack = jab / dash attack; direction + attack = tilts (up, down, forward); **Up is only a direction** and **X is the only jump button** (press it again in the air for a double jump); hold **ZL/ZR (smash)** or flick the stick + attack = smash attacks; in the air attack gives neutral/forward/back/up/down aerials;
B = neutral special, side/up/down + B = the other three specials. **Hold ZL/ZR and press B (with a direction) for the four ALT specials** (they cost more Force; the select screen shows them while you hold ZL/ZR). Shield + attack = grab. Shield + left/right = roll, shield + down = spot dodge,
shield in the air = air dodge. Shield + special with a full gold bar = Final Smash. Walk over an item to pick it up, press attack to use it.

## Sound and music
- **Voices:** every fighter has their own voice set (attack effort, hurt, KO, intro, win): human, Vader's deep rasp, Yoda, Wookiee roar, Hutt laugh, droid beeps (R2-D2), masked/helmeted, Grogu, Jar Jar, Ewok and more.
- **Vader's breathing** loops while he is in a match, on the title screen and when you hover him in character select.
- **Weapons:** each lightsaber hums at its own pitch (double-blade, dual and crossguard variants), plus pistol, rifle, bowcaster, rocket, chain-gun, slingshot, zapper, saber clash, counter, cut and flamethrower sounds, panned by where the fighter is on screen.
- **Ambience:** each of the 22 arenas has its own background bed (wind, rain, crickets, machinery hum, rumble).
- **Music:** 9 original loops (title, menu, 6 battle themes shared across the arenas, results) in a heroic orchestral style: brass, horns, strings, harp, choir and drums.
  They are **not** film themes and do not quote them; they are in the genre, with the same instruments and kinds of chords.

## Game modes
- **VS Battle**: 2 to 4 fighters. Each slot is Human, CPU (levels 1-9) or Off, 1-9 stocks. 3DS has one controller, so one human plus CPUs; PC supports up to 4 humans.
- **Classic**: pick a difficulty (Easy 3-ish, Normal, Hard, Expert CPU range), then fight an 8-round ladder, each on a new arena. The last round is a boss (Palpatine, or Vader if you are Palpatine). Continues are limited. Clearing it unlocks fighters.
- **Survival**: one set of stocks for the whole run; damage carries over, you heal a little after each win. Best streak is saved.
- **Training**: your fighter against a dummy. The pause menu switches the dummy between standing still and CPU levels, shows hitboxes, last-hit damage and combo counts.
- **Records**: matches, wins, KOs, falls, Final Smashes, saber cuts, Classic clears, and the list of fighters still locked with what unlocks them (the UNLOCK ALL button, pressed twice, opens everyone).
- **Unlocks**: 12 fighters are available at start; the other 28 unlock through wins, matches played, KOs, Classic clears, saber cuts and similar goals. Locked fighters show as silhouettes.
- **Items** (Options: OFF / LOW / MEDIUM / HIGH): Bacta tank (heal), stim (speed), shield bubble, kyber crystal (Force), thermal detonator, blaster, bat/saber, proximity mine.
- **Final Smash**: dealing and taking damage fills the gold meter. Every fighter has a unique one: fly-bys (Falcon, gunship, Slave I, X-wing, TIE...), rushing cinematics, rain of fire, storms, vortexes, super forms and heals.
- **CPU levels**: 1-3 Easy, 4-6 Normal, 7-8 Hard, 9 Expert. Higher levels react faster, shield, dodge, counter, grab, recover off stage, pick up and use items, and use Final Smash more often.
- **Options**: music and sound volume, starting stocks, screen shake, items, model detail (FULL / FAST), camera (TRACK / WIDE).
- **Camera**: TRACK (default) stays close on the first human player (or the first fighter when everyone is a CPU) and pulls back only as far as needed to keep the others on screen; WIDE frames everybody like before.
- **Arenas**: every platform has a perspective floor surface with tile seams and speckle, so fighters stand in the arena; fighters on the ground cast a shadow.

## Arenas (22)
Pick one on the bottom-screen grid (D-pad or touch; tap twice to confirm) or choose Random.

| Hazard arenas | |
|---|---|
| Death Star Trench, Geonosis Arena, Starkiller Base | turbolaser / cannon lanes with a "!!" warning |
| Theed Generator, Exegol | alternating laser or lightning gates over the floor |
| Mustafar | rising lava |
| Hoth | icy floor and blizzard gusts |
| Cloud City | carbon-freeze shaft |

| Terrain arenas | |
|---|---|
| Tatooine, Jedha | sandy, slippery footing (Jedha has rising and sinking lifts) |
| Kamino, Dagobah Swamp | wet or muddy footing (rain and mist) |
| Endor Forest, Kashyyyk, Naboo Palace, Coruscant Skyline, Sail Barge, Yavin 4 Temple, Scarif Beach, Takodana Castle, Mandalore, Battlefield | different platform layouts and moving platforms |

## Project layout
```
source/   portable game: game.c (rules), ai.c (CPU), app.c (menus), render.c (battle drawing), model.c (live character models), ui.c, synth.c (all sound),
          data_gen.c (generated fighter data), plat.h (the only platform interface),
          soft.c + main_sdl.c + main_headless.c (PC), main_3ds.c (3DS)
gfx_pngs.tar   the remaining images (backgrounds, portraits, logo, font) in ONE archive (keeps the project under 100 files; the builds unpack it themselves): 123 smooth anti-aliased fighter sheets (incl. Maul cut-saber sheets), portraits, 22 backgrounds (+ thumbnails), logo, font (the .t3s texture recipes are generated by the 3DS Makefile)
pc_assets/assets.pak   all gfx packed for the PC build
tools/    Python generators: art.py (poses), looks.py (fighter looks), gen_models.py (-> model_data.h), kits.py + kits_alt.py (movesets and alt specials), portraits_to_png.py, ui_assets.py, make_assets.py, gen_data.py, gdata.py, pack_assets.py, make_icon.py,
          compose.py (writes source/music_data.h, the music)
          gd_src/ holds the original GDScript prototype data the generators read
pc/       Makefile, model_sheet.c / pose_sheet.c / make_portraits.c (render the models to images without a window), test_sim.c (engine stress), test_ai.c (CPU balance), test_audio.c (renders every sound and track, checks levels), monkey.c (random input), stub headers used for compile checks only
```
Regenerate: `python3 tools/gen_data.py` (movesets), `python3 tools/gen_models.py` (model looks and poses), `python3 tools/make_assets.py` (backgrounds, logo, font; needs Pillow + numpy). Portraits: build `pc/make_portraits.c` with `source/model.c` and `source/soft.c`, run it, convert with `tools/portraits_to_png.py`. Then put the PNGs in `gfx/`, run `python3 tools/pack_assets.py` and `tar cf gfx_pngs.tar gfx/*.png`.

Tests: `cd pc && make tests`. Headless screenshot run: `make lsw_headless` then `./lsw_headless ../pc_assets/assets.pak script.txt outdir`.
(Script commands are listed at the top of `source/main_headless.c`.)

## Known limits
- Many of the 40 move sets are built from shared templates with per-fighter timings, hitboxes, specials and Final Smashes, so some fighters feel related. All 40 do have full 17-move kits.
- Balance is tuned by CPU matches only; the CPU rarely uses some up-moves and jab chains, so those are less tested.
- No online or wireless play and no C-stick support on 3DS (use ZL/ZR for smash).
- Art is procedural. Fighters are **PS1-style 3D models** built every frame from the posed skeleton: tapered prisms for limbs, low-poly ellipsoids for heads and helmets, boxes for armour and boots, flat quads for cloaks and robes. The model is turned about 35 degrees toward the camera, tipped slightly toward the camera, lit by one fixed light with smooth (Gouraud) shading across each limb and head, cast onto the floor as a shadow, back faces are culled, polygons are depth-sorted like the PS1's ordering table, vertices snap to whole pixels (the PS1 wobble) and colours are cut to 15 bits. Faces, visors and trim are flat decals laid on the head surface. Only `gfx_trif` is needed from the platform, so PC, tests and 3DS share the code. Accuracy to the characters is moderate: they are simple low-poly figures built from each fighter's colours, hair, helmet and gear.
- Audio is synthesized, so voices are stylised sounds rather than recorded speech, and the music is a code-written arrangement, not a recording.

## Remake: models, jetpacks, props (latest)
- **Models rebuilt:** joints (shoulders, elbows, knees), tapered torso with collar and shoulder yoke, hands with curled fingers and thumb, layered boots (cuff, shaft, foot, toe cap, sole), 3-ring ellipsoid heads, armour plates for armoured fighters, belt pouches, holsters, fur tufts, Grievous's ribs, Vader's chest panel with buttons. Up to 1,453 triangles per fighter (see `source/model_body.h`).
- **Weapon assets:** each weapon is its own mesh. 10 lightsaber hilts (plain, Vader ribbed, chrome, curved Dooku, cross-guard Kylo, Mace long, short, Maul double, reverse-grip short, Grievous grey) and 10 blasters (DL-44, E-11, DC-15, Westar-34, EE-3, bowcaster, pistol, long rifle, heavy repeater, Wicket's spear). Each fighter uses a fixed pair via `SABER_OF[]` and `BLASTER_OF[]`.
- **Grievous** carries green AND blue sabers: his two main hands and two extra arms alternate colours (the second colour is blue, or green if his skin is already blue).
- **Jetpacks:** Boba Fett, Jango Fett and the Mandalorian wear a modelled pack (tanks, nozzles, rocket nose on Boba) with animated flames. **Hold X (jump) in the air after your double jump** to fly. Thrust is capped (about 125 px/s up), holding Down hovers, fuel is 100 and drains in about 1.5 seconds, and it refills on the ground or on a ledge. A fuel bar shows above the fighter when it is not full. CPUs use it to get back to the stage.
- **Arena props:** all 22 arenas have 3D set dressing (columns, trees, towers, domes, crystals, torches, consoles, turrets, banners, pipes, an AT-AT on Hoth, a pyramid on Yavin 4...). The tables are in `PROPS[]` in `source/render.c` and the meshes are in `source/props.h`. `pc/stage_shots.c` renders every arena to PPM files for checking.


## Rebuild v3: Teras Kasi-style models, bigger camera, baked 3D backdrops (latest)
- **Models:** every fighter is rebuilt with lathed (smoothly profiled) torso, limbs, neck and skull, baked ambient occlusion and a specular term, plus heroic proportions (bigger head, hands and boots).
  Average about 1,630 triangles per fighter in Full and about 740 in Fast (Grievous is the heaviest at about 2,400). 3 or more fighters switch to Fast automatically.
- **Camera:** the tracking camera zooms in closer (cap 1.25), so fighters are larger on screen. Options -> Camera: TRACK/WIDE.
- **Backdrops:** all 22 arenas are now baked from small 3D scenes (pc/bake_bg.c + pc/bake_core.h: perspective camera, z-buffer, Gouraud lighting, fog, glow, 3x supersampling).
  Rebuild them with: gcc -O2 pc/bake_bg.c -lm -o bake_bg && ./bake_bg outdir  (writes bg0..bg21.ppm; convert to PNG and re-tar).
- **Portraits** are re-rendered from the new models.
- Not verified: this version has not been built or run on a 3DS. If it runs slowly, set Model detail to FAST in Options.

### Hair and Boba Fett pass
- **Hair:** rebuilt as its own system (`build_hair` in `source/model.c`): a crown cap, a back and side mass, fringe, strand ridges, and styles for Leia (side buns and braid), Rey (stacked buns), Padme (nape coil and braids), ponytail, long, curly (Finn), shaggy (Luke, Han, Anakin, Ezra) and sleek (Thrawn, Dooku). Styles are set in `tools/looks.py` and listed in `tools/gen_models.py`.
- **Boba Fett:** per-part armour colours (yellow pauldron and knees, red gauntlets, pale suit, green chest plate and helmet) from the reference photos, via the `g_pl_*` colours in `source/model_body.h`.
- Mace Windu, Maul and Ventress stay bald on purpose (canon). Ahsoka has montrals and lekku instead of hair.

### Reference pass (costume accuracy)
Colours and gear were taken from the 501st Legion costume reference library (text descriptions) for: Cad Bane (blue skin, brown duster and hat), Ventress (pale skin, midnight-blue top, gold-tan tabard), Fennec (black kit, orange bracers and kama, brown ponytail), Revan (black robes, bronze chest piece, red drape), Bossk (mustard flight suit, white vest, brown scales), Thrawn (white uniform, gold epaulets, blue skin), Phasma (chrome with black gaskets), Greedo, Jango (silver with blue gauntlets), the Mandalorian (dark beskar, grey cape), the 501st clone (blue shoulders and knees), Lando (blue Bespin cape) and others. See `tools/looks.py` and the `g_pl_*` overrides in `source/model_body.h`.

### Reference pass 2
Added from the 501st Legion and Rebel Legion costume pages: Han (black vest, navy trousers with the red Corellian bloodstripe), Luke (white tunic, tan trousers and boots), Maul (bone-coloured horns), Dooku (dark brown cape), Mace (light-brown robes, cream trousers), Qui-Gon (beige robes, brown trousers), Ahsoka (Clone Wars maroon and pale pink, orange skin), Finn (dark red jacket), Chewbacca (auburn fur, dark brown bandolier), Rey (grey vest). Not researched because the sources had no appearance detail: Yoda, Jabba, Grievous, R2-D2, Jar Jar, Wicket, Grogu, Padme (they keep the earlier look).

### Reference pass 3 (two or more sources each)
Every fighter that had not been changed yet was checked against at least two sources (501st Legion and Rebel Legion costume standards, Hot Toys / Sideshow product descriptions, BrickLink and Wikipedia where they carried detail). Image-search results were only used as a pointer, because they return titles, not descriptions.
- **Padme:** both sources describe the Attack of the Clones arena outfit as off-white (jumpsuit/leggings and top, cream cape, silver arm cuffs, ivory boots and belt), so she is no longer in the magenta dress.
- **Palpatine:** skin must have no green or blue tint (it was greenish), inner robe charcoal, black outer robe, yellow eyes.
- **Obi-Wan (RotS):** beige tunic and tabard, red-brown under-tunic and boots, dark brown belt.
- **Anakin (RotS):** brown tunic, brown under-tunic and brown robe, dark brown boots and belt.
- **Leia (ANH):** white hooded gown with a silver belt.
- **Kylo Ren (TFA):** gunmetal mask with chrome ridges round the eye slit and no red visor, all-black layers.
- **Vader:** black leather belt (ANH/ROTJ standards); the rest already matched.
- **R2-D2:** darker blue panels on a white aluminium body.
- **Jabba:** dark olive-green body, beige face and belly, orange eyes, dark red mouth.
- **Grievous:** grey cape (Hot Toys), yellow eyes, two green and two blue sabers (already in).
- **Yoda:** beige robe, dark brown tunic and obi, green skin.
- **Jar Jar:** orange-tan skin, yellow-orange eyes, brown vest, skirt and trousers.
- **Ackbar:** salmon skin, white uniform with white boots and belt. Sources disagree here (a costume guide says an olive vest and brown boots), so the vest is a cream-khaki compromise.
- **Wicket:** weathered brown hood. **Grogu:** already green skin with a beige robe; sources agree.
Limits: the sources are text, so shapes (Jabba's body, Chewbacca, faces) are unchanged; there are still no painted textures.


## Face, head and hair rebuild (latest)
- Heads are built on one shared skull profile; eyes, brows, nose, mouth, scars, beards and tattoos are placed on that surface, so features no longer float.
- Hair is a cap plus back and side mass plus fringe locks, drawn over the skull so no skin shows through. Styles: short, long, sleek, ponytail, curls, shaggy, wisps, Leia buns and braid, Rey loops, Padme braids.
- Darth Maul: red skin, black eye bands, cheek swooshes, forehead and chin stripes, bone horns. Ventress and Ahsoka have their own face markings. Cad Bane has his tubes.
- Helmets use a rounder crown with larger visors. Hoods have a lower brim and side drapes.
- Still flat-coloured low-poly (no painted textures). Not built or run on a 3DS.

### Hood, hat and Mandalorian helmet pass
- Palpatine's hood is a taller, swept-back peaked cowl with a shadow band across the brow and side drapes.
- Cad Bane's hat has a wide drooping brim, a tapered crown and a dark band.
- Mandalorian-style helmets (Mando, Jango, Boba) have a squarer jaw, a larger T-visor and smaller ear caps.

### Arena backdrop rebuild (reference pass)
All 21 non-Battlefield backdrops in pc/bake_bg.c were rebuilt with more landmarks (rebuild: gcc -O2 pc/bake_bg.c -lm -o bake_bg, run it, convert the PPMs to PNG, make 80x36 thumbnails, re-tar).
Theed Generator has the shaft, six laser gates and a lit pit; Cloud City is pastel clouds around a ringed cream tower with brick-red cloud cars; Hoth has Echo Base, a shield dish and three AT-ATs; Geonosis has the arena wall and red spires;
Naboo has sandstone towers with green domes and brass trim; Jedha has the old city with a Star Destroyer overhead; Yavin 4 has the stepped Massassi temple under the gas giant; and so on for every arena.

### Effects, animation and audio pass
- **Effects:** hit star-flashes, glow, shock rings and gravity sparks; dust puffs on running, jumping and landing; saber swings leave a filled, fading ribbon; new particle kinds (glow, smoke, star) in render.c.
- **Animation:** idle breathing and weight shift, head lag when speeding up or braking, forward lean when running, lean with vertical speed, a landing squash that scales with fall speed, and a flinch on hit.
- **Audio:** Vader's respirator is rebuilt (rasping inhale, valve clack, deeper pumped exhale); saber impacts have a longer metallic ring and an electrical sizzle; the saber hum has a slow tremolo.
- pc/fx_shots.c renders battle frames with these effects for checking (build like pc/stage_shots.c).

## Grievous's blades and smooth edges
- **Grievous:** his four sabers now read as two pairs. The main pair (one green, one blue) points where the attack points; the spare pair (blue, green) is thinner and shorter and is held up and away from the main pair, never aimed down through his legs. Colours stay two green and two blue.
- **PC edges:** everything is drawn at 2x size and averaged down when the frame is read, so model, effect and shape edges are smooth. Set `-DLSW_SS=1` in `pc/Makefile` to turn it off if the PC build is slow.
- **3DS edges:** the top screen is drawn at 800x480 and the display transfer averages it down to 400x240 (`SS3DS := 1` in `Makefile.3ds`). This has never run on a real 3DS. If the top screen is black or the game crashes at start, change it to `SS3DS := 0` and rebuild. It also costs frame rate, so tell me if a match stutters.

## Jabba, Hoth walkers, Grievous and the new UI
- **Jabba:** rebuilt from reference photos as a long slug with a tail that curls up at the tip, an olive back, a round tan belly, a tan folded head with heavy brow, orange eyes, wide mouth and lips, and dark green arms resting on his belly.
- **Hoth AT-ATs:** the backdrop walkers (`atat()` in `pc/bake_bg.c`) and the 3D prop in front (`prop_walker` in `source/props.h`) now have angled two-part legs, knee discs, round feet, a long panelled hull with grime, a boxy head with the red chin stripe, and twin chin guns.
- **Grievous:** cream armour and a bone skull with red eyes and dark grooves, on a grey frame, no cape. Every one of his four blades now points up (`grv_up` in `source/model_body.h`).
- **UI:** angular holo-panels with cut corners and scanlines, gold buttons with chevrons and a pulse, blue console buttons, segmented bars, a cinematic vignette, and a three-layer drifting starfield with shooting stars (all in `source/ui.c`).
- `pc/app_shots.c` is a harness that drives the real app and saves top and bottom screens (`app_shots assets.pak outdir seed frame...`).

## "The 3DS still shows the old models"
The game now prints `BUILD 3D-MODELS 1210-04` in the top-left of the title screen. If you don't see that text, the console is running an older build.
Usual causes: the repo still has old files (re-upload the whole `source` folder, `BUILD_ID.txt` and `Makefile.3ds`), two copies of the project are in the repo (the workflow now builds the one with the newest `BUILD_ID.txt` and says which in the Annotations box), or an older `lsw.3dsx` is still on the SD card (delete `sd:/3ds/lsw/` and copy the new one).
The Makefile also stops with a clear message if `source/model.c` is an old version.

## Lighting and shader effects (build 1210-05)
Fighters are lit per vertex from a lighting environment that each arena sets (`STAGE_ENV` in `source/render.c`): key-light colour and direction, hemisphere ambient (sky above, bounce light below) and a back-rim light. Moving point lights come from lightsabers, blaster bolts, hit sparks, jetpack flames and Final Smashes. Arenas react: Mustafar's lava glow breathes, Exegol and Kamino flash with lightning, Starkiller Base pulses red alert. Blades get a soft bloom glow, and each arena has a ground haze and a screen-edge vignette.
This is all done in code on the CPU (the same triangles are drawn on PC and 3DS). It is not GPU shader code: that would need a PICA200 shader and a render-to-texture pass for the 3DS, which can't be built or tested here.
Options -> Lighting: FULL (default) or BASIC (the older flat shading, no glow, haze or vignette). If a busy match slows down on the 3DS, set it to BASIC.

## Textures and polish (build 1210-06)
- **Surface materials:** every arena floor and slab face has a procedural material (stone, metal, sand, ice, cracked rock, earth/wood): chips, hairline cracks, scratches, rivets, wind ripples, ice cracks and sparkles, glowing lava or Sith-purple cracks, grain, moss. They are drawn in the floor's own perspective and stay attached to moving platforms. See `plat_texture` / `face_texture` in `source/render.c`. They switch off with Options -> Lighting: BASIC.
- **Fighters:** stable per-vertex grain (wear and mottling, no shimmer) and a minimum ambient light so dark arenas no longer swallow dark costumes.
- **Backdrops:** `tools/polish_bg.py` adds local contrast, a light unsharp mask and fine film grain to the 22 baked arena backdrops and rebuilds the stage-select thumbnails. It has already been applied to `gfx_pngs.tar` (the tar carries a `gfx/.polished` marker so it can't be applied twice). If you re-bake the backdrops, re-tar the fresh PNGs and run `python3 tools/polish_bg.py gfx_pngs.tar` again.

## Skins accuracy pass (build 1210-07)
- Skins can now change more than robe and blade colour. `tools/looks.py` has a `SKIN_OVER` table (per fighter, per skin 0/1/2) that is applied after the colour remap and can override skin tone, hair, helmet, cloak, belts, gloves, sleeves, flags (tattoos, scars, horns) and the model style. A value of `None` removes a key.
- About 80 of the 121 skins were reworked from costume descriptions (501st / Rebel Legion libraries) plus my own knowledge. Savage-Opress style Maul now has yellow skin, charcoal tattoos, nine horns, a black sleeveless vest and gunmetal gauntlets. Tattoo ink follows the skin tone.
- After editing `SKIN_OVER`: `python3 tools/gen_models.py`, then re-render portraits (`pc/make_portraits`) and replace `gfx/portraits.png` inside `gfx_pngs.tar` without re-running `polish_bg.py`.

## Clone troopers and Cyborg Maul (build 1210-08)
- Clone trooper skins are driven by the skin's `vest` colour: no vest = Phase I all white; a vest colour paints the helmet stripes, ear caps, pauldrons, knees and vambraces (501st blue, Cody yellow). The helmet has a T-visor, brow ridge and vocoder bars, and the undersuit between plates is black. Cody also wears a kama.
- Maul's Cyborg skin (`cyborg=True` in `SKIN_OVER`) has a red torso, a segmented metal collar, gunmetal pauldrons and vambraces, and mechanical legs: armoured thigh, knee disc, thin ribbed shin and a clawed foot. It starts with ONE full-length blade (`model_draw(..., cut = 2)`); `cut = 1` is the short broken stub after a mid-match saber cut.

## New weapon models and clone kit (build 1210-09)
- `source/model_body.h` now holds a 15-model blaster library (DL-44, E-11, DC-15A, Westar-34, EE-3, bowcaster, sporting pistol, scoped rifle, rotary repeater, spear, DC-17, DT-12, X-30, F-11D, DLT-20A) and 15 lightsaber hilts (one per fighter style: Luke, Vader, Anakin, Obi-Wan, Qui-Gon, Mace, Yoda, Dooku curved, Maul double, Kylo cross-guard, Rey wrapped staff, ...). `BLASTER_OF[]` / `SABER_OF[]` map each fighter to one.
- `model_weapon_preview(is_saber, kind, x, y, scale, colour)` draws one weapon on its own (used to make the weapon sheets).
- Clone troopers gained a codpiece, rear plate, belly gaps, chest vents, ammo pouches and rank dots, and a hip holster. The Commander skin has fully coloured arms (the `accent` colour).

## Build 1210-10 (SABERS CLONES): lightsaber hilts and clone paint zones
- `saber_hilt` now has 20 styles, one per saber user: Luke 10, Vader 1 (control box), Anakin 2 (alloy, black rubber ribs), Dooku 3 (three-segment curve), Kylo 4 (vents, wiring, crossguard), Mace 5 (electrum bands), Obi-Wan 11 (polished, notched choke), Qui-Gon 12 (plain black ridged), Rey 13 (repaired Skywalker hilt: leather strap and weld marks), Yoda 14 (studded chrome, black trim), Ventress 15 (curved, small guard), Revan 16 (bronze and gold), Ezra 17 (blaster grip), Palpatine 18 (silver and black, red bands), Maul single 19 (Cyborg skin), plus Maul double 7, Ahsoka 8, Grievous 9.
  Details came from text descriptions (starwars.fandom, theorysabers, korbanth, starwars.com databank); anything those pages did not say is from memory.
- Clone paint zones: `vest` = pauldrons and helmet stripe, new `paint2` = forearms, knees, thigh band, shin stripe, `paint3` = chest bar, belly band, rank dots and helmet cheek marks. Skins: Phase II white, Captain Rex 501st (blue), Commander Cody 212th (orange, yellow bars, kama).
- New colour slots `MC_PAINT2`, `MC_PAINT3` (`tools/gen_models.py` COLS and `source/model.h` enum). Skins are still limited to 3 per fighter.

## Build 1210-11 (HD GUNS): HD detail, accurate guns
- Options -> Model detail is now FULL / HD / FAST. HD adds facets and a smoothed (Catmull-Rom) ring between every pair of limb/torso rings, about 2x the triangles (avg FULL 2,180, HD 4,650, FAST 950; peak HD 6,340). It is used in every menu, and in 1v1 battles on the PC only; 3-4 fighters always use FAST, and the 3DS never uses HD in battle.
- `MAX_TR` raised from 2,600 to 7,000: FULL fighters peaked at about 2,930 triangles (Grievous), so the old cap silently dropped the last pieces drawn. 3DS `MAX_CMDS` raised from 9,000 to 12,000 (C2D_Init allows 13,000).
- Blasters: 17 models. New: MK sniper (Fennec, with the hidden stock blade) and Amban phase-pulse (Mando: fork resonator, brown stock). Reworked: EE-3 (short shrouded barrel, scope, solid stock), bowcaster (crossbow limbs ending in orbs on a blaster frame), DT-12 (big side power cell). Jango's Westar-34 is silver. Mapping (`BLASTER_OF`): Han DL-44, Boba EE-3, Chewbacca bowcaster, clones DC-15A, Leia/Lando/Padme/Ackbar Defender-style pistol, Mando Amban, Jango Westar-34, Cad Bane DT-12, Greedo DT-12, Bossk and IG-88 DLT rifles, Phasma F-11D (chrome), Fennec MK sniper, Wicket spear, Thrawn pistol. Unused for now: rotary repeater, X-30 Lancer, DC-17.
- Animation: poses were already eased frame to frame (`model_pose_ease`), so no extra blending was added.
- PC supersampling can be raised with `-DLSW_SS=3` for a cleaner window image (more CPU).

## Build 1210-12 (VADER BRAID): Battle Damaged Vader and padawan braids
- Vader has a 4th skin, **Battle Damaged** (Options-free: pick it with X/Y on the character select screen). Everyone else still has 3 skins, so the game now has 121 skins.
  Look: helmetless bald scarred head with the black neck collar, burnt/torn cape hem, a chrome prosthetic leg with exposed red wiring, scarred flesh showing through the chest plate and on the other thigh, red saber.
  It is built from the Hot Toys "Battle Damaged" reference photos; the torn lower tunic and the gold-looking hand in those photos are NOT modelled.
- Code: `skin_count(preset)` / `skin_label(preset, skin)` in `source/game.c` (the data tables still hold 3 skins, the 4th name lives in `skin_label`); `MODEL_SPECS` is now `[MODEL_N][4]` and slot 3 is a copy of skin 0 for everyone but Vader (`tools/gen_models.py`). New model flags `MF_DAMAGED` and `MF_BRAID` (`source/model.h`).
- Padawan braid (`MF_BRAID`): a thin plait behind the ear with blue and red thread wraps, a yellow bead and a loose tuft. Applied to the skins named "Padawan": Obi-Wan, Anakin and Ezra (skin 0 of each, via `SKIN_OVER` at the end of `tools/looks.py`). Ahsoka has no padawan skin, so she has none.
- Portraits and the art archive were re-rendered (the braids show in the Obi-Wan, Anakin and Ezra portraits).

## Build 1210-13 (DETAIL): bigger models, more garment detail
- Fighters are drawn 16% larger on screen (`MODEL_VIS` in `source/render.c`); hitboxes and physics are unchanged, so the figures stand a little taller than their hurtbox.
- New garment detail (all skipped in FAST detail, so 3-4 fighter matches cost nothing extra): cloth folds down each robe panel plus a darker hem trim, a darker shoulder yoke/collar band on every non-armor, non-fur body, two belt pouches on every belted fighter, and strap rings on non-armored boots.
- Triangles per fighter: FULL avg 2,320 (was 2,180), HD avg 4,820, FAST avg 960; peak HD 6,464 against the 7,000 cap.
- Still no real textures: the 3DS drawing path used here has no textured triangles, so surface detail is geometry plus per-vertex colour variation.

## Build 1210-14 (SMOOTH): smoother, more natural shading
- Removed the PS1-style effects from the model renderer: lighting is continuous (no 5/6-step banding), colour is full 24-bit (was 15-bit), and vertices are sub-pixel (no whole-pixel snapping). `MODEL_VIS` stays at 1.16.
- FULL detail adds two facets to every lathed limb, torso and head (about +10% triangles: FULL avg 2,560, peak 3,200; HD and FAST unchanged).
- Pose blending between animation frames is a little softer (0.5 -> 0.42), idle blending is unchanged.
- The difference is subtle at game size. Still visible: the jagged white shards on some armored fighters (clone trooper pauldron/thigh) are depth-sorting artifacts of large overlapping plates and are not fixed yet.

## Build 1210-15 (CLONES 10): ten clone skins, rounder armour
- Clone troopers have 10 skins (everyone else 3, Vader 4): Phase II white, Captain Rex 501st, Commander Cody 212th, Shock Trooper (Coruscant Guard, red), Gree 41st Elite (green), Boil Ghost Co. (orange), Sinker (brown), Sergeant (yellow arms), Lieutenant (blue arms), Ordnance Specialist (orange armour with white panels). The title screen says 128 skins.
- Code: `skin_count()` returns 10 for the clone; `MODEL_SPECS` is now `[MODEL_N][10]` (slots 3.. are copies of skin 0 except Vader slot 3 and clone slots 3-9); the 7 new clone skins are in `SKIN_OVER["clone"]` in `tools/looks.py`, their names in `skin_label()` in `source/game.c`.
- Armor: black undersuit bands at the elbow and wrist of Phase II troopers. `domeplate()` (pauldrons, kneepads, breastplates for every armored fighter) is now a rounded 3-ring cap instead of a 6-sided bipyramid: the spiky white shards on shoulders and thighs are gone.
- The character select shows 10 small skin pips for the clone. The paint schemes follow the reference chart by colour zone only; helmet marking patterns (Gree's stripes, Shock's helmet crest) are just coloured stripes.

## Build 1210-16 (CLONE ARMOR): clone troopers rebuilt to look like Phase II armour
- Clones now have a black undersuit with separate white (or painted) plates over it: chest plate, three abdomen bands, bicep plates, rounded pauldrons, thigh and shin plates, a black neck seal and a wide black T-visor helmet with brow ridge and vocoder slats. The thigh holster boxes were removed (they showed as dark flecks).
- Plates are drawn with a depth bias (`g_bias`) so they sort in front of the limb underneath; this removes the scrambled dark triangles on the chest, thighs and shins. It applies to every armored fighter's plates.
- Clone proportions: smaller head and a slightly broader, taller armoured build (`prop` in `tools/looks.py`).
- Limits: the helmet is still a rounded dome, the paint is colour zones only (no painted patterns), and nothing has been run on a 3DS since the move to 3D models.

## Build 1210-17 (HELMETS): bucket-shaped helmets
- Clone, Phasma, Mandalorian, Jango and Boba helmets now use their own hull profile: flatter crown, wider cheeks and a squared jaw and chin pushed forward, instead of the rounded egg shared with the skull. Visors, brows, vocoder slats and ear caps are placed on this new hull (`g_hU/g_hV/g_hF` in `model.c` redirect `hsf()` to the helmet profile).
- Not changed: Vader, Kylo, Revan and IG-88 helmets keep their shapes. Helmets are still smooth low-poly, with no painted panel detail.

## Build 1210-18 (SOUND + ARENA DETAIL)
- Footsteps and landings change with the arena floor: stone, metal, sand, ice, rock and earth/mud each have their own recipe (`SY_STEP0..5` in `synth.h`; the material comes from `STAGE_MAT` in `render.c`). Hard landings play lower and louder. Running steps are quiet and about 5 per second.
- Saber ignition (`SY_IGNITE`): a rising hum, thump and snap for every fighter that carries a saber, as the match starts, pitched to that blade.
- Arena ambient detail (Options -> Lighting FULL only): Theed rising energy sparks, Cloud City cloud wisps, Trench turbolaser fire, Geonosis red dust, Coruscant air traffic, Naboo pollen, Kashyyyk falling leaves, Yavin 4 and Takodana fireflies, Scarif leaves and water glints, Starkiller Base snow, Mandalore embers.
- `pc/test_audio.c` now names and checks the new sounds (ignite is silent for fighters without a saber by design).
- Not done: deflected blaster bolts and per-weapon hit sounds have no sound of their own, and nobody has listened to any of this.

## Build 1210-19 (BOLT SOUND, VADER HELMET, MAUL STRIPES, DARK ARENAS)
- Blaster bolts that land play their own sizzle (`SY_BOLTHIT` = `SFX_BOLT` = 29) on top of the hit thump.
- Vader's helmet has its own hull profile: a tall dome tapering to a narrower mask and chin, with the face plate on the same surface.
- Maul's face and forehead stripes are about 50% thicker so they read at game size.
- The minimum light on fighters is raised from 0.37 to 0.44, so dark costumes stay readable in dark arenas (Exegol, Mustafar). The change is small.
- Still open: per-weapon melee hit sounds, painted helmet panels, Kylo/Revan/IG-88 helmets, more clone variants than 10, Chewbacca/Jabba/Jar Jar/Greedo face quality, and nothing has run on a 3DS since the 3D-model switch.

## Build 1210-20 (FULL KIT): CPU variety, weapon hit sounds, helmets, 16 clone skins, faces
- CPU: moves are scored with a variety bonus (`Fighter.ai_uses`), so a CPU favours moves it has hardly used. It lines up under an overhead enemy for up-tilt, up-smash and up-air, and over one for down-air; fires near-vertical shots at overhead enemies (previously rejected by the aim check); keeps jab chains going; runs into dash attacks; counters more often; uses alt recovery specials; and recharges earlier. Moves never used in 880 CPU matches (3000 frames each) fell from 104 to 54, mostly down-specials that are counters or recharges, alt up-specials (recovery only) and Final Smash variants. Difficulty still scales (self-KO 46% at level 1 down to 10% at level 9).
- Sound: melee hits by fighters with no blade now differ by weapon: gun butt (clack), blunt/bow (heavy thud), droid/chain (clang), sling (wood knock) and force users (whump).
- Helmets: Kylo (angular, flared cheeks), Revan (narrow beaked mask) and IG-88 (tall plain dome) have their own hull profiles. Clone, Mandalorian, Vader, Kylo, Revan and IG-88 helmets get panel seams: a crown line, ear-plate seams and a neck rim.
- Clones have 16 skins (`MODEL_SPECS[..][16]`; `skin_count()` = 16): the earlier 10 plus Wolfpack 104th, Bly 327th, ARC trooper, 91st Recon, Medic and Night Ops. The last six are guesses at the chart variants, not matched to it.
- Faces: Chewbacca has a furred muzzle, dark nose pad, brow shelf and lower teeth; Jar Jar's long ears hang back and down and his neck is shorter.
- Still open: Greedo's face, Jabba's body shape, deflect sounds, painted helmet panels, and nothing has run on a 3DS since the 3D-model switch.

## Build 1210-21 TUNE UP
- **CPU moves:** counter / recharge / item uses are now counted properly; recovery picks the least-used usable special; the CPU lines up under or over an enemy for up/down moves, aims straight-down shots, uses Final Smashes from level 2 and recharges earlier. Never-used attacks in the 880-match test: 104 -> 11 (the rest are second Final Smash variants of weak fighters and a few rare moves). `pc/test_sim.c` now skips the three template rows `fs_*` that no fighter owns.
- **Greedo:** a proper Rodian head (tapered drooping snout with a blunt tip and nostrils, brow ridges, head cones, dark mottling).
- **Jabba:** bulkier body, low belly roll, double-chin wattles and cheek bulges.
- **Helmets:** painted panels (filled ear plates, brow band, rangefinder and vocoder blocks) on clone / Mando / Jango / Boba / Vader / Kylo / Revan / IG-88.
- **Dark arenas:** Exegol lighting raised, minimum ambient 0.48 and a small fill term so dark costumes (Anakin on Exegol) stay readable.
- **3DS governor:** `main_3ds.c` reports real frame time to `app_report_frame_ms()`; if a battle averages above ~21.5 ms over 90 frames the game forces light models, then basic lighting, and shows AUTO LITE / AUTO LITE+ at the bottom-left of the top screen. This still has never run on a real 3DS.

## Build 1210-22 ITEMS JETPACK
- **Items:** they were already in the game but defaulted to OFF, so they never appeared. Items are now MEDIUM by default (Options -> Items to change; the save version was bumped so old saves pick this up) and they DROP IN: a streak of light falls from the top of the screen, a ring marks the landing spot, and the item can only be picked up once it has landed (small burst and sound on landing). Moving platforms are avoided when possible. The CPU ignores falling items.
- **Gameplay feel:** input buffering - a jump, attack or special pressed during the end of a move (last 8 frames) fires the moment the move ends, so combos and re-jumps feel less sticky. Buffers are cleared on hitstun and respawn.
- **Balance:** `tools/balance_tune.py` now tunes against CPU levels 2/4/6/8/9. Average win rate over those levels is 42%..57% (was 31%..81%); single levels are noisy (78 games per fighter, about +/-6%).
- **Jetpack (Boba, Jango, Mandalorian):** rebuilt from the reference photos - tall tapered rocket with three fins, grey band and silver collar over a vent column, domed silver tank caps with amber buttons, a silver strip down the middle, recessed side panels, small hip booster pods with a red target, a black hose, chipped paint. Colour follows the armour (green for Boba, silver-blue for Jango). Flames still come from the nozzle bells.
- **Boba "Mandalorian Return" skin:** dark green armour, orange pauldron and knee guards, maroon gauntlets, black suit, black gloves and a long black cloth (from the Book of Boba Fett photo).

## Build 1210-23 - rocket boots and R2 rockets
- **Cad Bane rocket boots:** a thruster tube up the back of each boot with a collar, ball joint and bolt at the heel, a flared bell nozzle below, plus ankle bandolier rings. Blue flames show while flying.
- **R2-D2 leg rockets:** a bracket, housing with blue rings and a bell nozzle on each side leg; blue flames fire when he flies.
- **Flight:** Cad Bane and R2-D2 now fly like the jetpack users (hold X in the air after the double jump), with fuel draining a little faster (1.5 vs 1.15). The CPU uses it to recover.

## Build 1210-24 - R2-D2 rebuild
- **R2-D2 remodelled from the reference photos:** silver dome with blue radial panels, a dark camera eye, a red logic display and a holoprojector; a white drum body with the two blue slot bars, the blue vent panel with grilles, data-port lights, a fan and an octagonal port, plus weathering; shoulder drums on the side legs, blue leg panels, knee joints, wedge feet with ankle cables and a retractable centre leg.
- **Revenge of the Sith rockets:** a rocket tube with a bell nozzle bolted to the outside of each shoulder, with a long blue-white flame straight down when he flies.
- **Draw order:** the far-side leg is drawn behind the body and the near-side leg, shoulder drum and rocket in front of it.

## Build 1210-27 - R2-D2 low flight and roaring rocket flames

- **Low flight over oil:** while R2 flies (hold X after the double jump) and is within about 260 px sideways of one of his own oil puddles, the rockets steer him down and hold him roughly 55-100 px above it, so the flame reaches the oil. Hold Up to override. His flame now reaches about 260 px below him, and his fuel drains a little slower (1.2 against 1.5 before).
- **Roaring flames:** whenever his rockets light oil, or he flies over burning oil, both nozzles throw a long four-layer flame (blue at the nozzle, then white, yellow and orange), with embers and a shake at the moment of ignition. Burning puddles burst up about twice as tall at ignition, with ten flame tongues instead of six, and the lighting around R2 is brighter and wider.
- Oil mechanics are otherwise as in 1210-26: the CPU spits oil but does not fly over it on purpose.

## Build 1210-26 - R2-D2 tool arm and Oil Spit
- **Tool arm:** R2-D2 no longer carries an arm all the time. It slides out of a hatch on his front only during his electric shock attacks (Electric Zap, Overload Zap, Tool Arm Shock, Shock Prod) and retracts afterwards.
- **Oil Spit (ZL/ZR + side + B):** replaces Rocket Torch. R2 spits four volleys of oil that arc forward and pool on the floor (about 6 seconds). Oil does no damage by itself, and it never ignites on its own.
- **You light it:** jump, double jump, then hold X to fly (hold Down to hover low). While R2's rockets are thrusting, the flame reaches about 190 px below him: any of his oil puddles it passes over catch fire, and the fire creeps along connected oil. Burning puddles hurt for about 2 seconds, with at most one fire hit per 9 frames however many puddles overlap.
- **Oiled fighters:** a fighter hit by a blob or standing in oil turns dark for about 4 seconds. R2's thrusting rockets over an oiled fighter set them alight for a big hit, and burning oil hits an oiled fighter 1.7x harder.
- **CPU:** the CPU spits oil but does not deliberately fly over it to light it.
- **Data:** the attack flag `oil` is in `tools/gen_data.py`; the move is defined in `tools/kits_alt.py`.

## Build 1210-28 - Force powers, props, Jedi Temple arenas
- **Force (Y button, Jedi and Sith only):** Y = Push (shoves enemies, throws props, reflects bolts), Down+Y = Pull, Up+Y = grab a nearby prop, then Y throws it (Up = lob, Down = slam). Push and Pull cost 26 Force. Force users: Luke, Vader, Yoda, Maul, Obi-Wan, Rey, Kylo, Mace, Anakin, Ahsoka, Dooku, Palpatine, Qui-Gon, Ventress, Revan, Grogu, Ezra. The CPU uses Force from level 5.
- **Props:** crates, barrels, stone blocks and slabs sit on solid platforms. Saber hits cut them into two clean halves, other hits knock them along and chip them. They stop blaster bolts (cover) and respawn after 10 seconds. They are not solid for walking.
- **New arenas:** Jedi Temple (Council Chamber at sunset) and Order 66 (burning Temple hall with clone blaster volleys). The stage grid is now 5 columns.
- **Backdrop tool:** `python3 -I tools/polish_bg.py gfx_pngs.tar --add <dir> 22 23` polishes and adds only the named backdrops.
- Not done yet: bigger remakes of the older arenas and multi-scene maps.

## Build 1211-29 - four new arenas, bigger arenas, connected scenes
- **New arenas (28 in total):** Chancellor's Office (red carpet, curved window onto Coruscant, dais), Senate Chamber (a dome of pods; the moving platforms are round hover-discs with a glowing rim), Throne Room (Death Star II) and Reactor Shaft (Cloud City). The stage select is now 6 columns.
- **Bigger arenas:** most arenas have a wider main floor plus an outer deck at each end (`STAGE_EXT` in `source/game.c`). Blast zones grow with the floor, so a KO costs the same distance as before. Matches run roughly 10-20% longer.
- **Connected scenes:** every 30 s (first at 25 s) an arena with a link fades to black, changes into the linked scene and moves everyone onto it (`NEXT_SCENE` in `game.c`): Coruscant Skyline > Chancellor's Office > Senate Chamber > Skyline, Jedi Temple <> Order 66, Naboo Palace <> Theed Generator, Endor <> Throne Room, Cloud City <> Reactor Shaft, Tatooine <> Sail Barge, Yavin 4 <> Trench. Options > Scene changes turns it off. It is always off in Training. A Final Smash in progress delays the change.
- **Backdrops:** `pc/bake_bg.c` has the 4 new scenes; add them to an existing art tar with `python3 -I tools/polish_bg.py gfx_pngs.tar --add <dir> 24 25 26 27`.

## Wave 5: droid army and Republic commando (build 1211-30)
Four new fighters, open from the start (no unlock needed): **B1 Battle Droid, Super Battle Droid (B2), Droideka, Republic Commando**. Each has a full 17-move kit,
four alt specials (hold ZL/ZR + B), a Final Smash, its own voice profile, and **10 skins**.
- **B1:** fast and light. E-5 rifle, spring leap, fold dodge. Skins: Standard Tan, Security Red, Pilot Blue, Commander Yellow, Geonosis Rust, Light Grey, Rocket Droid, Firefighter, AAT Driver, Heavy Grey-Red.
- **B2:** heavy armoured gun fighter with twin wrist blasters, shoulder charge and booster hop. Skins: Gunmetal, Geonosis Bronze, Chrome Silver, B2-RP Rocket Trooper, B2-HA Commander, Heavy Weapons, Obsidian, Rust Worn, Crimson Guard, Gold Plated.
- **Droideka:** three-legged "destroyer": walks as a tripod, rolls in **wheel form** while running, twin repeaters, deflector shield counter. Skins: Standard Bronze, Rust Red, Gunmetal, Chrome, Geonosis Sand, Black Ops, Crimson Elite, Arctic White, Gold Plated, Cobalt Blue.
- **Republic Commando:** clone-armour build with a Commando helmet (cyan T visor, crest, cheek aerators, ear spotlight) and a DC-17m. Skins: Delta-38 Boss, Delta-40 Fixer, Delta-62 Scorch, Delta-07 Sev, Gregor Camo, Black Ops, Training Armor, Reserve White, Arctic Recon, Desert Recon.
- **Code:** `source/model_droids.h` holds the B1, B2 and Droideka builders. Data is generated: edit `tools/gd_src/roster.gd`, `tools/kits.py`, `tools/kits_alt.py`, `tools/looks.py`, then run
  `python3 tools/gen_data.py && python3 tools/gen_models.py`. Portraits: build `pc/make_portraits.c`, convert with `tools/portraits_to_png.py`, replace `gfx/portraits.png` in `gfx_pngs.tar`.
- **Select screen:** the grid is now 9 columns x 5 rows. **Saves:** the save file grew (44 fighters), so an old save is ignored once and progress/settings start fresh.
- **Balance:** the auto-tuner (`tools/balance_tune.py`) was re-run for all 44 fighters; the new four sit at about 43-64% win rate across CPU levels 3, 6 and 9.
- **Accuracy:** droid and commando colours follow your photos and canon descriptions where known. Not canon, made up by me: B2 Obsidian / Rust Worn / Crimson Guard / Gold Plated, droideka Chrome / Black Ops / Crimson / Arctic / Gold / Cobalt, commando Training / Reserve White / Arctic / Desert.

## Build 1211-31 - saber guard, scorch marks, 3D props, droid rebuilds
- **Saber parry / block:** a fighter holding a saber (single, double or dual) who holds Shield gets a blade-coloured guard arc instead of the bubble. A guard raised in the last 8 frames before a hit is a **perfect parry**: no damage, the attacker recoils (22 frames of hitstun), the guard gains a little shield, Force and Final Smash meter. A guard held longer **blocks**: no damage and a smaller shield cost (1.3x damage instead of 2x). Fighters without a saber keep the old bubble.
- **Clash:** when two blade attacks overlap, they clash. The heavier attack (damage ratio over 1.25) wins and the loser is knocked back; an even match throws both fighters apart. 24-frame cooldown so it cannot repeat.
- **Bolt deflect:** a saber guard facing a bolt turns it. Raised in the last 12 frames it is a perfect deflect: the bolt flies straight back at the shooter, 25% faster and 25% stronger. A late guard throws it off at a random angle and drains shield. An active saber swing also bats bolts out of the air. Blaster users' shields do not deflect. CPU saber users raise their guard against approaching bolts.
- **Scorch marks:** blaster bolts burn the floor, platform edges and props they hit; explosions leave soot; saber swings that reach the floor leave a glowing burn trail in the blade's colour; a cut prop shows a slash line. Marks glow, cool to soot and fade (`Mark` ring buffer in `game.h`, 56 marks, `draw_marks` in `render.c`). They ride on moving platforms and props.
- **Sparks:** block (blue), parry (gold), clash (orange) and deflect (green) each have their own spark burst and sound.
- **3D props:** crates, barrels, stone blocks and supply pods are now lit 3D models (`model_prop_obj` in `source/props.h`): framed crate with rivets and hazard stripe, ribbed barrel with hoops, carved stone, pod with a blinking light. They tumble with the prop's rotation, show damage when nearly broken, and cut halves have a glowing saber edge.
- **Droideka:** rebuilt from the references: copper two-half ball body with a seam, black ribbed spine, side plates with holes, a flat copper sensor head with red eyes, a ribbed copper hood of four arcs, thick gunmetal blade legs with ball knees and claws, long jointed arms ending in spring-barrel twin blasters. Wheel form closes the hood arcs and leg blades into a ring around the ball.
- **Super Battle Droid:** rebuilt: chrome shell, big domed shoulders, a tall oval head sunk into the chest, ten-rib waist, thick armoured legs, a **wrist blaster (twin barrel) on one arm and a wrist rocket on the other**.
- **Tests:** `pc/test_saber.c` is a scripted check of parry, block, clash, both deflects and marks (build with ASAN: `gcc -std=gnu11 -fsanitize=address,undefined -I source pc/test_saber.c source/game.c source/ai.c source/data_gen.c -lm`).
- **Balance:** saber users gained from the guard, so the auto-tuner was re-run.

## Build 1211-32 - lifelike motion (makeover stage 1)
Target: the motion of Masters of Teras Kasi (ILM motion capture with hand-drawn hit reactions). I could not watch the video; this follows written descriptions only.
- **Spring-damped joints:** every joint angle follows the pose table through a spring-damper (`pose_spring` in `render.c`): about 6% overshoot and settle in under 10 frames in action, a soft no-overshoot glide in idle. Moves now have follow-through instead of snapping.
- **Run cycle:** stride phase follows distance travelled (no foot skating); the pelvis bobs twice per stride, the arms counter-swing, the head stays level.
- **Anticipation:** before a strike the body coils back (lean, hip shift) in proportion to the move's startup.
- **Hit snap:** a hit pitches the fighter back or forward, then the spring settles it.
- Not done yet in this makeover: rebuilt higher-detail models, overhauled maps/props, a new sound and effects pass.

## Build 1211-33 (FINGERS)
Humanoid hands now have four separate fingers with knuckles and a two-part thumb (model_body.h hand3). Used at FULL/HD detail only.

## Build 1211-34 (FINGERS GRIP)
Held weapons now sit inside a closed hand (grip_hand in model_body.h: palm, four wrapped fingers and thumb), also for dual pistols. Head radius trimmed a further 4 percent for cleaner proportions.

## Build 1211-35 (GUN GRIP)
Blasters are now positioned so the pistol grip sits in the palm (the receiver used to sit at the hand), with fingers stacked along the grip. Dual pistols get a grip hand each.

## Build 1211-36 (BODY SHAPE)
Soft-limbed humanoids get a deltoid cap, biceps and forearm belly on the arms and quad and calf shapes on the legs (FULL/HD detail only; skipped for robes, plate, fur and cybernetic limbs).

## Build 1211-37 (DRAMATIC LOOK)
Global look grade: model lighting gets a saturation and contrast curve (grade3), a hotter key (0.95), stronger rim (170) and specular (235); arena lighting is pushed hotter/darker per frame in setup_lighting; vignette 136; blade, projectile and Final Smash lights are larger and brighter; effects get more reverb and the master is driven slightly harder.

## Build 1211-38 (LAUNCH CARD HUD)
Fighters take about 1.6x more damage before the same knockback (HEALTH_SCALE 0.62 in game.c). New launch card state (S_LAUNCH, screen_launch in app.c) shows an original Jedi Brendon Productions card before the title. Title gets gold brackets and chevrons; battle HUD cards get a damage gauge. Balance re-tuned after the health change: win-rate spread 41%..53%, std 2.5%.

## Build 1211-39 (ULTIMATE CONTROLS)
Renamed to Ultimate Smash Wars (logo, title text, window title, 3DS title, output usw.3dsx, SD folder 3ds/usw, save sdmc:/3ds/usw/save.bin - old saves in 3ds/lsw are not picked up). New CONTROLS menu: pick any fighter, then pages for buttons, ground, air and special moves (move damage and speed come from the real attack data).

## Build 1211-40 (TYPEFIX)
model.h declared model_prop with unsigned colour arguments while props.h defines it with u32 (unsigned long on the 3DS toolchain): the declaration now uses u32. Checked by compiling every source with u32 as unsigned long.
