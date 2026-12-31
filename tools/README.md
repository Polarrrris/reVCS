# Comparing the source with the original program

`compare.py` compiles the files of the game with the PS2 compiler of that time, built from source, and compares every function with the executable of the disc. `join.py` puts all of them together into the whole executable. You need Linux on x86-64, Python 3.8 or newer, and `SLUS_215.90` from your own copy of the American version. Building the compiler needs Git, Make, Bison and a GCC for C and C++ that can also build 32-bit programs: `sudo apt install git make bison g++ gcc-multilib` on Debian and Ubuntu.

```sh
tools/setup.py                               # once: builds compiler and assembler in tools/local, 1 to 5 minutes
tools/compare.py path/to/SLUS_215.90         # everything, well under a minute
tools/compare.py path/to/SLUS_215.90 Ped -v  # one file, with the instructions that differ
tools/join.py path/to/SLUS_215.90            # the whole executable, byte by byte
tools/join.py                                # without the game: with checksums
```

With the Python package `capstone`, `-v` shows the instructions as text and not only as numbers. The exit code is 0 only if nothing differs.

## What is compared

- **Instructions** of the 9,186 functions in `functions.csv` (8,607 of the game, 579 of Lua and zlib) and of the 124 functions that the compiler makes to set up global variables. The `nop`s that the assembler adds have to stand at the same places too: they show where a line of the source ends, which small functions are inline, and where a macro was empty.
- **Addresses.** A call has to go to the right function, and a name has to stand for the same address in all files.
- **Data that these functions use**: constants, strings, tables of `switch`, first values of variables.

| Output | Meaning |
|---|---|
| `DIFFERENT` | the instructions of a function are not the same |
| `PADDING` | only the `nop`s are at other places |
| `MISSING` | a function of the table is not in its file (renamed, moved, or its parameters changed: the names in the table contain them) |
| `NOT COMPILED` | the file has an error for this compiler |
| `ADDRESS/DATA` | the instructions are the same, but a call, a variable or a value is another one |

Not compared: Sony's libraries and the C library, some instances of templates that nothing calls, and variables that no compared function uses; `join.py` looks at the variables too. The program passes `AudioManager` + 0x10000 in one place (`DisplayRadioStationName`): two instructions share the lower half of the address, and the linker of the original made one of the two upper halves too large by 1. Both tools have an exception for it.

About 450 of the functions are called by nothing in the released game, most of them remainders of the network game of the PSP version. The files listed in `not_built.txt` are not needed for playing, so the build leaves them out and only the tools here compile them: the Lua functions of the network game with the Lua library, zlib (the build takes that of the system), and Sony's DMA debugger. The debugger is C and not C++: the strings of its tables stand behind the tables and in reverse order, and its variables lie with those of the libraries.

Lua is compiled as C++, zlib as C, like in the original. `src/lua/README.md` and `src/zlib/README.md` say what the game's programmers changed. `include/` has the few declarations of the C library that both need; they are ours and hold only what is used.

`functions.csv` holds address, number of instructions, file and name (as GCC 2.95 writes it) of each function. The names of files follow GTA III and Vice City where the executable doesn't show them.

### Where the names come from

The executable contains no list of its functions. `names.csv` says for each of them where the name in this source comes from:

| `source` | Functions | Meaning |
|---|---|---|
| `LCS` | 3,508 | The Android version of Liberty City Stories, the game before this one on the same engine, still has the names of its functions with class and parameters. Ours has the same class and name there, or a class that it is derived from (`note`) |
| `LCS, other class` | 65 | The same, but there the function belongs to another class (`note`) |
| `executable` | 195 | The name stands in this game: nearly all are names under which the scripts of the network game call the function, two are from error messages |
| `library` | 771 | Lua, zlib, TinyXML and STLport, from their public source |
| `reVC` | 865 | From re3/reVC. 756 of them are script commands, whose names were known from GTA III and Vice City |
| `Sanny Builder` | 256 | Script commands, named by the community |
| `compiler` | 137 | Made or named by the compiler |
| `ours` | 3,415 | Named by us after what the function does. The original name is not known |
| `none` | 98 | No name yet, only the address |

`class` says the same for the name of the class; constructors and destructors are named after it. An original name says what the programmers called a function, but that it belongs to this one is our conclusion from the code: "other parameters there" marks where the parameters are not those of Liberty City Stories. Names of variables and members are not listed.

Every source file is one piece of the executable without gaps, and its functions stand in the order of their addresses. Three things show where a file of the original ended: the function that initialises its global variables is always the last one, the order of its constants is that of its functions, and the linker sorts inline functions by the first file that uses them. Where neighbouring files leave no such trace, the border is a judgement of ours. Inline functions lie behind the code of all files; their order is right for 601 of 669 so far; the others depend on inline functions that the linker removed.

Variables stand in the order of the original too, file by file. The compiler writes a variable with a first value where it is defined, and the variables without one at the end of the file, in the order in which they are first declared: that is why some files declare a variable with `extern` far above its definition. A variable called `unk_` and its address, with the note `not used`, is there because the executable has it at this place and nothing reads it. A few files contain only variables. What is still unknown is some bytes between the variables of two files, about 1,000 of them in the area of the first values.

## The whole executable

