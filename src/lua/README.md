# Lua 5.0.2

The Lua library by Roberto Ierusalimschy, Waldemar Celes and Luiz Henrique de Figueiredo ([lua.org](https://www.lua.org), licence: [COPYRIGHT](COPYRIGHT)), with the changes that the executable of the game shows. `tools/compare.py` compares it with the original; the build does not contain it, because nothing in the released game starts a script.

The library is written in C, but the original compiled it as C++: that is why the files end with `.cpp`. The form of the text is that of the Lua authors.

Changes of the game's programmers:

- `lua.h`, `llimits.h`: a number is a `float` and not a `double`.
- `llex`, `lparser`: `!=` means the same as `~=`. A single `!` is reported as `~`. The name `"!="` has a token of its own in the table, which nothing returns.
- `ltm`, `lvm`: a new event `__usedindex`. `__newindex` is asked when a table does not have the key yet, `__usedindex` when it has it.
- `lmem`: memory comes from the game (`src/leeds/LuaAlloc.cpp`).
- `lauxlib`: files are read with the functions of the game (`src/skel/ps2/LuaFile.cpp`), and a script can no longer come from the standard input.
- `lbaselib`: the path for `require` is not looked up in the environment.
- `lmathlib`: only `abs`, `floor`, `mod`, `min`, `max`, `random`, `randomseed` and `pi`; `random` uses the random numbers of the game.
- `liolib`: no `tmpfile`, and no `os` library.

The linker of the original removed the functions that nothing uses, for example `lua_open`. Whether these were changed too cannot be seen, so they are here as in Lua 5.0.2. The functions of `lmathlib` and `liolib` that are missing in the tables of the original are left out.
