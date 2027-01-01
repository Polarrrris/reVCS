# reVCS

GTA: Vice City Stories, decompiled from the PlayStation 2 version to C++, running natively on Windows and Linux (x86-64, and ARM64 handhelds) with a Vulkan renderer.

This is a decompilation of the original executable, not a modification of reVC. The code was written from the machine code of the American version (SLUS-21590) and compared with it: **all 8,607 functions of the game compile to the same instructions as the original**, and so do the 579 functions of the two open source libraries in it, Lua and zlib (853,369 instructions together, and the padding between them), and the 124 functions that the compiler makes to set up global variables. GitHub checks it after every change with checksums ([matching](https://github.com/Polarrrris/reVCS/actions/workflows/matching.yml)), and you can check it with your own copy of the game: [tools/README.md](tools/README.md) says how, and what had to be changed in the compiler, because the exact build used for the game isn't known. Put together at their places, the compiled pieces are also byte for byte what stands in the original executable: 93.3 % of it comes from this source. The rest isn't included: Sony's libraries and the C library, and what is left of functions that the original linker removed. In some places more than one way to write the code gives the same instructions, so the form here need not be the one of the original source. The executable has no list of names. Where a function has a counterpart in Liberty City Stories, its name comes from the Android version of that game, which still has them; others come from reVC, public libraries and script tools, and more than a third are ours. [tools/names.csv](tools/names.csv) says which is which.

- **Vulkan** through [librw](https://github.com/aap/librw), with the Vulkan backend of [librw-vulkan](https://github.com/Polarrrris/librw-vulkan)
- **The game at its original 30 Hz, the picture at the rate of the screen**: camera, people, vehicles and moving parts are interpolated
- **Wide screen**, or the original 4:3
- **Mouse and keyboard** as in a PC game, controllers, and settings for the picture, the draw distance, people and traffic
- Sound, radio and saving as in the PS2 version

No game files, executables or saves are included. You need your own disc of the American PS2 version.

**Looking for the R36S / PortMaster package?** See [reVCS-PortMaster](https://github.com/Polarrrris/reVCS-PortMaster).

## State

- An automatic test starts all 58 story missions and has the player put at each target. All of them can be finished that way. This shows that a mission starts, runs and doesn't crash; it isn't the same as somebody playing it.
- The movies at the start aren't played.
- The code of the multiplayer mode, left over from the PSP version, is there but does nothing.
- Only SLUS-21590 was tested. Other versions will not work: the tables of the game fit this one.

## Download and play

You need a 64-bit PC with a Vulkan driver, and Windows 10 or 11, the Steam Deck, or Linux with glibc 2.38 or newer (Ubuntu 24.04, Debian 13, SteamOS 3.7, or newer ones).

1. Download `reVCS-…-windows-x86_64.zip` or `reVCS-…-linux-x86_64.tar.gz` from the [releases](https://github.com/Polarrrris/reVCS/releases) and unpack it.
2. Copy the image of your disc into the folder, as an `.iso` or `.chd`. Any name will do.
3. Start `play.exe` or `play.sh`. The first start makes the game's files from the image and needs 2.1 GB; then you can delete the image.

On the Steam Deck, unpack it in Desktop Mode, add `play.sh` with "Add a Non-Steam Game", and start it in Game Mode. Windows may warn about a program it doesn't know (it isn't signed): "More info", "Run anyway". GitHub builds the packages after every change ([`package/`](package)); the builds between releases are under [Actions](https://github.com/Polarrrris/reVCS/actions/workflows/build.yml).

**Something is wrong, or it works well?** [Tell me](https://github.com/Polarrrris/reVCS/issues/new?template=problem.yml), one sentence is enough. When the game stops with an error, it offers to open a report that is already filled in. `log.txt` in the game's folder says the version, the graphics card and, after a crash, where in the program it happened.

## Build on Linux

You need Bash, Git, CMake, Ninja, GCC with its plugin headers (`gcc-14-plugin-dev` on Debian, included on Arch), and development files for SDL2 and zlib. Clang doesn't work, because the build uses a GCC plugin to group floating point products like the original compiler. Running the game needs a Vulkan driver.

```bash
git clone https://github.com/Polarrrris/reVCS.git
cd reVCS
./build.sh
```

This gives `build/reVCS`. `JOBS` sets the number of parallel jobs (default 4). `ARM64=1 ./build.sh` builds `build-arm64/reVCS` for handhelds with a cross compiler in a Docker container. `package/windows/build.sh` builds the Windows package on Linux, also in a container.

## Play your own build

Copy all files of your disc into a folder (the one with `MAIN.SCM` and `SYSTEM.CNF`). The files are only read. Then:

```bash
mkdir -p ~/reVCS/saves
VCS_DATA=~/reVCS/disc VCS_SAVE=~/reVCS/saves RW_VK_CACHE_DIR=~/reVCS/cache build/reVCS
```

Controllers work through SDL2. Alt + Enter switches to full screen.

Keyboard and mouse are laid out as in the PC version of Vice City. The mouse turns the view and aims by itself, not as a copy of the right stick; while aiming, the keys for walking still walk, which the PS2 version does not have. It works in the menu too: a click chooses, the wheel changes the value of the chosen row, sliders can be pulled, the right button goes back; on the map the left button moves it, the wheel enlarges it and the right button sets the marker. The texts of the game and the bar below the menu of the PS2 show pictures of your keys and not the buttons of the PS2 as soon as you use the keyboard; with a controller they show the buttons. Left Alt walks slowly. KEYBOARD AND MOUSE in the pause menu (Options; with the menu of the PS2: Controls) has the sensitivity, the direction, the way of aiming and all keys, up to three for each action: Enter changes one, Backspace clears it, and the menu says which action has lost a key. They are kept in `keys.txt` beside the saves, which can be edited too.

When a mission has failed, the game asks whether you want to try again. As in reVC, it is saved by itself when the mission begins, and this save is loaded: place, weapons, armour, money and clock are as they were. It is a file of its own, `mission.retry`, and never replaces one of your saves. Missions that begin in a vehicle (taxi, ambulance ...) do not have this. MISSION RETRY in Display turns it off.

The cheats of the PC version of Vice City can be typed while playing:

| | |
|---|---|
| `THUGSTOOLS` `PROFESSIONALTOOLS` `NUTTERTOOLS` | weapons |
| `PRECIOUSPROTECTION` `ASPIRINE` `IFIWEREARICHMAN` | armour, health, money |
| `YOUWONTTAKEMEALIVE` `LEAVEMEALONE` | the police: more, none |
| `APLEASANTDAY` `ALOVELYDAY` `ABITDRIEG` `CATSANDDOGS` `CANTSEEATHING` | weather |
| `LIFEISPASSINGMEBY` `ONSPEED` `BOOOOOORING` | faster clock, faster and slower game |
| `PANZER` `RUBBISHCAR` | a Rhino, a Trashmaster |
| `BIGBANG` `GREENLIGHT` `MIAMITRAFFIC` `IWANTITPAINTEDBLACK` `GRIPISEVERYTHING` `GLASSCARS` `UPSIDEDOWN` | cars |
| `FIGHTFIGHTFIGHT` `NOBODYLIKESME` `OURGODGIVENRIGHTTOBEARARMS` `HOPINGIRL` `FANNYMAGNET` `ICANTTAKEITANYMORE` | people |

The pause menu is laid out as in the PC versions of III and Vice City: one list with everything, another one with the options, and the end of the program; on the pages the names stand on the left and the values on the right. It also has the buttons of the PC versions: Enter or A chooses, Escape or B goes back at once, holding left or right moves a slider on; on the map Enter or A sets the marker, L or X shows the legend (held: the options of the map), Page Up and Page Down or the shoulder buttons enlarge it. MENU STYLE in Display changes to the menu of the PS2, with the names of the pages below the picture and the buttons of the PS2, where triangle goes back (and back again). Two pages are for the picture, in Options or, with the menu of the PS2, in Display. GRAPHICS: window or full screen, the aspect ratio, the resolutions of this aspect ratio (in a window: its size; on the full screen: up to that of the screen), the render scale (the picture is drawn larger or smaller than it is shown), anti-aliasing, the frame rate, vsync, the scaling, how far and how fully the city is drawn, and how many people and cars there are. PS2 GRAPHICS: what the picture of the PS2 has; "Like the original PS2" sets this page as it was. Changes work at once and are kept in `settings.txt` beside the saves (1 = on, 0 = off; the variable has priority):

| Entry | Variable | |
|---|---|---|
| `widescreen` | `VCS_WIDE` | the picture fills the window; off: 4:3 |
| `shape` | `VCS_SHAPE` | the aspect ratio: 0: that of the screen or the window, 1: 4:3, 2: 5:4, 3: 16:10, 4: 16:9, 5: 21:9. What is left of the window stays black |
| `framerate` | `VCS_FRAMERATE` | pictures a second: 30 (as on the PS2) up to 240, 0: as many as the screen shows, -1: without a limit. The game itself always runs at 30 steps a second, what is between them is worked out. `highrate` of older versions is taken over |
| `vsync` | `VCS_VSYNC` | on: the picture waits for the screen. Off: it does not, and it can tear |
| `screenwidth` `screenheight` | `VCS_SCREENWIDTH` `VCS_SCREENHEIGHT` | full screen: the resolution; 0: that of the screen |
| `picturescale` | `VCS_SCALE` | render scale: the size at which the picture is drawn, in percent of the resolution, 33 to 200. More than 100 is smoother and slower. `scale` of older versions is taken over |
| `smoothedges` | `VCS_ANTIALIASING` | anti-aliasing: smooth edges; without it distant poles, railings and fences flicker. 0: off (the default on handhelds with ARM processors), 1: 4 samples for each pixel, 2: 8 samples, 3: as many as the graphics card can do at this size. `antialiasing` of older versions is taken over |
| `wholecity` | `VCS_WHOLECITY` | on: houses and cars keep their full models at every distance, and nothing changes while one drives past. Off: simple models from about 150 m on, as on the PS2; the default on handhelds |
| `drawdistance` | `VCS_DRAWDISTANCE` | percent, 50 to 200: up to where objects, people and cars are drawn |
| `pedestrians` | `VCS_PEDESTRIANS` | percent, 50 to 200: how many people are in the streets |
| `traffic` | `VCS_TRAFFIC` | percent, 50 to 200: how many cars are on the roads |
| `ps2graphics` | `VCS_PS2GRAPHICS` | off: none of the five below, and no trails |
| `ps2resolution` | `VCS_PS2RESOLUTION` | drawn with 640 x 448 pixels |
| `glow` | `VCS_GLOW` | bright parts shine; the most expensive effect on handhelds |
| `colourfilter` | `VCS_COLOURFILTER` | the colours of the hour over the picture |
| `tvsoftening` | `VCS_TVSOFTENING` | 1: neighbouring lines blended, as the PS2's video output did; 2: as soft as on a television as well |
| `colours16bit` | `VCS_COLOURS16BIT` | 16 bit colours with dithering |
| `sharpscaling` | `VCS_SHARPSCALING` | hard pixels when a smaller picture is enlarged |
| `fullscreen` | `VCS_FULLSCREEN` | |
| `windowwidth` `windowheight` | `VCS_WINDOWWIDTH` `VCS_WINDOWHEIGHT` | the size of the window; it is also kept when you pull the window |
| `mousesensitivity` | `VCS_MOUSESENSITIVITY` | percent |
| `mouseinvert` | `VCS_MOUSEINVERT` | on: the mouse forward looks down |
| `mouseaim` | `VCS_MOUSEAIM` | on: the mouse aims freely with every weapon that can be aimed. Off: the sight locks on to a person, as with a controller |
| `missionretry` | `VCS_MISSIONRETRY` | on: after a mission has failed, the game asks whether to try again |
| `menustyle` | `VCS_MENUSTYLE` | 0: the menu of the PC versions, 1: that of the PS2 |

## Folders

`src/` has the folders of reVC (`core`, `control`, `peds`, `vehicles`, `renderer` ...). In addition:

| | |
|---|---|
| `src/network` | multiplayer |
| `src/leeds`, `src/rsl` | base and render library of the original |
| `src/fakersl`, `src/rw` | stand in for that render library, on librw |
| `src/rsl/vu`, `src/math/VuCollision.dsm` | Programs of the vector units in assembly language, as in the original, only for the comparison |
| `src/lua`, `src/zlib` | Lua 5.0.2 and zlib 1.2.2 as in the original, only for the comparison |
| `src/skel` | window, input, sound, files and memory card for the PC |
| `src/extras` | settings, menu pages, mouse, typed cheats and mission retry of the PC version |
| `pc/` | small helpers for the build: floating point as on the PS2 |
| `vendor/` | librw and glslang |

`package/` builds the downloads. `cmake/game_files.txt` lists the decompiled files; the others were written for this port. Addresses in comments are those of the original executable. Flags are called `LCS_...` because the port shares its platform layer with one for Liberty City Stories.

Nearly every function gives the same instructions as the original, but the same instructions can come from different source. Where the source is in doubt, a mark says how much:

| Mark | Meaning |
|---|---|
| `//! FAKE:` | not natural, only there to get the same instructions; the original surely or probably looked different |
| `//! GUESS:` | something certainly stood here, but what it was is guessed |
| `//! MAYBE:` | plausible, but not proved, for example a small helper function of ours |
| `//! @bug` | a mistake of the original game, kept as it is ("probably" where that is not certain) |

"name ours" in a comment means that only the name is not known.

The form of the source is set in `.clang-format`. `./format.sh` applies it, and GitHub checks it after every change.

## Origin and credits

- Rockstar Leeds and Rockstar North made the game.
- [re3/reVC](https://github.com/halpz/re3) by aap, erorcun, Fire_Head, Nick007J, Serge, shfil and other contributors: names, class members and the structure of the source.
- [librw](https://github.com/aap/librw) by aap and contributors ([license](vendor/librw/LICENSE)), [glslang](https://github.com/KhronosGroup/glslang) ([license](vendor/glslang/LICENSE.txt)), [SDL2](https://www.libsdl.org).
- [Sanny Builder Library](https://library.sannybuilder.com): names of script commands.
- `src/lua`: [Lua](https://www.lua.org) 5.0.2, Copyright (C) 2003-2004 Tecgraf, PUC-Rio ([license](src/lua/COPYRIGHT)). `src/zlib`: [zlib](https://zlib.net) 1.2.2, Copyright (C) 1995-2004 Jean-loup Gailly and Mark Adler (license in [zlib.h](src/zlib/zlib.h)). Both with the changes for this game, see the README there.
- `src/libm`: mathematics of fdlibm, Copyright (C) 1993 by Sun Microsystems, Inc.

Like re3 and reVC, this code has no license:

> We don't feel like we're in a position to give this code a license.\
> The code should only be used for educational, documentation and modding purposes.\
> We do not encourage piracy or commercial use.\
> Please keep derivate work open source and give proper credit.

This project is unofficial, isn't connected to Rockstar Games or Take-Two, and gives no rights to the original game.
