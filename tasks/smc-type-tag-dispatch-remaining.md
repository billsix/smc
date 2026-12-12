# Replace the remaining type-tag dispatch in the level player and enemy interactions

**Status:** proposed — needs go-ahead

**Priority:** 7

**Difficulty:** 8

**Created:** 2026-12-12, by the agent, from step 7b of the modernization
(`tasks/archive/2026/12/12/smc-modernize-step-7-enums-dispatch.md`), under the
maintainer's go-ahead to use discretion (William Emerison Six <billsix@gmail.com>).

## BLUF

Step 7b turned two closed lists of type tags into virtual methods on `cEnemy`. What is
left is the large part: `cLevel_Player`'s collision handling (two `switch (obj->m_type)`
blocks and 41 `m_type == TYPE_` tests in `level/level_player.cpp`) and the pairwise
enemy rules such as `cSpika`'s (the author's "remove hackiness" todo in
`enemies/spika.cpp`). Done means each converted site is a virtual call or a documented
reason it stays a tag test, every commit play-tested by the maintainer.

## Context

- Method and the trap to watch: `tasks/reference/refactoring-to-modern-cpp.md`,
  "Type-tag `switch` → virtual dispatch". A tag is not always the C++ type: `cFurball`
  re-tags itself `TYPE_FURBALL_BOSS`.
- Map of the dispatch: `tasks/reference/smc/object-model.md`, "Type-tag dispatch,
  quantified".
- Not candidates: tag tests that choose between variants of one class (mushroom kinds in
  `objects/powerup.cpp`, plain-sprite kinds in `objects/sprite.cpp`). Those are data.
- Why it was not done overnight: none of it is visible to the headless smoke run; a
  mistake changes gameplay and only a play-test finds it.

## Plan

1. Inventory the 41 tests and two switches by question asked (what the player does to an
   object, what an object does to the player).
2. Convert one question per commit, starting with closed sets of one-class answers; for
   each, check every class with that tag for re-tagging (`m_type = ` outside its
   constructor).
3. The pairwise rules (spika versus turtle, boss versus enemy) last, as a
   double-dispatch design decision for the maintainer.

## Open questions

None yet; the step-3 design choice is raised when the inventory is done.
