# reVCS

GTA: Vice City Stories, decompiled from the PlayStation 2 version to C++, running natively on Windows and Linux (x86-64, and ARM64 handhelds) with a Vulkan renderer.

This is a decompilation of the original executable, not a modification of reVC. The code was written from the machine code of the American version (SLUS-21590) and compared with it: **7,654 of 8,124 functions compile to the same instructions as the original** (578,865 of 793,834 instructions). The others were written from the same machine code, but still differ in their instructions. Names of functions and variables that the executable doesn't contain follow reVC where the game has the same thing.

- **Vulkan** through [librw](https://github.com/aap/librw), with the Vulkan backend of [librw-vulkan](https://github.com/Polarrrris/librw-vulkan)
- **The game at its original 30 Hz, the picture at the rate of the screen**: camera, people, vehicles and moving parts are interpolated
- **Wide screen**, or the original 4:3
- Two ways of drawing: one that follows the PS2's graphics chip closely, and a short one for handhelds
- Sound, radio and saving as in the PS2 version

No game files, executables or saves are included. You need your own disc of the American PS2 version.

**Looking for the R36S / PortMaster package?** See [reVCS-PortMaster](https://github.com/Polarrrris/reVCS-PortMaster).

[繁體中文說明](#繁體中文說明)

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

Controllers work through SDL2; keyboard and mouse are laid out as in the PC version of Vice City. Alt + Enter switches to full screen.

The pause menu has a page for the picture: Display, PS2 GRAPHICS. It turns the effects of the PS2 on and off and sets the frame rate, the resolution and the shape of the screen; "Like the original PS2" sets all of it at once. Changes work at once and are kept in `settings.txt` beside the saves (1 = on, 0 = off; the variable has priority):

| Entry | Variable | |
|---|---|---|
| `widescreen` | `VCS_WIDE` | the picture fills the window; off: 4:3 |
| `framerate` | `VCS_FRAMERATE` | pictures a second: 30 (as on the PS2), 40, 60, 90, 120, or 0: as many as the screen shows. `highrate` of older versions is taken over |
| `resolution` | `VCS_RESOLUTION` | 0: 640x448, 1: 1280x896, 2: as the screen |
| `ps2graphics` | `VCS_PS2GRAPHICS` | off: none of the four below |
| `glow` | `VCS_GLOW` | bright parts shine; the most expensive effect on handhelds |
| `colourfilter` | `VCS_COLOURFILTER` | the colours of the hour over the picture |
| `tvsoftening` | `VCS_TVSOFTENING` | neighbouring lines blended, as the PS2's video output did |
| `colours16bit` | `VCS_COLOURS16BIT` | 16 bit colours with dithering |
| `sharpscaling` | `VCS_SHARPSCALING` | hard pixels when a smaller picture is enlarged |
| `fullscreen` | `VCS_FULLSCREEN` | |
| `simpleshaders` | `VCS_SIMPLE` | the short way of drawing, for handhelds; from the next start |

## Folders

`src/` has the folders of reVC (`core`, `control`, `peds`, `vehicles`, `renderer` ...). In addition:

| | |
|---|---|
| `src/network` | multiplayer |
| `src/leeds`, `src/rsl` | base and render library of the original |
| `src/fakersl`, `src/rw` | stand in for that render library, on librw |
| `src/skel` | window, input, sound, files and memory card for the PC |
| `src/extras` | settings of the PC version |
| `pc/` | small helpers for the build: floating point as on the PS2 |
| `vendor/` | librw and glslang |

`package/` builds the downloads. `cmake/game_files.txt` lists the decompiled files; the others were written for this port. Addresses in comments are those of the original executable. Flags are called `LCS_...` because the port shares its platform layer with one for Liberty City Stories.

## Origin and credits

- Rockstar Leeds and Rockstar North made the game.
- [re3/reVC](https://github.com/halpz/re3) by aap, erorcun, Fire_Head, Nick007J, Serge, shfil and other contributors: names, class members and the structure of the source.
- [librw](https://github.com/aap/librw) by aap and contributors ([license](vendor/librw/LICENSE)), [glslang](https://github.com/KhronosGroup/glslang) ([license](vendor/glslang/LICENSE.txt)), [SDL2](https://www.libsdl.org).
- [Sanny Builder Library](https://library.sannybuilder.com): names of script commands.
- `src/libm`: mathematics of fdlibm, Copyright (C) 1993 by Sun Microsystems, Inc.

Like re3 and reVC, this code has no license:

> We don't feel like we're in a position to give this code a license.\
> The code should only be used for educational, documentation and modding purposes.\
> We do not encourage piracy or commercial use.\
> Please keep derivate work open source and give proper credit.

This project is unofficial, isn't connected to Rockstar Games or Take-Two, and gives no rights to the original game.

## 繁體中文說明

這是《GTA：Vice City Stories》PS2 版的反編譯專案：從原版執行檔還原成 C++ 原始碼，可在 Windows 與 Linux（x86-64，以及 ARM64 掌機）上原生執行，使用 Vulkan 繪圖。

它不是 reVC 的模組。程式碼是依照美版（SLUS-21590）的機器碼寫成，並逐一比對：**8,124 個函式中有 7,654 個編譯後與原版指令完全相同**（793,834 條指令中的 578,865 條）。其餘函式同樣依機器碼寫成，但編譯後的指令仍有差異。

這裡不含遊戲檔案、執行檔或存檔，請自備美版 PS2 光碟。R36S 等掌機請看 [reVCS-PortMaster](https://github.com/Polarrrris/reVCS-PortMaster)。

**下載即玩**（Windows、Linux 與 Steam Deck）：從 [Releases](https://github.com/Polarrrris/reVCS/releases) 下載 `reVCS-…-windows-x86_64.zip` 或 `reVCS-…-linux-x86_64.tar.gz` 並解壓縮，把自己的光碟映像（`.iso` 或 `.chd`）放進資料夾，執行 `play.exe` 或 `play.sh`。第一次啟動會自動匯入，需要 2.1 GB，之後就可以刪除映像。需要 Vulkan 驅動程式，以及 64 位元的 Windows 10／11，或 glibc 2.38 以上的 Linux（Ubuntu 24.04、Debian 13、SteamOS 3.7 或更新版本）。

**自行建置**：備妥 CMake、Ninja、GCC（含外掛標頭檔）、SDL2 與 zlib 的開發套件後執行 `./build.sh`，完成後會有 `build/reVCS`。不支援 Clang。`ARM64=1 ./build.sh` 會用 Docker 內的交叉編譯器建置掌機版。

**遊玩自行建置的版本**：把光碟裡的所有檔案複製到一個資料夾（含 `MAIN.SCM` 的那一層），然後執行：

```bash
mkdir -p ~/reVCS/saves
VCS_DATA=~/reVCS/disc VCS_SAVE=~/reVCS/saves build/reVCS
```

遊戲邏輯維持原本的 30 Hz，畫面則內插到螢幕的更新率。暫停選單的 Display → PS2 GRAPHICS 可以開關 PS2 畫面效果，並調整幀率、解析度與螢幕比例，「Like the original PS2」會一次設成原版的樣子。設定存在存檔旁的 `settings.txt`，全螢幕與簡化著色器也在裡面；Alt + Enter 可切換全螢幕。

**目前狀態**：自動測試可以完成全部 58 個劇情任務，但這只表示任務能開始、執行且不會當掉，不等於有人實際玩過。開頭影片不會播放；PSP 版殘留的連線程式碼沒有作用；只測試過美版。
