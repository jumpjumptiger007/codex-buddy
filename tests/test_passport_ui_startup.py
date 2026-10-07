from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
startup = (ROOT / "main/main.c").read_text(encoding="utf-8")
component = (ROOT / "main/CMakeLists.txt").read_text(encoding="utf-8")
shell = (ROOT / "main/passport_ui_shell.c").read_text(encoding="utf-8")

for required in (
    "bsp_display_init",
    "bsp_lvgl_init",
    "bsp_display_backlight",
    "passport_ui_view_init",
    "passport_ui_shell_create",
    "bsp_lvgl_lock",
    "bsp_lvgl_unlock",
):
    assert required in startup, f"product startup is missing {required}"

for forbidden in (
    "demo_navigation",
    "ui_pixel",
    "demo_audio",
    "demo_wifi",
    "demo_ble",
    "bsp_button_init",
    "bsp_audio_init",
    "bsp_battery_init",
    "xQueueCreate",
    "xTaskCreate",
):
    assert forbidden not in startup, f"product startup still references {forbidden}"

assert startup.index("bsp_lvgl_lock") < startup.index("passport_ui_shell_create")
assert startup.index("passport_ui_shell_create") < startup.index("bsp_lvgl_unlock")
assert '"codex_body_assets.c"' in component
assert '"passport_ui_quota_bar.c"' in component
for state in ("offline", "idle", "working", "attention", "done"):
    assert f'"generated/codex_body_{state}.rgb565"' in component
assert "demo_" not in component
assert "ui_pixel" not in component
assert '"bsp_pins.h"' in shell and "BSP_LCD_W, BSP_LCD_H" in shell
assert "lv_screen_load(shell->root)" in shell
assert "lv_image_set_src(shell->background, background)" in shell
assert "lv_obj_add_event_cb" in shell
assert "lv_obj_delete" in shell
assert "lv_event_get_code(event) != LV_EVENT_DRAW_MAIN" in shell
assert "passport_ui_quota_bar_from_view" in shell
assert "passport_ui_model.h" in (ROOT / "main/passport_ui_model.c").read_text(
    encoding="utf-8"
)

print("Passport UI startup contract tests: PASS")
