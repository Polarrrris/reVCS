# Comparing the source with the original program

`compare.py` compiles the files of the game with the PS2 compiler of that time and compares every function with the executable of the disc. You need Linux on x86-64, Python 3.8 or newer, GCC's `cpp`, and `SLUS_215.90` from your own copy of the American version.

```sh
tools/setup.py                               # once: downloads compiler, assembler and wibo to tools/local
tools/compare.py path/to/SLUS_215.90         # everything, well under a minute
tools/compare.py path/to/SLUS_215.90 Ped -v  # one file, with the instructions that differ
```

With the Python package `capstone`, `-v` shows the instructions as text and not only as numbers. The exit code is 0 only if nothing differs.

## What is compared

- **Instructions** of the 8,607 functions in `functions.csv` and of the 124 functions that the compiler makes to set up global variables. The `nop`s that the assembler adds have to stand at the same places too: they show where a line of the source ends, which small functions are inline, and where a macro was empty.
- **Addresses.** A call has to go to the right function, and a name has to stand for the same address in all files.
- **Data that these functions use**: constants, strings, tables of `switch`, first values of variables.

| Output | Meaning |
|---|---|
| `DIFFERENT` | the instructions of a function are not the same |
| `PADDING` | only the `nop`s are at other places |
| `MISSING` | a function of the table is not in its file (renamed, moved, or its parameters changed: the names in the table contain them) |
| `NOT COMPILED` | the file has an error for this compiler |
| `ADDRESS/DATA` | the instructions are the same, but a call, a variable or a value is another one |

Not compared: the libraries (Sony's, the C library, Lua, zlib), some instances of templates that nothing calls, the places of variables in the executable, and variables that no compared function uses. So the result is not a byte-identical executable yet. The program passes `AudioManager` + 0x10000 in one place (`DisplayRadioStationName`); this is so in the original and is an exception in the tool.

About 450 of the functions are called by nothing in the released game, most of them remainders of the network game of the PSP version. The files listed in `not_built.txt` hold only such functions; they need the Lua library, so the build leaves them out and only `compare.py` compiles them.

`functions.csv` holds address, number of instructions, file and name (as GCC 2.95 writes it) of each function. The names of files follow GTA III and Vice City where the executable doesn't show them.

Every source file is one piece of the executable without gaps, and its functions stand in the order of their addresses. Three things show where a file of the original ended: the function that initialises its global variables is always the last one, the order of its constants is that of its functions, and the linker sorts inline functions by the first file that uses them. Where neighbouring files leave no such trace, the border is a judgement of ours. Inline functions lie behind the code of all files; their order is right for 601 of 669 so far; the others depend on inline functions that the linker removed.

Variables stand in the order of the original too, file by file. The compiler writes a variable with a first value where it is defined, and the variables without one at the end of the file, in the order in which they are first declared: that is why some files declare a variable with `extern` far above its definition. A variable called `unk_` and its address, with the note `not used`, is there because the executable has it at this place and nothing reads it. A few files contain only variables. What is still unknown are some bytes between the variables of two files, about 1,000 of them in the area of the first values.

## The compiler

The game was built with a build of GCC 2.95.3 for the PS2 that we don't have. Build 1.36 is the nearest one we know of. It differs in four things, and `setup.py` and `stackframe.py` make up for them. The last column says how many functions were not the same without the change, when the table had 8,125:

| Difference | Where it is changed | Functions |
|---|---|---|
| One rule about which memory accesses may touch the same variable (a plain variable and a structure whose address changes) is not used | `cc1plus.exe`, 3 bytes | 399 |
| Functions with arguments on the stack save registers with 16 bytes each and not 8 | `stackframe.py`, in the assembly text | 49 |
| Constants are moved out of loops a little less often, as if one register fewer were free. The files in `register_count_64.txt` are compiled without this change; why the game has both is not known | `cc1plus.exe`, 6 bytes | 10, and 8 in those files with it |
| A structure of 8 bytes that is only aligned to 4 is loaded in two halves | `cc1plus.exe`, 1 byte | 5 |

The assembler (ps2eeas 1.9.25.758) differs in one thing: it fills short loops with `nop`s up to 6 instructions before the delay slot, the original one up to 5. `setup.py` changes 2 bytes of `Ps2EeAs.exe` for it. The game was compiled with `-g`; without it 517 functions have their `nop`s at other places. `-fforce-link-once` gives each inline function and each function of a template that is needed on its own a section of its own, also with `-g`; the linker kept one copy of each and put these 669 functions behind the code of all files, at 0x46F8C0. Their file in `functions.csv` is the first one that contains them.

The repository contains no part of the compiler and none of the game.
