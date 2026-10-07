idf_component_register(
    SRCS "main.c"
         "ambient_r3_build_seam.c"
         "codex_body_assets.c"
         "passport_ui_model.c"
         "passport_ui_presenter.c"
         "passport_ui_quota_bar.c"
         "passport_ui_shell.c"
    INCLUDE_DIRS "."
    REQUIRES bsp ambient_ble ambient_session
    EMBED_FILES
         "generated/codex_body_offline.rgb565"
         "generated/codex_body_idle.rgb565"
         "generated/codex_body_working.rgb565"
         "generated/codex_body_attention.rgb565"
         "generated/codex_body_done.rgb565"
)
