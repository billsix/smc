# Refactoring Secret Maryo Chronicles to modern C++ — a worked example

A durable, per-pattern record of how the 2010-era SMC codebase (C++98/03 compiled under
GCC's default) was modernized to C++23, one old pattern at a time, each replaced with
the language or library feature designed to replace it. Read it as a tutorial: each
section is *the old pattern → the modern replacement → what it caught or fixed → how it
was verified*. It also records, honestly, what was deliberately NOT done and why.

Grounded in the verified reference set `tasks/reference/smc/` (object model, ownership,
game loop). The cross-project method behind all of this — "flip the definition, let the
compiler enumerate the work" and the raw→`unique_ptr` migration idioms — is in the
sandbox reference doc `cpp-ownership-migration.md`.

> **A second pass followed this one (2026-10-15,
> `tasks/archive/2026/10/15/smc-apply-cpp-coding-standard.md`):** it applied the shared
> `cpp-coding-standard.md` and refined the ownership shapes recorded below —
> always-present non-polymorphic subobjects moved from `unique_ptr` to **value**
> members, and the singletons moved from plain `unique_ptr` members to a `cOwned<T>`
> wrapper destroyed in reverse declaration order. Where a section below shows a
> `unique_ptr` member that is a plain value today, that pass is why; the method is
> `cpp-ownership-migration.md` ("The second pass").

## The setup that made it safe

- **Pinned standard + warnings first.** `configure.ac` set only `-Wall` and no `-std=`,
  so the code was C++98/03 built as gnu++17 by accident. Step 0 pinned
  `-std=c++23 -Wall -Wextra` and recorded the warning count (4662) as the progress
  metric. Nothing else can be trusted modern until the standard is pinned.
- **A regression gate per change.** `make image` (a Fedora-44 + vendored-CEGUI container
  build) plus `tools/smoke_headless.sh` (a 30 s Xvfb launch, hard-killed, with a process
  audit) ran after every step. The gate proves *builds + links + starts + runs 30 s
  without crashing*; it does NOT prove gameplay or teardown (the smoke SIGKILLs), so
  behavioral changes are gated by the maintainer's play-test. Distinct, single-purpose
  commits make a regression bisectable.

## The mechanical sweeps (compiler-enforced, behavior-preserving)

These are the safe bulk — done with `clang-tidy -fix` (per-file flags, `-header-filter`
scoped to `smc/src` so vendored code is never touched) and verified by rebuild:

| Old pattern | Modern replacement | Notes |
| -- | -- | -- |
| `virtual` overrides with no marker | `override` on every overrider (`modernize-use-override`) | +611 across 59 files; no signature-mismatch surprises |
| `NULL` | `nullptr` (`modernize-use-nullptr`) | 400 converted; 87 macro/ambiguous left |
| `typedef` | `using` (`modernize-use-using`) | all |
| `return 1;` / `bool x = 0` | `true`/`false` (`modernize-use-bool-literals`) | all |
| `push_back(std::string("x"))` | `emplace_back("x")` (`modernize-use-emplace`) | 247 |
| empty `~cFoo() {}` / `cFoo() {}` | `= default` (`modernize-use-equals-default`) | 37 — but see the wart below |
| explicit iterator `for` loops | range-`for` (`modernize-loop-convert`) | 252 |

**clang-tidy warts on old code (each verified, not trusted blindly):**

- `modernize-use-equals-default` *botched* a copy constructor with a member-init list
  and rewrote three hand-written `operator=` to `= default` (a copy/assign semantics
  change) — those four were reverted; only the destructor/default-ctor conversions were
  kept.
- `modernize-loop-convert` names each range-`for` variable after its container, so a
  member container `m_foos` yielded a local `m_foo` (breaks the `m_` = member
  convention); a scoped rename codemod fixed the 32 such locals.

## Boost dropped for the standard library

- `boost::filesystem` → `<filesystem>` in `core/filesystem/filesystem.cpp` (namespace
  alias + `file_type` enum names). The one live Boost user.
- `boost::thread` and the never-enabled `SMC_RENDER_THREAD_TEST` render-thread
  experiment: deleted entirely (the member, the include, `Render_From_Thread`, the
  threaded branch of `Render`).
- The three `AC_CHECK_LIB([boost_*])` and `boost-devel` from the image: removed. The
  image now builds and links with no Boost present.

## The ownership migration — raw owning pointers → `unique_ptr` (the centerpiece)

The pre-C++11 codebase owned everything through raw `T*` / `vector<T*>` and hand
`delete`. This was migrated to `unique_ptr` ownership, in distinct commits, each
building + smoking green:

- **The render queue** (`cRenderQueue`): `vector<cRender_Request*>` →
  `vector<unique_ptr<…>>`. `Add` adopts the incoming raw pointer, so the 61
  `Add(new c*_Request)` call sites are untouched; `Clear` frees by erase
  (`std::erase_if`), no hand-`delete`.
- **`cObject_Manager<T>`** (the base of 12 manager subclasses): the public
  `vector<T*> objects` → `vector<unique_ptr<T>>`. This is atomic (all subclasses share
  the one typed member). It fixes two long-dead bugs *by construction* and turns ~63
  `->objects` loops into range-`for`. Method idioms: `Add` adopts via
  `emplace_back(raw)`; `Delete` erases (frees) or `release()`s when `delete_data=false`;
  `Get_Pointer` returns `.get()`; `find` → `find_if` over the `unique_ptr`.
- **`cSprite_Manager`** semantics preserved: auto-destroy slot reuse via `reset()`;
  `Move_To_Front/Back` move ownership (move-out / erase / reinsert) instead of erasing a
  raw copy; the player (`m_disallow_managed_delete`) is `release()`d before erase, not
  freed.
- **`cLayer` un-derived** from `cObject_Manager`: it only *borrows* the overworld line
  points (the sprite manager owns them), so it became a plain non-owning
  `vector<cLayer_Line_Point_Start*>`, removing a double-ownership hazard before the base
  flip.
- **`cObjectCollisionType` predicates** → lambdas over `unique_ptr` (retiring
  `std::binary_function`/`std::bind2nd`, both removed in C++17); collision-list
  transfers use `std::make_move_iterator`.
- **`Copy()`** → returns `std::unique_ptr<cSprite>` across 34 sprite classes (was a
  covariant raw `T*`), so a clone's ownership is explicit at the call boundary.
- **The savegame graph** (`cSave_*` owning lists + spawned-sprite lists) → `unique_ptr`,
  with parser→struct handoffs via `swap`/`release`.

**The lesson the smoke + gdb caught (a double-free that compiled fine):**
`Add_Collisions` *moved* collisions from a temporary list into a raw-owning list and
then `clear()`ed the source — a move that worked only because clearing a raw-pointer
vector frees nothing. Once the source became `vector<unique_ptr>`, `.clear()` freed them
too, so each was owned twice and freed twice. Fixed with `release()`. **A compile-clean
ownership migration is not a correct one** — for an ownership change the compiler proves
the types line up, not that nothing is freed twice; the runtime smoke (and gdb on its
crash) is the second oracle.

## One owning application object

The 24 process-global singletons were `new`ed in one hand-chosen order in `Init_Game`
and `delete`d in another in `Exit_Game` (the order disagreed in several places and
`pFramerate` was never freed — a leak). A `cApplication` now owns all 24 as `unique_ptr`
members; `Init_Game` creates each into its member and sets the `extern cX* pX` global as
a *borrowed alias* (so the thousands of `pX->` call sites are untouched); `Exit_Game`
`reset()`s them (the `pFramerate` leak is gone). The teardown *order* was preserved from
the original for safety — switching to automatic reverse-declaration teardown is a
follow-up, because teardown is smoke-invisible (the smoke SIGKILLs).

## Smaller safety wins

- The three `sprintf` into fixed `char` buffers in the HUD → `snprintf` with `sizeof`
  (buffer-overflow safety). Note: `std::format` was *rejected* here — the format strings
  come from gettext `_()` as printf-style (`"Points %08d"`), so `std::format`'s `{}`
  syntax would break the translation catalogs.

## Deliberately NOT done (and why) — the honest part

Modernization is also knowing which "obvious" changes cost more than they return:

- **`enum class`, done for 17 enums on 2026-12-12, without the ~860 qualification
  edits** the recon counted: each `.cpp` that uses an enum's values gets `using enum E;`
  after `namespace SMC {` (the house standard's form), headers qualify (`E::VALUE`), and
  the compiler lists every implicit int conversion left (12, now `static_cast`s; two
  were file writes the recon had classed as safe: `ArrayType` in savegames,
  `ParticleClipMode` in levels). An `int_to_string(Enum)` overload covers the
  `Game_Action` data bus. **Still unscoped, on purpose:** `performance_timer_type`,
  `AudioChannel` and `Maryo_imgpos`, which the code uses as integers (subscripts, SDL
  channel numbers, slot arithmetic; scoping would add a cast at every use), and the
  enums whose values are the level and save file format. Record:
  `tasks/archive/2026/12/12/smc-modernize-step-7-enums-dispatch.md`.
- **Type-tag `switch` → virtual dispatch, begun 2026-12-12:** two closed sets became
  virtual questions on `cEnemy` (`Is_Killed_By_Box`, `Falls_While_Frozen`). The trap
  they showed: a tag is not always the C++ type (`cFurball` re-tags itself
  `TYPE_FURBALL_BOSS`), so an override may need to answer from the tag it replaces. The
  rest (the `cLevel_Player` collision switches, the spika-versus-enemy rules) is a
  high-risk, smoke-invisible gameplay rewrite:
  `tasks/smc-type-tag-dispatch-remaining.md`.
- **Enemy dedup and CEGUI event lambdas, measured 2026-12-12, not done.** Of the 22
  methods `cTurtle` and `cTurtleBoss` share, one is identical after normalizing names,
  and they share no base below `cEnemy`. Stored CEGUI connections would protect nothing:
  every subscribed window is owned by its subscriber (editor widgets in
  `cSprite::m_editor_windows`, menu widgets under the layout root), so lambdas would be
  215 sites of unverifiable churn for boilerplate alone. Record:
  `tasks/archive/2026/12/12/smc-modernize-step-9-dedup-cegui.md`.
- **`int_to_string` → `std::to_string`, done 2026-12-12 for 168 calls** — not the
  gettext `%`-format or `ostringstream` sites. The safety check is reusable: a deleted
  catch-all `template <class T> f(T)` beside the `int` overload makes the compiler name
  every call whose argument is not already an `int`, which matters because a `float`
  silently truncated by an `int` parameter prints with decimals through `std::to_string`
  (`-Wconversion` is off). Record:
  `tasks/archive/2026/12/12/smc-modernize-step-8-strings-input.md`.
- **A once-per-frame input struct for the player**: not timing-neutral (some reads run
  in key-up handlers), so only the `keyboard || joystick` tests were named
  (`cLevel_Player::Is_*_Held`).
- **`#define` constants → `constexpr`**: most are `GAME_*_DIR`/`DATA_DIR` string macros
  used in compile-time literal concatenation (`DATA_DIR "/" GAME_LEVEL_DIR`), which only
  works with macros — they must stay. Only a few int constants are safely convertible;
  low value.

## Library code → the standard library (2026-11-07)

The F45 upgrade's `std::regex` matcher (replacing CEGUI's PCRE1 one) was the first of
these. Five more followed, each its own commit, each gated by gcc and clang `-Werror`
builds and the image smoke:

| Old | Standard replacement | Notes |
| -- | -- | -- |
| `int_to_string` / `float_to_string` / `string_to_int` … bodies (`ostringstream`, `istringstream`, a vendored stringencoders formatter) | `std::to_string`, `std::to_chars(fixed)`, `std::from_chars` | Only the ~5 helper **bodies** changed; the 460 call sites didn't, which removes the "too much churn" objection below. `parse_number<T>` keeps the `std::istream` semantics the level/save formats were written against: leading whitespace and `+` accepted, out-of-range clamps, an unsigned type wraps `-n`, garbage is 0. **Proved by an oracle** (`number_helper_oracle.py`, committed with the change in `883de88` and removed at archive; recover it with `git show 883de88:tasks/adhoc/smc-replace-libraries-with-std/number_helper_oracle.py`): old and new replayed over all 17,981 attribute values in `smc/data` + 20,000 random doubles × every precision: identical, except `float_to_string` for \|x\| ≥ 2³¹, where the old code ignored the precision (no game value is that large). The oracle's first run caught the two istream behaviors a plain `from_chars` loses (clamping, unsigned wrap). |
| `remove()` / `rename()`, throwing `fs::status` | `fs::remove` / `fs::rename` / `fs::status` with `std::error_code` | Same true/false results; a permission error in `File_Exists` no longer throws out of a bool query. |
| libpng driven by hand in `Save_Surface` | `IMG_SavePNG` on an SDL surface (`unique_ptr` with `SDL_FreeSurface` as deleter) | Not `std`, but it drops a direct dependency (SDL2_image was already required). The game no longer links libpng. |
| `rand()` / `srand(time())` | `<random>`: one `std::mt19937` (`Random_Engine()`), `Random_Below(n)` | `Random_Below` returns n's type and draws through `long long`, because `uniform_int_distribution` may not take `Uint8`. `Random_Below(0)` is 0 where `rand() % 0` was undefined. Codemod: `rand_to_random.py` (in commit `e8abeb9`, removed at archive). |
| `SDL_GetTicks` / `SDL_Delay` | `Ticks_Ms()` (`steady_clock`, ms since first use) / `Sleep_Ms()` (`sleep_for`) | The `cFramerate` fields keep their `Uint32` ms counts. Counting from first use, not boot, keeps a float animation phase precise. |

**Not a `std` swap, and why:** ISO C++ has no XML parser, so the game's XML file I/O
moved off CEGUI's XML classes onto the vendored pugixml instead (`core/xml.h`, the first
step of the CEGUI 0.8 port, `tasks/archive/2026/12/12/smc-cegui-0.8-port.md`).
`ostringstream` → `std::format` stays rejected wherever the format string comes from
gettext.

