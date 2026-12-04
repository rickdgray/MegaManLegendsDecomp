# CLAUDE.md

Matching decompilation of **Mega Man Legends** (PlayStation, USA, SLUS-00603).
"Matching" means the C in `src/` compiles back to the original code **byte for byte**.
There are two executables and 44 code overlays, and every one of them rebuilds byte-identical:

- `slus_006.03`: `SLUS_006.03`, the boot shim (intro screens, then `LoadExec` of `ROCK_NEO.EXE`).
  One C file, `src/slus_006.03/main.c`; every function is matched.
- `rock_neo.exe`: `ROCK_NEO.EXE`, the main game. Split into Capcom's source files (see
  `notes/rock_neo_files.md`); every Capcom file is C (`src/rock_neo.exe/<file>.c`), with
  `INCLUDE_ASM` stubs for the functions not yet decompiled. `asm_fastmem` stays assembly.
- **Overlays** (`r3_st00` … `r3_st1e` stages, `r3_shl02` … `r3_shl0d` weapons, `r3_sup` support;
  every other folder in `config/`): the code chunks of `CDDATA/DAT/*.BIN`, loaded into ROCK_NEO's
  memory (stages at `0x80100000`, weapons at `0x800D8800`). Each links against ROCK_NEO's
  registry. Code several stages share lives once in `src/stage_common/` (`stcom01.c`, ...) and is
  compiled into every overlay whose yaml lists it. All overlay code is C, matching, but mostly
  unnamed and loosely typed (it came from an AI pass in CoastRedWood's fork): naming and typing
  it is the work, as in ROCK_NEO.

Background, findings, and open questions live in `notes/` (start with `notes/README.md`; each
program has its own file: `notes/shim.md`, `notes/rock_neo.md`, `notes/overlays.md`). **Search,
don't read whole files**: `grep -rn -i "<name>\|<address>" notes/`. Addresses never change, so
search by both; an overlay's address alone is ambiguous (every stage loads at `0x80100000`), so
add the overlay's name.

## The one rule

`./tools/build.sh <t>` must print **MATCH** for every target your change can reach. To find them,
run `.venv/bin/python tools/reach.py --command`: it reads the working tree's changes and prints
the `./tools/build.sh <t> ...` line to run (one MATCH line per target). What reaches what:
`src/<t>/` reaches t; a header, every target whose C includes it (`include/common.h` and
`include/psyq/` reach nearly all 46); `src/stage_common/<f>.c`, every overlay that links it;
ROCK_NEO's registry, ROCK_NEO and every overlay. Never report a task as done while a build prints
MISMATCH. The build's SHA-1 check is the only authority on whether something matches.

## Principles

1. **The bytes must match.** Non-negotiable; everything else bends to it.
2. **Beyond that, prefer modern readability**: typedefs, named macros, clear structure, Allman
   braces. Antiquated style is not a goal in itself.
3. **Names follow Capcom's own conventions** (see "Names"), and real names win when known,
   unless Capcom's name says nothing (see "Capcom's opaque names").

Capcom's own source, from the Japanese release's `ST1E.BIN` (TCRF's "Mega Man Legends/Source
Code" page), is saved locally as **`disc/tcrf.txt`** (gitignored). Read it there; never fetch the
website. It has `eve19.c` (with the enemy `em1c`), `sub_scrn.c` and `EM09_49.C`, plus `extern`s
from other files (`Sound_call`, `MojiTaskExec2`, `Sce_flag_test`, ...): real function names,
prototypes, struct and field names (`EM_WORK`, `SHL_WORK`, `ep->size.pad`), constants and idioms.
Search it before naming or typing anything: `grep -n -i "<name>\|<word>" disc/tcrf.txt`. Use it
as a reference for naming and idioms only; never copy it into the repo.

## Git: read-only

You may **read** history and changes: `git status`, `git diff`, `git log`, `git show`, `git blame`.

**Never write.** No `add`, `commit`, `push`, `pull`, `fetch`, `checkout`, `switch`, `restore`,
`reset`, `revert`, `stash`, `branch`, `merge`, `rebase`, `cherry-pick`, `tag`, `rm`, `mv`,
`clean`, or anything else that changes the repository, its history, or its configuration. The
owner reviews every change and makes all commits and pushes. Leave your work as uncommitted
changes in the working tree, and describe them in your summary (see the end of this file).
`.claude/settings.json` enforces this.

## Scope and stopping

- Work **only on the functions the task names**. Don't start others, even easy ones nearby.
- Budget about **10 build-and-diff cycles per function**. If it doesn't match by then, park it
  (see "Parking a function") and move on to the next named function.
- **Stop and ask** instead of working around a blocker: a needed change to the yaml, flags, or
  `tools/`; a missing tool; a header or naming decision you're unsure about; or a build that
  stopped matching for reasons unrelated to your function.
- When every named function is banked or parked, write the summary and stop.

## Environment

WSL Ubuntu, from the repo root, with the Python venv at `.venv/`. Third-party tools are pinned in
`tools/fetch_tools.sh` and live in `tools/vendor/` (gitignored). Game data lives in `disc/`
(gitignored). **Never copy game data or generated output** (anything from `disc/`, `asm/`,
`assets/`, `build/`, or `expected/`) into `src/`, `include/`, `notes/`, or any other tracked folder.

## Commands

Every script takes the **target** as an optional first argument: `rock_neo.exe` (the main game,
the default when it's left out), `slus_006.03` (the shim), or an overlay (`r3_st05`), always
named. `./tools/build.sh` builds ROCK_NEO; `./tools/build.sh slus_006.03` builds the shim. A
misspelled target (`r3_st5`) is an error, not the default. `build.sh`, `rebuild.sh`, `split.sh`
and `format.sh` also take several targets or a group: `all`, `executables`, `overlays`. Paths
derive from the target (see `tools/target.sh`):

| Target `<t>` | Path |
|---|---|
| splat config | `config/<t>/<t>.yaml` |
| symbol registry | `config/<t>/symbol_addrs.txt` |
| C sources | `src/<t>/` |
| assembly | `asm/<t>/` |
| build output, linker script, map | `build/<t>/` |
| final binary (keeps the disc file's name) | `build/<t>/<T>`, e.g. `build/slus_006.03/SLUS_006.03`; an overlay's is `build/<t>/<t>.bin` |
| original (the reference) | `disc/extracted/<T>`; an overlay's chunk, from the archive its yaml names (`archive:`), is in `disc/overlays/` (`tools/extract.sh`), and `split.sh` copies it to `build/<t>/original/<t>.bin` |
| diff reference | `expected/<t>/` |

| Command | What it does |
|---|---|
| `./tools/split.sh <t> [<t> ...]` | Regenerate `asm/<t>/` and the linker script from `config/<t>/<t>.yaml` (clears `asm/<t>/` first). For an overlay, also copies its chunk and writes ROCK_NEO's symbols for it. |
| `./tools/build.sh <t> [<t> ...]` | Build everything and compare SHA-1 with the original. Prints MATCH or MISMATCH (one line per target when given several). |
| `.venv/bin/python tools/reach.py [--command]` | The targets your uncommitted changes can reach; `--command` prints the `build.sh` line for them. |
| `./tools/diff.sh <t> <Func>` | Per-function diff against `expected/<t>/`. Flagged lines are what still differs. |
| `./tools/m2c.sh <t> <Func>` | Draft C for a function with m2c, using all headers as context. |
| `./tools/objdump.sh <t> <Func>` | Real-instruction disassembly (no pseudo-ops) of a function in `build/<t>/`. |
| `./tools/make_expected.sh <t>` | Refresh `expected/<t>/` from a MATCHING build. Refuses otherwise. |
| `./tools/rebuild.sh <t> [<t> ...]` | Split, build, and refresh `expected/<t>/` in one step. Use after any rename or yaml change (`rename.py` prints the line to run). |
| `./tools/cc.sh <t> <in.c> <out.o>` | Compile one C file with the target's matching toolchain. |
| `./tools/format.sh <t>` | `clang-format-15 -i` on `src/<t>/` and `include/` (an overlay also formats `src/stage_common/`). |

### Tool use (unattended runs)

Batch runs (`tools/batch_run.py`) have nobody to approve a prompt: a command outside
`.claude/settings.json`'s allowlist is denied, and the turn is wasted. So:

- **One command per Bash call**, from the repo root (where you start). No `cd`, no `;` or `&&`
  chains, no `for`/`while` loops. Pipes into `grep`, `head`, `tail`, `awk`, `wc` are fine. For
  several functions, make several calls (in parallel when they're independent).
- **Change files only with Edit and Write**, never with `sed -i`, `python3 -`/heredocs, `cat >`,
  `>>` or `printf >`. That includes `renames.txt`.
- **Scratch files** (test C, objects, notes to self) go in `logs/scratch/` (gitignored), never
  `/tmp`: `./tools/cc.sh rock_neo.exe logs/scratch/t.c logs/scratch/t.o`, then
  `mips-linux-gnu-objdump -dr logs/scratch/t.o`.
- `diff.sh` prints plain text when its output isn't a terminal: there are no colour codes to strip.
- Allowed: the `tools/*.sh` scripts in the table above (`make_expected.sh` included),
  `tools/rename.py`, `.venv/bin/python tools/callers.py` (see "Names"),
  `.venv/bin/python tools/reach.py` and `.venv/bin/python tools/dupe_scan.py`,
  `mips-linux-gnu-objdump`, `mips-linux-gnu-readelf`, `mips-linux-gnu-nm`, `xxd`, `grep`,
  `sed -n`, `cat`, `head`, `tail`, `ls`, `wc`, `awk`, `find`, `diff`, `sort`, `uniq`, `cut`, and
  read-only `git` (`status`, `diff`, `log`, `show`, `blame`, `ls-files`, `grep`). Keep each
  command plain: a chain (`;`, `&&`), a redirect or a complicated quoted regex is refused even
  when every part is allowed. If you need anything else, stop and say so in the report.

The owner's tools (`dupe_scan.py`, `progress.py`, `batch_run.py`, `rename.py`, `review.py`,
`permuter_prep.py`, `ctx.sh` and `permute.sh`) are described in `notes/toolchain.md`.

**After any rename or re-split, refresh `expected/`** (`./tools/rebuild.sh <t>`). Otherwise the
snapshot still has the old names, and `diff.sh` shows an empty target column.

`diff.sh` notes: the score in the header is a line edit distance (over more than the function),
not a measure of how close you are, so read the flagged lines. It displays pseudo-instructions
(`li`, `move`), which can hide encoding differences such as `addiu` vs `ori`. When the diff is
clean, confirm with `build.sh`.

## Workflow: decompiling one function

`<file>` is the C file's name: `main` in the shim, `cd` for `src/rock_neo.exe/cd.c`, `r3_st05_5E2C`
for an overlay's file. Shared stage code (`src/stage_common/stcom01.c`) is one file compiled into
several overlays: build them all (`reach.py`), and pass any one of them as `<t>` to the per-function
tools.

1. Pick a function still written as `INCLUDE_ASM("asm/<t>/nonmatchings/<file>", Func);` in
   `src/<t>/<file>.c`.
2. Read its assembly in `asm/<t>/nonmatchings/<file>/Func.s` and search `notes/` for it. If the
   other program has the same function (the CD module is in both; see "Shared code" in
   `notes/rock_neo.md`), start from its C.
3. Run `./tools/m2c.sh <t> Func` for a draft. Treat the draft as a starting point, never
   as an answer: m2c often gets pointer arithmetic in bytes rather than elements, emits `unkXX`
   fields where a struct is incomplete, and writes `if` + `do/while` where the source was a plain
   `while`.
4. Replace the `INCLUDE_ASM` line with the C, **in place** (function order in the file matters).
5. `./tools/build.sh <t>`, then `./tools/diff.sh <t> Func`. Iterate on the C until the diff is
   clean and the build prints MATCH.
6. If types were needed, add them to the right header (see "Types and headers"), not to the `.c`
   file.

### Reading a diff

- Missing or extra instructions: the source *shape* is wrong (statements, loops, types).
- Different store or load width (`sb`/`sh`/`sw`, `lb`/`lbu`): a field or variable type is wrong.
- A frame pointer, stack spills, and a global reloaded before every statement: the build isn't
  optimizing. Check flags before touching the code.
- Same instructions, different registers or order: register allocation or scheduling. Try
  statement order, merging or splitting locals (see "Reused locals"), or temporaries.
  Declaration order has never changed GCC 2.7's output in this project.

### Parking a function

If a function is close but won't match after reasonable effort, **don't force it**. Keep the
assembly and record the best attempt:

```c
#ifdef NON_MATCHING
void Func(void)
{
    // best attempt
}
#else
INCLUDE_ASM("asm/<t>/nonmatchings/<file>", Func);
#endif
```

Update the program's notes file ("Function status" in `notes/shim.md` or `notes/rock_neo.md`;
`notes/overlays.md` for an overlay) with what remains different. decomp-permuter will handle these
later.

## Toolchain facts (established; do not change without asking)

- gcc 2.7.2 (PSX build, `cc1`) → maspsx `--aspsx-version=2.56 --expand-div` → GNU `as`, at `-O2`.
  Equivalent to decomp.me's `PSYQ4.0` preset (gcc 2.7.2 + aspsx 2.56).
- `slus_006.03`: `-G8` to `cc1` (its default), and no `-G` to maspsx: the shim never addresses
  globals through `$gp`. The value still steers GCC's cost choices: `Movie_start` matches only
  with `-G8`, while every other shim function matches with `-G0` too.
- `rock_neo.exe`: `-G32` to `cc1`, `-G32 --use-comm-section` to maspsx, and `-G0` to GNU `as`.
  `extern` globals of any size are still addressed with `lui` + `%lo`; only small data *defined in
  the same file* uses `$gp`. Details and evidence: `notes/toolchain.md`.
- Overlays: `-G8` to `cc1` (where small initialized data lands), `-G0` for the files listed in
  `tools/cc.sh` (their constants sit in `.rodata`), and no `-G` to maspsx: overlay code never
  addresses anything through `$gp`. A blanket `-G0` breaks `r3_st00`, so the per-file choices are
  real.
- **Overlay jump tables take `cc1`'s own alignment.** `cc1` aligns each jump table to 8 bytes
  within its object's `.rodata`. In an overlay an object's `.rodata` starts at any 4-byte address
  (the 8-byte rule in `notes/toolchain.md` is for the executables).
  Where retail restarts that alignment, a new source file starts (`notes/overlays.md`, "File
  boundaries from jump-table alignment"). `tools/cc.sh` rewrites the alignment for one file only,
  `r3_st03_A594.c`, where no file boundary explains the pad word (the open point in that notes
  section). If another overlay file needs a pad word to match, look for the file boundary
  instead and report it; do not add a setting.

### Small data (`$gp`) in ROCK_NEO

A function that reaches a variable through `$gp` (`%gp_rel(D_...)` in its assembly) needs that
variable defined in its own C file. The layout is in `notes/rock_neo_files.md`, "Small data in C".

- **`.sdata` and `.sbss` variables are already defined** at the top of their file (placeholder
  types from the access widths). Use them, and retype them freely if the size and alignment stay
  the same. **Don't change the layout:** it is fixed by address, so nothing may move, grow, shrink
  or be added. Replacing splat's placeholders with what really fills those bytes is fine when the
  bytes stay in place: the `.sdata` bytes of `"bu00:*"` were splat variables until
  `card_free_blocks` turned out to pass the literal to `strcpy` (string literals of 32 bytes or
  less land in `.sdata` in definition order). Don't turn such a literal into a `const` variable:
  that moves it to another section.
- **Pool variables (`0x80098788`–`0x80098B6F`)** stay in assembly. Write a tentative definition in
  the file whose code uses `$gp` on it (`sint32 D_80098A58[2];`, no `extern`, no initializer), and
  `extern` everywhere else.
- **The alias block at the end of the file** (`.globl`/`.set`) keeps splat's labels inside those
  objects working for the assembly. When you replace the last `INCLUDE_ASM` that names a label,
  drop its line. Keep the lines for statics that `.data` tables point to.
- **String literals of 32 bytes or less go to `.sdata`** (larger ones to `.rodata`). If the string
  the target uses is already defined (`char D_800979A4[] = "%08x";` in `main.c`), use that name, not
  a literal: a literal would add a second copy and shift every address after it.

## Writing C for this compiler

gcc 2.7.2 is a C89 compiler.

- Comments: `//` is fine and preferred (GCC of this era accepts it as a GNU extension to C89).
- **Declarations:** all local variables at the top of the function, never block-local, for
  consistency. (Scope doesn't change GCC 2.7's output; the build is the check.)
- No `inline`, no `bool`, no designated initializers, no mixed declarations and code.
- Write the plainest C that produces the bytes. The goal is the source Capcom wrote, not
  "better" code. Some idioms are deliberate and must be preserved; for example,
  `intro_copyright_draw` passes `ot[0]` rather than `ot` to `addPrim` (see `notes/shim.md`).
- **Brace style is Allman** (braces on their own line), 4-space indent, `case` labels indented
  one level inside their `switch`, and **always use braces**, even for a one-line `if`, loop, or
  `else` body. After editing, run `./tools/format.sh <t>` (config: `.clang-format`); it formats
  `src/<t>/` and `include/`. Never run clang-format on generated files such as
  `include/include_asm.h`.
- **Types:** use Capcom's `uint8`, `sint8`, `uint16`, `sint16`, `uint32`, `sint32` in game code,
  and PsyQ's types (`u_char`, `u_long`, `RECT`, `SVECTOR`, …) for PsyQ structures and prototypes.
  Convert m2c's `s32`/`u8`/etc. when banking.
- Type function pointers with a **typedef**, never inline and never as `void *`. That includes
  dispatch tables: `static SCREEN_FUNC screen_tbl[] = { ... };` (identical bytes to Capcom's
  inline declarations). PsyQ's own callback type keeps its PsyQ name (`CdlCB`).
- **Name magic numbers** when the name folds to the same constant: PsyQ's macros (`getTPage`,
  `getClut`, in `include/psyq/libgpu.h`) or a `#define`. Only with constant arguments: with a
  variable involved, the macro emits real arithmetic and the bytes change. If the build stops
  matching, keep the raw value with a comment explaining it.
- Avoid casts and `unkXX` names in banked code where a proper type or field name works.
- **No redundant statements**, unless the build needs them. Try removing anything that looks
  redundant; if the build still matches, leave it out. If removing it breaks the match, it was in
  the original source: keep it, with a short comment. (Example: `Cd_init` stores to
  `Cd_muted` twice.) Note that Ghidra's pseudocode hides dead stores; the assembly is the truth.
- **Prefer the natural form when several match.** For example, try `for (i = 0; i < n; i++)`
  before a reversed loop; GCC often reverses loop direction itself.
- **No fake code.** Code that exists only to steer GCC's register allocation or scheduling isn't
  Capcom's source, even when it matches: `do { } while (0)` wrappers around ordinary statements
  (GCC weighs references by loop depth), a copy of a value into a local the logic has no use for, an
  `__asm__` label aliasing a symbol, an in-image symbol written as a literal address, `register`
  variables pinned to a register, or a pointless `volatile`. If only such a form matches, park the
  function with the clean version as its attempt, and say in the notes what the target does
  differently. The permuter or a better struct often finds the real form later. A `do { } while
  (0)` is fine as the body of a macro you define for a repeated pattern; that's what it was for.
- **Repeated blocks are macros.** GCC 2.7 at `-O2` never unrolls a loop, so a long run of the same
  few statements in the target (an unpacker's `*dst++ = (*src & mask) >> n;` repeated for every
  group, say) was unrolled in Capcom's source, most likely with a macro. Write one macro for the
  repeated group and call it once per group: macros are textual, so the bytes are the same, and a
  page of increments becomes a few lines.
- **Hand-written assembly stays assembly.** Some subsegments are Capcom's own assembly, not
  compiler output; their yaml lines say `HAND-WRITTEN ASSEMBLY` (e.g. ROCK_NEO's `asm_fastmem`).
  Never convert them to C, decompile their functions, or park them; they're complete as `asm`.
  Call them from C with a prototype like any other function. Signs to recognize one: it reads or
  writes `sp` directly, has no GCC-style prologue, stores `ra` at the bottom of its frame, is
  unrolled by hand, or uses `break`. If you find another, stop and report it rather than
  decompiling.

## Patterns seen in this code

What decompilers show vs. what to write:

- **`if (x) { do { ... } while (x); }`** in m2c or Ghidra output is GCC's rotated form of
  `while (x) { ... }`. Write the `while`.
- **Empty retry loops:** `while (CdSync(1, result) == 0) {}` and the `do {} while` version
  compile identically. Use the `while` form.
- **Small `switch` statements** compile to a compare chain (`beq`/`bne`), not a jump table. If an
  `if`/`else` chain gets the branch layout wrong, try a `switch` with `break`s. If the target has
  no `slti` range check before a jump table, the switch value is unsigned: declare the variable
  `uint32` (as `Cd_cmd_routine`, `Cd_head_state`).
- **A stack frame larger than the locals explain** usually means an *unused* local; GCC 2.7
  reserves space for unused aggregates. Ghidra and m2c both hide it. Match the size with the
  most plausible type. Screens 1 and 2 have an unused `RECT rect;` (8 bytes), left over from the
  screen template (the launch-game screen uses one).
- **Duplicate stores** that the build needs are real; see "No redundant statements" above.
- **One wide store over several small fields** is Capcom's habit: `*(uint32 *)&wp->routine_0 = 0;`
  resets `routine_0`…`routine_3` at once. Write it that way when the assembly has one `sw`/`sh`
  spanning several fields.
- **Same symbol vs. different symbols (shared `lui`):** GCC shares the `lui %hi(sym)` of one
  symbol across several accesses (often in a saved `s` register, which grows the frame) and
  reaches fields by offset, but it can't share it between two different symbols, even adjacent
  ones. So a fresh `lui` per access means **separate variables**, and one shared base register
  means **one symbol** (an array or struct). Don't merge adjacent globals into a struct just
  because they sit next to each other. Seen in the shim: `Intro_routine_0`/`_1` (separate; one
  cast 32-bit store in `Intro_init` writes both), `Intro_bright`/`Intro_timer`, and the loading
  screen's two `DR_MODE`s.
- **Revisit parked functions when a struct gets defined.** The reverse case: while the fields of
  a struct are still separate `D_` symbols, GCC emits a `lui` per access where the target shares
  one base, and the function parks. ROCK_NEO's `Cd_stop` and `cd_subcmd_mute` matched once
  `D_800AD142` became `Sound_work.flags` (`SOUND_WORK`). After defining a struct, re-try the
  functions parked over its fields.
- **Chained assignment stores right to left:** `p->r0 = p->g0 = p->b0 = v;` emits `b0`, then
  `g0`, then `r0`. Use it when the target's store order is reversed like that.
- **Literal addresses.** Memory outside the program's image (scratchpad `0x1F80xxxx`, BIOS RAM
  `0x100`, ROCK_NEO's thread area `0x801F8xxx`, the stage files loaded at `0x8013xxxx`–`0x801Fxxxx`)
  was addressed by constant in Capcom's source. Signs: the address is built with `lui`/`ori`
  (`li`) and accessed at offset 0, or an indexed access comes out as `addu $at,reg,$at`; a symbol
  gives `lui %hi(sym)` + `%lo(sym)` and `addu $at,$at,reg`. Write a macro named like a variable in
  the subsystem's header (`#define Thread_current (*(THREAD_WORK **)0x801F8300)`,
  `#define Stage_idx_tbl ((IDX_ENT *)0x8015C000)`), not an `extern`. A field's address is a
  field of the same macro (`&Stage_idx_tbl[n].val` gives the literal `0x8015C006`). Addresses
  inside the image stay `extern` symbols. More in `notes/toolchain.md`.
- **A call with no argument setup** may pass an argument through: if the caller's own callers
  load `a0` and nothing in between changes it, the caller takes that argument and forwards it
  (`func_80039A38(arg0)` → `func_800399EC(arg0)`). Write that, not an old-style (K&R) definition.
- **GTE (coprocessor 2) instructions** (`ctc2`, `lwc2`, `rtps`/`cop2`, `mfc2`, `swc2`) inside an
  ordinary GCC function are PsyQ's inline macros: write them with `include/psyq/inline_c.h`
  (`gte_ldv0(v); gte_rtps();`). If a sequence has no macro yet, add one with that exact sequence
  (see `notes/toolchain.md`, "GTE"), named after PsyQ's macro for it: look it up in the Inline
  Programming Reference, `grep -n "gte_<name>" notes/sdk/Inlinref.txt`. `gtemac.h`'s `read_*`
  macros (`read_opz`) go in `include/psyq/gtemac.h`. A sequence with no Sony macro (single
  `mtc2`/`mfc2` moves) gets a name after the GTE register (`gte_ldVXY0`, `gte_getSZ1`).
- **Embedded TIM images:** image data in the binary is often a whole TIM file, read at fixed
  offsets (CLUT pixels at +0x14). Name the symbol `*_tim`.
- **`routine_N` state machines and table jumps** (`xxx_tbl[wp->routine_0](wp)`) are the house
  pattern for modes and states. Byte fields `routine_0`…`routine_3` start most `_WORK` structs;
  a pool slot starts with an 8-byte header instead (`be_flag`, `work_id`, `id`, `type`, ...;
  see "Objects of several kinds") and has `routine_0`…`routine_3` at 0x8-0xB.
- **GPU primitives:** separate byte stores in the assembly → PsyQ's macros (`setSprt`, `setRGB0`,
  …). A single word store covering several fields → a named macro of ours that expands to that
  one store (e.g. `SET_CODE_RGB(p, code, r, g, b)`). Never an inline function: macros are textual,
  so they can't change register allocation.
- **Initialized local structs:** write them with an initializer (`CHECK_BLOCK d = {...};`), for
  consistency, since some cases require it (GCC emits a read-only data copy). Assign fields one by
  one only if the initializer form doesn't match.
- **Duplicate functions.** Byte-identical functions in one program are separate functions, each
  with its own C: Capcom copied code. Write the copy with `// Same code as X.` above it, and give
  twins parallel names. `tools/dupe_scan.py` lists the duplicate groups.
  Near twins (same logic on different fields, like `moji`'s command and text handlers) are
  written separately.
- **`switch` fall-through** (no `break`) is deliberate in places. Keep it, with a `// fall through`
  comment.
- **Reload vs. reuse after a store through a pointer:** after such a store, GCC must reload any
  global the source mentions again (the store might have changed it), but it remembers the value
  it just stored. If the target reloads a global for one use but reuses an older value for
  another, the second use probably reads *through the stored pointer* (`(*hdrs)->nSectors`).
  Matching it can reveal a parameter's real type (`Movie_buf_get`: `StHEADER **hdrs`, not
  `u_long **`).
- **Busy-waits on interrupt flags need `volatile`.** If the target reloads a global on every pass
  of a wait loop, declare it `volatile` (`Vsync_count`, `Movie_dct_busy`). Without it, GCC loads
  it once and spins forever. Don't imitate the reloads with extra `if`s around the loop; GCC
  already tests once before entering a `while` and again at the bottom.
- **Fix semantic differences before blaming scheduling.** A wrong load width or offset (a `lhu`
  where the target has `lw`), or an extra saved register (an extra variable kept alive across
  calls), is a source bug, and it disturbs instruction order and delay slots elsewhere.
  `cd_cmd_play_movie`'s apparent scheduling difference disappeared once its wrong field and wrong
  macro argument were fixed.
- **Shared error exits.** When several paths set something different and then share a tail whose
  store order is preserved across all of them, the source had a label there (`goto error;` /
  `return;` / `error:`): the scheduler can't reorder across a label. A tail that is only calls can be duplicated (cross-jumping merges the copies), unless the
  target sets up the first call's argument in its delay slot at the merge point: then the source
  had a label right before that call.
- **Struct copies:** `a = b` on a struct compiles as a block move with its own pointer setup.
  If the target copies a struct's words with plain loads and stores at the fields' own offsets,
  the source copied field by field.
- **Locals that copy a global.** GCC keeps a global it can see is unchanged in a loop in a register
  by itself, loading it where it's first needed. A source local (`end = Cd_cmd_write_ptr;`) fixes
  the copy at its assignment instead. If the target copies a global later than your version, or
  moves arguments out of their registers earlier, use the global directly.
- **Macros re-read, inline functions don't.** A macro's arguments are re-evaluated at each use,
  so a field it names is loaded again each time; an inline function evaluates them once. If the
  target reloads a field at each use, keep the macro (`CLUT_BUF_ROW` in `cd_cmd_read_comb`).
- **Arrays declared without a size.** `extern uint8 D_800BBD84[];` and `extern uint8
  D_800BBD84[4];` compile differently: with a size, GCC addresses each access on its own (`lui` +
  `%lo`); with no size, it builds the array's address once (`lui` + `addiu`) and keeps it in a
  register. `extern T x[];` was the common idiom, so if the target keeps an array's address in a
  register where your build reloads it, declare the `extern` without a size (`code_8005C258`'s
  `D_800BBD84`).
- **Reused locals.** GCC 2.7 allocates each variable once for its whole life, so one variable used
  for two unrelated jobs gets one register choice, two variables get two. Code of the period often
  reused a generic local (`p`, `i`, `tmp`). If a register-only difference involves two of your
  locals whose lifetimes don't overlap, merge them (`cd_cmd_read_comb`: one `uint8 *p` for the
  header sector and the copy destinations).
- **Commutative operand order follows registers, not source.** `a + b` and `b + a` compile the
  same; if an `addu`'s operands are swapped against the target, look for a register-allocation
  difference, not an expression to reorder.
- **A pointer stepping by a constant each pass may be the compiler's.** GCC turns `base + i * step`
  inside a loop into a walking pointer itself (strength reduction). If a register tie involves
  your pointer variable and the loop counter, write the address in terms of the counter
  (`Movie_frame_upload`: no `img` local).

## Types and headers

| Header | Contents |
|---|---|
| `include/common.h` | Basic typedefs (`s8`…`u32`, `u_char`…`u_long`, Capcom's `uint8`…`sint32`); includes `include_asm.h` |
| `include/work.h` | Shared: the work pool slot header (`be_flag`, `work_id`, `id`, `type`, `routine_0`…`routine_3`, `work_0`…`work_3`) and `be_flag`'s bits (`MOVE`, `TRANS`, `MODEL`) |
| `include/psyq/*.h` | Self-written PsyQ declarations (`libgpu.h`: `RECT`, `DRAWENV`, `SPRT`, `addPrim`, …; `libcd.h`, `libsnd.h`, …; `inline_c.h`: GTE macros) |
| `include/cd.h` | CD drive, file table and command queue (shared) |
| `include/display.h`, `include/pad.h` | Shared: `DISP_ENV` double buffers, `Vsync_count`; `PAD_*` buttons, `Joy1`/`Joy2`, `Pad_update`; `PAD_WORK` itself is per program (`include/<target>/pad_work.h`: ROCK_NEO's adds the auto-repeat state) |
| `include/slus_006.03/` | Shim only: `intro.h`, `movie.h`, `pad_work.h` (PAD_WORK), `scratch.h`, `system.h` |
| `include/stage_common/` | Overlays: the shared stage code's types (`stcom01.h`, ...), `stage.h`, `gte.h`, and `rock_neo.h`, the overlays' own declarations of the ROCK_NEO functions and globals they use (overlays never include `include/rock_neo.exe/`) |
| `include/shl/`, `include/<overlay>/` | Overlays: the weapon (`SHL`) code's types; each overlay's own header (`include/r3_st05/st05.h`) |
| `include/rock_neo.exe/` | ROCK_NEO only: `sound.h`, `system.h` (threads), `game.h` (GAME_WORK, partial), `player.h`, `stage.h` (stage IDX table, map window), `scene.h` (Scene_work), `scratch.h` (scratchpad macros), `vram.h` (Clut_buf), `pad_work.h` (PAD_WORK with the auto-repeat state), `fastmem.h` (the hand-written copy routines), `debug.h` (debug.c), `moji.h` (message text, Moji_work), `code_8002E7A8.h` (the work pools and their slot types, MODEL_WORK, HIT_ENT, keyframe tables), `code_800456D8.h` (WORK_48 kinds 0x86-0x8A), `code_8005C258.h`, `code_80037FB4.h`, `code_80027678.h`, `code_8004324C.h`, `code_800133D8.h`, `code_8001786C.h`, `code_8001F828.h`, `code_8006430C.h`, `code_8002D9A0.h`, `code_80037534.h`, `code_80043F34.h` (WORK_48 kinds 0x80-0x85), `code_80048620.h`, `code_80014AC0.h` (the scripted WORK_3C0 objects), `code_800425FC.h`, `code_8003A3B4.h` (files not yet identified; such headers take the file's name, hold that file's declarations, and are renamed with it) |

**Headers are shared unless their definitions conflict.** A declaration a program doesn't use
  compiles to nothing, and using one the program lacks fails at link, so a shared header may hold
  both programs' declarations; label program-only sections (`pad.h`, `display.h`). Use a
  per-target header (include/<target>/) for a subsystem only one program has, or when the same
  name has different definitions in each program. Before writing a new type, check the other
  program's headers: if its layout is the same, move it to a shared header instead of copying it.

**Declarations live in headers.** A `.c` file holds only definitions, plus two kinds of
declaration: its own small data (see "Small data"), and prototypes for functions called only from
that file, ahead of their definitions, under a `// Called only from this file` comment. Any
`extern`, typedef, `#define` or prototype that another file could use goes in a header: the
header of the file that *defines* the function or *owns* the type, not the header of the file
that happens to use it first. **Exception, shared modules:** a module compiled into both programs
(the CD module, `cd.h`) keeps its whole interface in its shared header, every function's prototype
included, even one only its own file calls; label the program-only items. One header serves both
copies, instead of a prototype block in each program's `.c`. Include
headers by bare name (`#include "stage.h"`, not `"rock_neo.exe/stage.h"`): the include path
searches the target's folder first.

**One struct per object, not one per view.** Before defining a struct for a pointer a function
takes, find where the object comes from: the function that returns it (`func_80031618` hands out
`WORK_48` slots), the array it indexes (`&D_800A3B40[i]`), or the global it is. If that already
has a type, use it, and grow it: replace the `pad`/`unk` bytes with the field you found. So:

- Same allocator or same pool array means the same type, whatever the function does with it;
  for a pool of several kinds, the same generic type or one of its kinds' structs (below).
- Don't add a partial struct (`POS_WORK`, `FLAG_WORK`) for an object whose type exists or can be
  found. If the origin really is unknown, say so in the struct's comment ("passed in by
  func_X; probably a pool slot") so it can be merged later.
- Give a field its natural type before reaching for a union. Bytes that are copied as 8, passed
  as an `SVECTOR *` and moved as x/y/z are one `SVECTOR` (`W48_80_WORK.pos_38`), not a union of the
  views each function needed. A union is for bytes that hold different things at different times
  (see below for objects of several kinds).
- The type goes in the header of the file that owns the object (its allocator or pool), not the
  header of the first file that uses it.

**Objects of several kinds.** A pool slot holds whichever kind of object was opened in it; the
kind is the id byte at 2 (`id`, Capcom's `ep->id`), and the pool update calls `handler[id]`.
Every slot starts with the same header, in Capcom's names: `be_flag` (0x00; bits `MOVE` = 1, live,
run by the pool update; `TRANS` = 2; `MODEL` = 4, a model; the `#define`s are in `include/work.h`,
shared by ROCK_NEO and every overlay), `work_id` (0x01: pool kind
(0x10 * pool number) | slot index), `id` (0x02), `type` (0x03), `flags` (0x06),
`routine_0`…`routine_3` (0x08-0x0B) and `work_0`…`work_3` (0x0C-0x0F). Write `be_flag`'s bits with
the names (`wp->be_flag |= TRANS;`).
Don't give the generic type a union view for one kind's bytes. Capcom's source handles kinds two
ways; follow the one the object's layout shows:

- **Kind data spread through the object: one full struct per kind.** Each kind's handlers take
  its own struct; shared code takes the generic type, and callers cast at the boundary, as Capcom
  does with `(MODEL_WORK *)ep`. These casts are the deliberate exception to "avoid casts".
  `WORK_48` works this way: `W48_80_WORK` ... `W48_8A_WORK` (notes/rock_neo.md, "WORK_48 kinds").
- **Kind data in one block at the end: a `free` block plus a per-kind struct cast over it**, as
  Capcom's `fp = (SHL38_FREE *)&sp->free[0];`. The generic type declares the neutral block
  (`SHL_WORK.free`). A pool that only ever holds one kind of object gets that object's own full
  struct instead (`PL_SHL_WORK`, the player's shots).
- Name a kind's struct after its id (`W48_85_WORK`, `W48_85_FUNC` for its handlers) until its
  purpose is known, and put it in the header of the file with the kind's code. A spawner that
  opens a slot casts the allocator's result to the kind it sets up.
- A union is still right for one value in two shapes (a word and its bytes: `KEY_CMD`,
  `CD_XA_POS`), for a family layout the shared code switches on (`EFC`: model or sprite, after
  Capcom's `efc.model`; in `WORK_48` and `SHL_WORK`), and for bytes one object uses differently
  over time (`W48_88_WORK.efc`).

Inside a header, order: include guard, `#include`s, `#define` constants, typedefs and structs,
`extern` globals, then function prototypes.

Put each declaration in the header for its subsystem. Create a new subsystem header rather than
growing an unrelated one. **Never copy Sony's PsyQ headers**; write declarations yourself and
check offsets against the binary. Take each PsyQ prototype from the Library Reference (text copies of the PDFs
are in `notes/sdk/`, gitignored): `grep -n -A8 "^ *OpenTh" notes/sdk/Libref.txt` shows its
"Syntax" block. Where the game's use differs from the document, say so in a comment (`InitPAD`,
`OpenEvent`'s handler type).

## Names

The repo is the source of truth for names. Each target's `config/<t>/symbol_addrs.txt` (e.g.
`config/slus_006.03/symbol_addrs.txt`) is the hand-maintained registry that splat uses when generating
assembly.

**Apply a name when you're sure of it; otherwise leave the splat default.** Sure means you can
state the symbol's job in one line from code you have read (its body, and its callers or uses),
and the name follows the conventions below. The owner reviews every applied name afterwards (the
batch runner logs them in `logs/renames_applied.txt`), so a wrong name costs a revert.

- Rename only splat defaults (`func_`, `D_`, `jtbl_`) and the shared stage code's placeholders
  (`stcom01_func_0000`, `stcom01_D_055C`: file and offset). A symbol that already has a name, or a
  suspected registry error, is the owner's: write it to `renames.txt` (format below) and say why.
- Apply names **after** the task's functions are banked or parked, one call per name:
  `tools/rename.py <t> OLD NEW [attrs]` (e.g. `tools/rename.py rock_neo.exe func_80012E10
  Thread_open`). It updates `config/<t>/symbol_addrs.txt`, the C and headers that can name the
  symbol, and `notes/` together, and adds `type:func` / `absolute:True` where needed. Then run the
  `./tools/rebuild.sh ...` line it prints, once (re-split, build, refresh `expected/`); every
  target must print MATCH.
- Struct fields aren't symbols: name them in the header as their uses become clear (see
  "Field names" below).

**Overlays and names:**

- A ROCK_NEO function or global keeps its ROCK_NEO name in every overlay (they link against
  ROCK_NEO's registry). Rename it as `rock_neo.exe`: `rename.py` also rewrites the overlay sources,
  and the `rebuild.sh` line it prints includes every overlay that uses it.
- A shared stage-code name is registered under the same name in every overlay that links the
  file. Rename it with any one of those overlays as `<t>`: `rename.py` updates every registry and
  `src/stage_common/`.
- An overlay's splat default name repeats in other overlays and means a different function there
  (every stage loads at `0x80100000`). `rename.py` keeps it within the overlay and only lists the
  notes that mention it; in notes and reports, always say whose it is (`r3_st05`'s `func_8010088C`).
- A name must be unique across ROCK_NEO and the overlays; `rename.py` refuses a clash.

`renames.txt` (repo root; `renames_slus.txt` for the shim) holds only what needs the owner, in
the format `tools/rename.py <t> -f <file>` reads:

```
# OLD          NEW            [splat attributes]   # why
func_80011940  Movie_start                         # starts playback of Cd_file_tbl[arg1]
D_8001D3DC     Cd_file_tbl    size:0xBA0           # CD_FILE[248]
```

Before applying a name:

- **Name only what you understand.** If you can't say what a symbol is for, leave it as the
  splat default. No placeholders (`Sound_unk_82274`), no guesses about other modules' symbols,
  and nothing named after one side effect when the job is still unclear.
- **Never build a name on a placeholder.** Types named after their size or kind byte (`WORK_48`,
  `WORK_50`, `W48_85_WORK`) and `unk` fields are placeholders too: `work_48_draw` would have to be
  renamed again once `WORK_48` gets its real name. Leave such a function at its splat default, or
  name it for what it does (`effect_draw` once you know those slots hold effects).
- **Capcom's opaque names.** Capcom's names win for functions, types and fields, which are
  usually clear (`Sub_screen_task`, `weapon_data`). Where one says nothing to a reader (`g_tbl`
  for the weapon gauge table, `PL_KEY_ITEM_06`), use a descriptive name instead and keep Capcom's
  in a comment on the definition (`// Capcom: g_tbl`), so a search of `disc/tcrf.txt` still finds
  it.
- **Check for duplicates.** `grep -w` the NEW name in `config/<t>/symbol_addrs.txt` and `renames.txt`.
  If it's taken, pick a more specific name; `rename.py` refuses a clash.
- **Pick global or `static` style from the callers:** run `.venv/bin/python tools/callers.py <t>
  NAME`. It checks the other C files, their assembly, data tables and, for ROCK_NEO, every
  overlay's C and assembly (overlays call into ROCK_NEO, and nothing in ROCK_NEO's `asm/` shows it).
  For an overlay it checks that overlay's files and the shared stage code it links. It reports only users
  **outside** the defining file: callers in the same file are never listed, so "outside users:
  none" means static, not unused (to find same-file callers, `grep` the file's C and its
  `asm/<t>/nonmatchings/<file>/` assembly). No outside users means a
  file-local helper, named `lower_snake_case` with no module prefix; any outside user (including
  an overlay or a data table) means `Capitalized_snake_case`. For data, `lui` + `%lo` access under `-G32` means it's defined in another
  file, so it's global. **Not in the shim:** it is one C file with no overlays, so the test would
  make everything static. Its names follow the shared modules and Capcom's conventions instead.
- **Give `size:` for data when you know it:** from the type (`SOUND_CALL[24]` is `size:0x1E0`), or as
  an upper bound, from the next `dlabel` in the data file.
- **Follow the other program's names** for shared code: the CD module and anything the shim also
  has (`Disp_env`, `Pad_update`). A shared module keeps its existing names in both programs, even
  where `callers.py` would say static style for one of them: one module, one set of names.

In your report, list each applied name with its one-line reason, and say how many lines you added
to `renames.txt`.

Conventions (Capcom's own, from their source):

| Kind | Style | Examples |
|---|---|---|
| Global functions | `Capitalized_snake_case` | `Sound_call`, `Cd_read_comb`, `Setup_display` |
| `static` functions | `lower_snake_case` | `check_block`, `map_cursor_set` |
| Global variables | `Capitalized_snake_case` | `Player_work`, `Disp_env_ptr`, `System_timer` |
| `static` variables | `lower_snake_case` | `spd_tbl`, `eve19_check_flag` |
| Struct types | `ALL_CAPS`, state structs end in `_WORK` | `PL_WORK`, `GAME_WORK`, `MOVE_TBL` |
| Function-pointer typedefs | `ALL_CAPS` ending in `_FUNC` | `SCREEN_FUNC`, `CD_CMD_FUNC` |
| Constants, macros | `ALL_CAPS` | `R0_END`, `FLG_END` |
| Tables | `_tbl` suffix | `screen_tbl`, `Rock_buster_parts_tbl` |
| State fields | `routine_0` … `routine_3` | |

Module prefixes follow Capcom's too: the CD module is `Cd_` in both programs. Acronyms stay
uppercase inside names (`EM_Char_Set`, `Close_EVE_WORK`). Unknown names keep the splat default
(`func_8001D648`, `D_80098958`) until their purpose is clear; never guess. Names from other projects (ChrisNonyminus/mml1) are hints, not authority.

### Field names

**A field's name says what it is for, not where it is.** Once a field's job is known, name it
for that job without its offset: `scale`, not `scale_158`; `owner`, not `owner_C4`. The offset
goes in the comment (`// 0x158: scale (0x400 = 1), ...`).

- **Not understood yet: leave the placeholder.** A field whose job isn't known keeps a default
  name with its offset (`pad_C8`, `unk_26`, `field_C4`). Don't invent a temporary name that will
  be replaced later; rename it once its purpose is clear.
- **Capcom's names keep their own form**: in `routine_0` … `routine_3` and `work_0` … `work_3`
  the digit is Capcom's index, not an offset (a pool slot's `routine_0` is at 0x08, `work_0` at
  0x0C), and they keep those names.
- **Two fields that seem to want the same name mean the understanding is incomplete.** Fields of
  one struct do different jobs, so their names differ by purpose (`pos` and `pos_saved`), never by
  offset (`pos` and `pos_428`). If you can't tell what sets them apart, leave the second one a
  placeholder and say so in its comment.
- **One set of bytes, one name.** When you name a field, use the same name in every struct that
  describes those bytes: the generic type, each kind's struct, and the overlays' views (`scale`
  in `MODEL_WORK`, `WORK_3C0` and every stage struct).
- Existing names with an offset suffix (`pos_428`, `owner_C4`, `ride_C0`) are renamed this way
  when a task touches them and their purpose is clear. Field renames don't change the bytes, but
  build every target `reach.py` lists as usual.

## Do not

- Edit anything under `asm/`, `assets/`, `build/`, or `expected/`, or the generated
  `build/<t>/<t>.ld` / `undefined_*_auto.txt`. They are regenerated and edits are lost.
- Change a `config/<t>/<t>.yaml`, toolchain flags, or `tools/` scripts without asking first.
- Refresh `expected/` from a build that doesn't match.
- Upload game code anywhere (e.g. decomp.me) without asking.
- Decompile PsyQ library code (`asm/<t>/psyq/`). It is linked as-is.
- Mark functions reviewed. `reviewed.txt` and `tools/review.py` are the owner's: a review means a
  person has read the C. If you change a function listed in `reviewed.txt` (it then shows as
  Changed in `functions.csv`), name it in your report so the owner can look again.

## When you finish a task

Leave everything uncommitted. Keep the report short; the owner reads the diff itself.

```
Banked: Cd_pause, Cd_read_sync
Parked: Cd_cmd_dequeue (loop pointer based at p+4, target p+0xc)
Files:  src/rock_neo.exe/cd.c, include/rock_neo.exe/cd_local.h, include/rock_neo.exe/sound.h (new)
Build:  slus_006.03 MATCH, rock_neo.exe MATCH   (every target reach.py listed)
Decisions needed:
- <only items that need the owner: suspected registry errors, tool bugs, open questions>
Names:  func_80012E10 -> Thread_open (OpenTh for THREAD_TBL[n]); 0 added to renames.txt
```

Don't restate the code or narrate each step.
