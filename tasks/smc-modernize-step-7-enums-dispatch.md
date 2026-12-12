# Modernize step 7 — enum class + virtual dispatch

**Status:** done 2026-12-12 (branch `overnight-2026-12-12`), as far as the decisions
below take it; the rest of the dispatch work is
`tasks/smc-type-tag-dispatch-remaining.md`

**Created:** 2026-09-24 (William Emerison Six <billsix@gmail.com>: "skip the enums stuff
for now but make it a separate task"); parked until the 2026-12-12 go-ahead.

**Part of:** the SMC C++ modernization (umbrella archived at
`tasks/archive/2026/09/24/smc-modernize-cpp.md`; overview in
`tasks/reference/refactoring-to-modern-cpp.md`)

## What was done

- **7a, `enum class` for 17 enums** (`9c01623`): GameMode, GameModeType, GameAction,
  LevelDrawType, MenuID, GroundType, input_identifier, RenderType, BlendingMode,
  ParticleClipMode, ColCheckType, TurtleBoss_state, Col_Valid_Type, ArrayType,
  MassiveType, DefaultColor, LevelLandType. Instead of the ~860 qualification edits the
  recon counted, each `.cpp` using an enum's values got `using enum E;` after
  `namespace SMC {` (the house C++ standard's form) and headers qualify the names
  (`tasks/adhoc/smc-enum-class/convert.py`, idempotent). The compiler then listed 12
  implicit int conversions, now explicit casts. Two were file writes the recon had
  classed as safe: a ball's `origin_array` (savegames) and a particle emitter's
  `clip_mode` (levels); the written values are unchanged. `int_to_string` gained an enum
  overload for the `Game_Action` data bus.
- **Left unscoped:** `performance_timer_type`, `AudioChannel` and `Maryo_imgpos`. A
  first attempt converted them and produced 137 of 149 errors: they are used as integers
  (48 `vector` subscripts, SDL_mixer channel numbers, image-slot arithmetic), and
  scoping them would put a cast at every use. The SERIALIZED enums stay unscoped, as
  decided.
- **7b, two closed tag lists → virtual methods** (`579f7b3`): `cEnemy::Is_Killed_By_Box`
  (the author's todo in `cBaseBox::Col_Enemy`) and `cEnemy::Falls_While_Frozen`
  (`cEnemy::Update`). `cFurball` answers from its tag, because the furball boss is a
  `cFurball` re-tagged `TYPE_FURBALL_BOSS` and neither list included it. `Col_Enemy` now
  uses `dynamic_cast`. The spika todo is a two-enemy rule, not a property of one class;
  it and the `cLevel_Player` switches are the follow-on task.
- **Verification:** gcc and clang `-Werror` builds, `make format`, and the headless
  smoke run at the menu and in `cave_1`. **Play-test owed (maintainer):** box hits from
  below on turtle, krush, furball and the furball boss; freezing each enemy kind with an
  ice ball; the options and level-select menus (the converted enums' heaviest users).

## Decisions (2026-12-12)

William Emerison Six <billsix@gmail.com>, 2026-12-12: work on these six tasks on branch
`overnight-2026-12-12`, "use your discretion for all open questions". The agent's
answers, made under that go-ahead:

1. **7a: (b) plus the INDEX enums.** `enum class` for the 15 SAFE enums by a
   word-boundary codemod plus compiler cleanup, and the 5 INDEX enums with `static_cast`
   at the index sites. The SERIALIZED enums stay unscoped (option (c) is not done):
   their int values are the file format, and a boundary needs save/load round-trip tests
   that do not exist yet.
2. **7b: now, in small commits**, one type-tag switch at a time, starting from the
   author's own todos (`objects/box.cpp`, `enemies/spika.cpp`); each commit is
   separately revertible and listed for the play-test.
3. **Revised during the work (2026-12-12):** the INDEX enums were dropped from 7a after
   the compiler showed what converting them costs (above), and 7a used `using enum`
   rather than the qualification codemod, which the standard prefers and which left call
   sites unchanged.