**A gate lesson from this pass:** `make image` had been COPYing the host tree's
generated `configure` (from before `configure.ac` gained the warning gate) and its `.o`
files, so it built **without** `-Werror` and reused host objects. `.dockerignore` now
excludes generated autotools files and build output; the CMake port that followed builds
out of tree (`/opt/smc-build`), which removes the class of problem. A gate is only a
gate if you check that its flags reach the compiler: read the generated `src/Makefile`'s
`CXXFLAGS`.

## The third pass: the manager classes and the stored borrows (2026-11-07)

The two ownership passes fixed **who frees** (`unique_ptr` storage,
`Add(std::unique_ptr<T>)`). The third pass dealt with what they left: the **`*_Manager`
classes** and the **stored borrows**. Record:
`tasks/archive/2026/11/07/smc-manager-classes-to-std-containers.md`.

- **Raw-pointer parameters stayed as they are.** C++ Core Guidelines `F.7`/`R.30`: a
  function that only uses an object takes `T*`/`T&`. The ~300 raw `T*` parameters are
  borrows, not leftovers.
- **Storage is a private member, not a base class.** `cObject_Manager<T>` (inheritance
  giving 10 subclasses a *public* owning vector) is deleted. Each class holds a private
  `Owning_Vector<T>` (`core/owning_vector.h`: `vector<unique_ptr<T>>` plus the shared
  lookups `Find_Owned`, `Erase_Owned`, `Release_Owned`, `Borrow_At`, `Index_Of`) and
  declares only what its callers use. Outside code iterates `Objects()`, a
  `std::views::transform` view of borrowed `T*`.