`join.py` does the work of the linker: it takes everything that the compiler makes from the source, puts it at its place, fills in all addresses and compares each byte. **The joined file is identical to the original.** That says that nothing of what the source gives is wrong; it does not say that the source is complete. What is missing is copied from your `SLUS_215.90`, and the tool counts it:

| Part | Bytes | From the source |
|---|---|---|
| `.text`, code | 3,671,368 | 94.6 % |
| `.vutext`, `.vudata`, programs of the vector units and their data | 33,376 | 100 % |
| `.data`, variables with a first value | 67,448 | 71.7 % |
| `.rodata`, constants and strings | 213,160 | 77.3 % |
| together | 3,985,352 | 93.3 % |

What is copied: Sony's libraries and the C library (182,000 bytes at the end of the code), the remains of functions that the linker removed (their last instruction and their strings), and the strings of about 170 files of which the linker kept nothing else.

Many files of `src/` include `tostring.h`, `formats.h`, `notext.h` or `tinyxml.h` without using them. That is what the original did: the compiler writes the strings of inline functions into every file that includes them, in the order of the headers, so they show which of these headers a file had. They are included only where the bytes prove it. `bad_alloc` stands at the start of every C++ file, also those of Lua: `compare.py` includes `src/leeds/badalloc.h` everywhere, the build doesn't need it. `-v` lists each place, `-o FILE` writes the joined file.

### Without the game

`join.py` without a program compares every piece, a function or a part of the variables and constants, with its checksum in `pieces.csv`. That finds the same mistakes, but it can only say which piece differs and not how. GitHub does this after every change of the source ([`matching.yml`](../.github/workflows/matching.yml)). `NEW PIECE` and `MISSING` together at one address mean that its length has changed. When more of the executable comes from the source, `join.py path/to/SLUS_215.90 --record` writes the table again; it does so only if the joined file is identical.

`layout.csv` says where each piece of the variables and constants, and of the programs for the vector units, stands: address, size, offset in the section of the object file, section, file. `symbols.csv` holds the addresses of the names that the source only uses: functions of the libraries, and variables without a first value that the linker put together from all files.

## The programs of the vector units

Beside its main processor the PS2 has two vector units with instructions of their own. The game has 13 files of programs for them: `src/rsl/vu/*.dsm` transform, light and clip the vertices of everything that is drawn and test what can be seen, `src/math/VuCollision.dsm` tests lines and spheres against triangles. Such programs were written in assembly language, two instructions for each step, so unlike the rest of the source these files follow the original instruction by instruction. The names, the comments and the division into files are ours; the borders of the files follow from their data areas, which fill `.vudata` without a gap. The build doesn't use them: it has shaders and C++ code that do the same.

`vuas.py` is a small assembler for them. The syntax is that of `dvp-as`, the assembler of the development tools and of ps2dev, and both give the same bytes. One thing is added: the name of a place in `.vudata` stands for its address in the memory of the vector unit. `src/rsl/vu/vudata.inc` describes that memory.

## The compiler

The game was built with a build of GCC 2.95.3 for the PS2 that we don't have. SN Systems' build 1.36 is the nearest one we know of. Joseph DiGiovanni has reconstructed its source ([ps2-gcc](https://github.com/Joseph-DiGiovanni/ps2-gcc)) and written an assembler that follows SN's ([ps2eeas](https://github.com/Joseph-DiGiovanni/ps2eeas)). `setup.py` downloads one fixed commit of each, applies `compiler.patch` to the compiler and builds both as Linux programs. The assembler stays as it is: it already fills short loops with `nop`s like the one of the game.

The patch makes up for five differences between build 1.36 and the compiler of the game. The last column says how many functions were not the same without the change:

| Difference | Where | Functions |
|---|---|---|
| One rule about which memory accesses may touch the same variable (a plain variable and a structure whose address changes) is not used | `alias.c` | 415 |
| Functions with arguments on the stack save registers with 16 bytes each and not 8 | `mips.c` | 50 |
| Constants are moved out of loops a little less often, as if one register fewer were free. The files in `register_count_64.txt` and the nine files in C are compiled without this change (`-floop-registers-64`); why the game has both is not known | `loop.c` | 9, and 8 in those files with it |
| A structure of 8 bytes that is only aligned to 4 is loaded in two halves | `mips.md` | 5 |
| Two equal constants of different width (a byte and a word, for example) are not moved out of a loop as one | `loop.c` | 2 |

These changes are what the code of the game shows, not SN's own source, which we don't have. The patch also corrects one place in `mips.c` that used a value of the function before.

The game was compiled with `-g`; without it 517 functions have their `nop`s at other places. `-fforce-link-once` gives each inline function and each function of a template that is needed on its own a section of its own, also with `-g`; the linker kept one copy of each and put these 669 functions behind the code of all files, at 0x46F8C0. Their file in `functions.csv` is the first one that contains them.

### With the programs of that time

`tools/setup.py --binaries` takes SN's own Windows programs instead and gives the same result. It downloads them and `wibo`, which runs them on Linux, and makes the same changes in a few bytes of the programs, except for the saved registers: `stackframe.py` changes those in the assembly text. SN's assembler (ps2eeas 1.9.25.758) fills short loops with `nop`s up to 6 instructions before the delay slot, the one of the game up to 5, so 2 bytes of it are changed too. `tools/setup.py` without the option goes back to the programs built from source.

The repository contains none of the game, and of the compiler only the patch, which is under the GPL like GCC itself.
