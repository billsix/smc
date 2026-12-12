#!/usr/bin/env bash
# Count the references to each remaining dead-code candidate in smc/src (definitions
# included), so a symbol whose only hits are its declaration and definition is a
# removal lead. Run from the repo root; prints "<count> <symbol>" sorted by count.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)/smc/src"
symbols=(
    Render_From_Thread Make_GL_Context_Current Make_GL_Context_Inactive Render_Finish
    m_render_thread m_default_buffer m_rgb_size m_double_buffer SMC_RENDER_THREAD_TEST
    Get_Pixel Get_Rect Get_Rect_pos rotate3d Get_Intersection Distance_to_Line cSize_Float
    Action_Stop_Shoot Process_Input m_next_level_filename m_delayed_unload
    Change_Game_Setting Change_Video_Setting Change_Audio_Setting Change_Controls_Setting
    Change_Editor_Setting m_is_quit Level_Select m_load_count m_debug game_res_w game_res_w
    pFramerate
)
for s in "${symbols[@]}"; do
    printf '%s %s\n' "$(git grep -w -c "$s" -- . | awk -F: '{n += $2} END {print n + 0}')" "$s"
done | sort -n | uniq