- **A class survives only for an invariant, and is named for it.** `cSprite_Store` keeps
  draw order, deferred destruction (slot reuse), and the on-add hook. `cTexture_Cache`
  and `cSound_Cache` look up by filename through an `unordered_map` index (first added
  wins, matching the old linear scan). `cLevel_Manager`, `cOverworld_Manager`,
  `cAnimation_Manager` and `cCampaign_Manager` keep game-state or loader logic.
  `cBackground_Manager` (a pure container) became `cLevel::m_backgrounds`.
  `cWorld_Sprite_Manager` (one `Add` override) became `cSprite_Store::m_on_add`, which
  `cOverworld` sets.
- **Stored references that can outlive their target are handles.** Six members (ground
  object, collision partner, the editor's selected/active/last-clicked object, the
  player's carried object) are `cSprite_Handle<T>` (`core/sprite_handle.h`). Every
  `cSprite` holds a never-reused serial registered for its lifetime, so a handle reads
  as `nullptr` once its sprite is freed, even if a new sprite reuses the address. While
  the target lives, it reads exactly like the old pointer. A slot-index-plus-generation
  handle did not fit: the store reorders its vector (`Move_To_Front`), and these members
  point across several stores and at the players, which no store owns.
- **Not changed:** the 35 `extern cX* pX` global aliases (passing context by reference
  is the end state, at thousands of call sites); the 15 `-Woverloaded-virtual`
  suppressions in the sprite hierarchy (deliberate narrowing, unrelated to the
  managers); `cFont_Manager` and `cResource_Manager` (behavior, not storage; the names
  were kept). The never-null `T*` → `T&` conversion was left for files edited for other
  reasons.

The general rule (four categories of stored borrow; when a container class earns its
existence) is in the shared standard's section "Stored borrows and 'manager' classes"
(github.com/billsix/runClaudeInContainer
`tasks/reference/coding-standards/cpp-coding-standard.md`).

## Verification status

Everything above builds and links under C++23 and passes the headless smoke. The
ownership and singleton work is play-test-verified through the first levels (maintainer,
2026-09-24). Teardown order, save/load round-trips, the overworld, and the editor are
covered by the maintainer's continued play-test, not the smoke.
