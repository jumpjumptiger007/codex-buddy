#include "codex_body_assets.h"

#define CODEX_BODY_FRAME_BYTES (240u * 320u * 2u)

#define DECLARE_FRAME(name) \
    extern const uint8_t codex_body_##name##_start[] \
        __asm__("_binary_generated_codex_body_" #name "_rgb565_start")

DECLARE_FRAME(offline);
DECLARE_FRAME(idle);
DECLARE_FRAME(working);
DECLARE_FRAME(attention);
DECLARE_FRAME(done);

#define FRAME_DESCRIPTOR(name) { \
    .header = { \
        .magic = LV_IMAGE_HEADER_MAGIC, \
        .cf = LV_COLOR_FORMAT_RGB565, \
        .w = 240, \
        .h = 320, \
        .stride = 240u * 2u, \
    }, \
    .data_size = CODEX_BODY_FRAME_BYTES, \
    .data = codex_body_##name##_start, \
}

static const lv_image_dsc_t s_offline = FRAME_DESCRIPTOR(offline);
static const lv_image_dsc_t s_idle = FRAME_DESCRIPTOR(idle);
static const lv_image_dsc_t s_working = FRAME_DESCRIPTOR(working);
static const lv_image_dsc_t s_attention = FRAME_DESCRIPTOR(attention);
static const lv_image_dsc_t s_done = FRAME_DESCRIPTOR(done);

const lv_image_dsc_t *passport_ui_shell_background_for_lifecycle(
    passport_ui_lifecycle_t lifecycle)
{
    switch (lifecycle) {
    case PASSPORT_UI_LIFECYCLE_IDLE:
        return &s_idle;
    case PASSPORT_UI_LIFECYCLE_WORKING:
        return &s_working;
    case PASSPORT_UI_LIFECYCLE_ATTENTION:
        return &s_attention;
    case PASSPORT_UI_LIFECYCLE_DONE:
        return &s_done;
    case PASSPORT_UI_LIFECYCLE_OFFLINE:
    default:
        return &s_offline;
    }
}

uint32_t passport_ui_shell_background_flash_bytes(void)
{
    return 5u * CODEX_BODY_FRAME_BYTES;
}
