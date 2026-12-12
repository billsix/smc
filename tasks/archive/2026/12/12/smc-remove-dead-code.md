# Remove verified dead code

**Status:** done 2026-12-12 (branch `overnight-2026-12-12`)

**Created:** 2026-09-23, from the source analysis's live/dead ledger
(`tasks/reference/smc/README.md`).

## What was done

The analysis's "dead code to delete" ledger was worked through in two passes, every item
re-grepped at removal time rather than taken from the ledger.

- **2026-09-23** (branch `pre-modernization-fixes`): `cObject_Manager::Delete(size_t)`
  and `Switch_Array_Num`, `string_to_double`, `Get_Ground_Type_Name`, `Delete_Dir`,
  `Get_File_Size`, `cPreferences::Apply_Audio`, `cCampaign::Save`, five dead `cAudio`
  methods and `cSound_Manager::Delete_Sounds`; then `cVideo::Get_Pixel`,
  `cGL_Surface::Save`, `cImage_Manager::Copy`, `cSprite_Manager::Copy`, `REND_TEXT`.
- **2026-12-12** (branch `overnight-2026-12-12`), one commit per area: the no-op
  `cVideo::Render_Finish` and its 11 calls, `m_default_buffer` and the commented-out
  `SMC_RENDER_THREAD_TEST` switch (the render thread itself had gone with
  `boost::thread`); the unused geometry helpers, `cSize_Float` and `cCamera::Get_Rect`;
  `cSound_Cache::m_load_count`; the unreachable `cMenu_Options::Change_*_Setting` (six
  functions, about 200 lines: `Update` returned whenever `m_active > 0`, and every
  branch needed `m_active >= 5`), `cMenu_Start::Level_Select` (subscribed, body two
  todos) and `cMenu_Item::m_is_quit`; `cLevel`'s never-used delayed unload and
  `m_next_level_filename`, the empty `cLevel::Process_Input`,
  `cLevel_Player::Action_Stop_Shoot` and `cLevel_Manager::Init`; the five managers'
  `operator[]`s; `cSprite_Store::Delete_All`'s delayed mode. `game_res_w/h` became
  `inline constexpr`. 472 lines removed.
- **Kept, with the reason** (also in the reference ledger): `cVideo::m_rgb_size` and
  `m_double_buffer` are read; `cLevel_Player::Copy` is an override whose `nullptr` means
  "not copyable"; the `cMenuCore` Up stubs are called and their result used;
  `cAudio::m_debug` and `cJoystick::m_debug` are debug switches meant to be flipped in
  the source; every particle-editor handler is subscribed now. The ledger was wrong
  twice (`editor_level_enabled`/`editor_world_enabled` in September, the particle
  handlers and `m_rgb_size` in December), which is why every item was re-checked.
- **Verification:** each commit builds with gcc `-Werror` (`entrypoint/build.sh game`)
  and clang `-Werror` (`tools/compiler_gate.sh`, 0 warnings), the headless smoke run
  passes (alive at 30 s, clean `ps` audit), and `make format` is clean. The image was
  rebuilt from scratch at the branch base. Play-test: none needed beyond the
  maintainer's usual one; nothing removed was reachable.
- **Record:** `tasks/reference/smc/README.md` ("Removed 2026-12-12", "Kept after
  re-verification"). The discovery and the codemod were one-shot scripts in
  `tasks/adhoc/smc-remove-dead-code-2/`, deleted at the archive move.

## Decisions (2026-12-12)

William Emerison Six <billsix@gmail.com>, 2026-12-12: work on this task on branch
`overnight-2026-12-12`, "use your discretion for all open questions". The agent's
answers, made under that go-ahead:

- **Finish the deferred remainder**, each item re-grepped at removal time. The
  `SMC_RENDER_THREAD_TEST` remnant goes now: the Boost drop it was waiting for is done.
- **Virtual overrides** are removed only where a grep proves no call through the base
  (or the base method is removed with all overrides); otherwise kept and listed.
- **`cMenu_Options::Change_*_Setting`**: removed only if no subscription, call or
  name-string reference reaches it.
- **`game_res_w/h` → `constexpr`**: done if nothing assigns them.
- **The `m_debug` switches stay**: removing a developer's debug output destroys
  something useful, though no build turns it on.
