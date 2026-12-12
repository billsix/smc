# Modernize step 9 — enemy dedup + CEGUI event lambdas

**Status:** done 2026-12-12 (branch `overnight-2026-12-12`) with no code change: both
halves were measured and neither turned out to be the change it looked like

**Created:** 2026-09-24 (William Emerison Six <billsix@gmail.com>), deferred from the
SMC C++ modernization (umbrella archived at
`tasks/archive/2026/09/24/smc-modernize-cpp.md`; overview in
`tasks/reference/refactoring-to-modern-cpp.md`).

## What was found

- **9a, folding `cTurtleBoss` onto `cTurtle`:**
  `tasks/adhoc/smc-modernize-step-9/diff_turtles.py` compared the 22 methods both
  classes define, with class names and the `TURTLEBOSS_`/`TURTLE_` state prefixes
  normalised. One is identical (`Editor_Direction_Select`); `Stand_Up` and
  `Is_Update_Valid` differ by 2 lines (a sound file, a state); the other 19 differ by 4
  to 97 lines (`Update` 97, `Editor_Activate` 71, `Set_Color` 70, `Update_Dying` 57,
  `DownGrade` 55, `Handle_Collision_Enemy` 54). The two classes share no base below
  `cEnemy`, so even the identical method would need a new base class, or
  `cTurtleBoss : cTurtle`, which changes behaviour. Not done, as decided (identical
  bodies only).
- **9b, CEGUI event lambdas with stored connections (done on 0.7.9, the port having
  stopped):** the stored connections would fix nothing. Every subscribed window is owned
  by its subscriber: a sprite's editor widgets live in `cSprite::m_editor_windows`,
  destroyed with the sprite and by `Editor_Deactivate`, and a menu's widgets go with its
  layout root in `~cMenu_Base` (`tasks/reference/smc/gui.md` §3). What lambdas would
  remove is boilerplate (the `WindowEventArgs` preamble), across 215 sites in editor and
  menu code that the headless smoke run never reaches. Not done: churn that only a full
  editor and menu play-test could check, for no behaviour gained.
- **The duplicate found instead:** `Editor_Direction_Select` is identical, class name
  aside, in ten classes (`cLevel_Exit`, `cLevel_Entry`, `cGee`, `cFurball`,
  `cSpikeball`, `cRokko`, `cFlyon`, `cKrush`, `cEato`, `cThromp`). It cannot move to the
  shared base as it stands: each class's one-argument `Set_Direction` hides
  `cMovingSprite`'s virtual two-argument one (one of the documented
  `-Woverloaded-virtual` suppressions), so a base-class handler would call a different
  function. Not done.

## Decisions (2026-12-12)

William Emerison Six <billsix@gmail.com>, 2026-12-12: work on these six tasks on branch
`overnight-2026-12-12`, "use your discretion for all open questions". The agent's
answers, made under that go-ahead:

1. **9a: the contained `cTurtleBoss` → `cTurtle` fold only**, and only for methods whose
   bodies a diff shows to be identical apart from names; the parameterized ones (state
   enum, sounds, speeds) are listed, not forced. The full `cWalkingEnemy` base is not
   attempted.
2. **9b: yes, after the CEGUI 0.8 port**, so the lambdas and stored connections are
   written once against the 0.8 API. If the port does not land, 9b is done on 0.7.9.
