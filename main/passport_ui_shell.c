#include "passport_ui_shell.h"

#include <stdio.h>
#include <string.h>

#include "bsp_pins.h"
#include "codex_body_assets.h"

#define COLOR_TRACK 0x1A1B2A
#define COLOR_FIVE_LIGHT 0xFFE49A
#define COLOR_FIVE_SEPARATOR 0xE2AA62
#define COLOR_FIVE_TOP 0xFFEDC2
#define COLOR_FIVE_BOTTOM 0xC6A663
#define COLOR_WEEK_LIGHT 0xB7D7FF
#define COLOR_WEEK_SEPARATOR 0x7398C8
#define COLOR_WEEK_TOP 0xECF3FF
#define COLOR_WEEK_BOTTOM 0x627EAD
#define COLOR_QUOTA_TEXT_FIVE 0xFFE49A
#define COLOR_QUOTA_TEXT_WEEK 0xB7D7FF
#define QUOTA_SEGMENT_WIDTH 7
#define QUOTA_SEGMENT_LIGHT_WIDTH 6

static void draw_fill(lv_layer_t *layer,
                      int32_t x,
                      int32_t y,
                      int32_t width,
                      int32_t height,
                      uint32_t color)
{
    if (width <= 0 || height <= 0) return;
    lv_area_t area = {
        .x1 = x,
        .y1 = y,
        .x2 = x + width - 1,
        .y2 = y + height - 1,
    };
    lv_draw_fill_dsc_t descriptor;
    lv_draw_fill_dsc_init(&descriptor);
    descriptor.color = lv_color_hex(color);
    descriptor.opa = LV_OPA_COVER;
    lv_draw_fill(layer, &descriptor, &area);
}

static void draw_quota_bar(lv_event_t *event)
{
    if (lv_event_get_code(event) != LV_EVENT_DRAW_MAIN) return;

    lv_obj_t *object = lv_event_get_current_target_obj(event);
    const passport_ui_quota_draw_context_t *context =
        lv_event_get_user_data(event);
    lv_layer_t *layer = lv_event_get_layer(event);
    if (!object || !context || !layer) return;

    lv_area_t bounds;
    lv_obj_get_coords(object, &bounds);
    const int32_t x = bounds.x1;
    const int32_t y = bounds.y1;
    const bool weekly = context->weekly_palette;
    const uint32_t light = weekly ? COLOR_WEEK_LIGHT : COLOR_FIVE_LIGHT;
    const uint32_t separator = weekly ? COLOR_WEEK_SEPARATOR
                                      : COLOR_FIVE_SEPARATOR;
    const uint32_t top = weekly ? COLOR_WEEK_TOP : COLOR_FIVE_TOP;
    const uint32_t bottom = weekly ? COLOR_WEEK_BOTTOM : COLOR_FIVE_BOTTOM;
    const int32_t fill_width = context->filled_pixels;

    /* Cover the complete baked sample fill before drawing the live value. */
    draw_fill(layer, x, y, PASSPORT_UI_QUOTA_BAR_WIDTH,
              PASSPORT_UI_QUOTA_BAR_HEIGHT, COLOR_TRACK);
    if (fill_width == 0) return;

    draw_fill(layer, x, y, fill_width, 1, top);
    for (int32_t segment_x = 0; segment_x < fill_width;
         segment_x += QUOTA_SEGMENT_WIDTH) {
        const int32_t segment_length =
            fill_width - segment_x < QUOTA_SEGMENT_WIDTH
                ? fill_width - segment_x
                : QUOTA_SEGMENT_WIDTH;
        const int32_t light_length =
            segment_length < QUOTA_SEGMENT_LIGHT_WIDTH
                ? segment_length
                : QUOTA_SEGMENT_LIGHT_WIDTH;
        draw_fill(layer, x + segment_x, y + 1, light_length,
                  PASSPORT_UI_QUOTA_BAR_HEIGHT - 2, light);
        draw_fill(layer, x + segment_x + light_length, y + 1,
                  segment_length - light_length,
                  PASSPORT_UI_QUOTA_BAR_HEIGHT - 2, separator);
    }
    draw_fill(layer, x, y + PASSPORT_UI_QUOTA_BAR_HEIGHT - 1, fill_width, 1,
              bottom);
}

static void update_bar(lv_obj_t *object,
                       passport_ui_quota_draw_context_t *context,
                       const passport_ui_quota_view_t *quota)
{
    const passport_ui_quota_bar_t bar =
        passport_ui_quota_bar_from_view(quota);
    const uint16_t next_width = bar.valid_fill ? bar.filled_pixels : 0;
    if (context->filled_pixels != next_width) {
        context->filled_pixels = next_width;
        lv_obj_invalidate(object);
    }
}

static void update_readout(lv_obj_t *object,
                           char *retained_text,
                           size_t text_capacity,
                           const char *prefix,
                           const passport_ui_quota_view_t *quota)
{
    const passport_ui_quota_bar_t bar =
        passport_ui_quota_bar_from_view(quota);
    char next_text[PASSPORT_UI_QUOTA_READOUT_TEXT_CAPACITY];
    if (bar.valid_fill) {
        (void)snprintf(next_text, sizeof(next_text), "%s %u%%", prefix,
                       (unsigned)bar.display_percent);
    } else {
        (void)snprintf(next_text, sizeof(next_text), "%s --", prefix);
    }

    const size_t next_length = strlen(next_text) + 1;
    if (next_length > text_capacity || strcmp(retained_text, next_text) == 0) {
        return;
    }
    memcpy(retained_text, next_text, next_length);
    /* Rebind the same shell-owned static buffer so LVGL refreshes its cached
     * text layout without allocating a replacement string. */
    lv_label_set_text_static(object, retained_text);
}

bool passport_ui_shell_update(passport_ui_shell_t *shell,
                              const passport_ui_view_t *view)
{
    if (!shell || !shell->root || !shell->background ||
        !shell->short_quota_bar || !shell->weekly_quota_bar ||
        !shell->short_quota_readout || !shell->weekly_quota_readout || !view) {
        return false;
    }

    const lv_image_dsc_t *background =
        passport_ui_shell_background_for_lifecycle(view->lifecycle);
    if (background != shell->background_source) {
        shell->background_source = background;
        lv_image_set_src(shell->background, background);
    }

    update_bar(shell->short_quota_bar, &shell->short_quota_draw,
               &view->short_window);
    update_bar(shell->weekly_quota_bar, &shell->weekly_quota_draw,
               &view->weekly_window);
    update_readout(shell->short_quota_readout, shell->short_quota_text,
                   sizeof(shell->short_quota_text), "5h left",
                   &view->short_window);
    update_readout(shell->weekly_quota_readout, shell->weekly_quota_text,
                   sizeof(shell->weekly_quota_text), "week left",
                   &view->weekly_window);
    return true;
}

static lv_obj_t *create_quota_readout(lv_obj_t *root,
                                      int32_t y,
                                      uint32_t text_color,
                                      const char *text)
{
    lv_obj_t *label = lv_label_create(root);
    if (!label) return NULL;
    lv_obj_set_pos(label, PASSPORT_UI_QUOTA_READOUT_X, y);
    lv_obj_set_size(label, PASSPORT_UI_QUOTA_READOUT_WIDTH,
                    PASSPORT_UI_QUOTA_READOUT_HEIGHT);
    lv_obj_set_style_bg_opa(label, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(label, 0, 0);
    lv_obj_set_style_radius(label, 0, 0);
    lv_obj_set_style_pad_all(label, 0, 0);
    lv_obj_set_style_text_font(label, &lv_font_unscii_8, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(text_color), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_RIGHT, 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_CLIP);
    lv_label_set_text_static(label, text);
    return label;
}

bool passport_ui_shell_create(passport_ui_shell_t *shell,
                              const passport_ui_view_t *initial_view)
{
    if (!shell || !initial_view || shell->root) return false;

    shell->root = lv_obj_create(NULL);
    if (!shell->root) goto failed;
    lv_obj_set_size(shell->root, BSP_LCD_W, BSP_LCD_H);
    lv_obj_set_style_bg_color(shell->root, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(shell->root, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(shell->root, 0, 0);
    lv_obj_set_style_radius(shell->root, 0, 0);
    lv_obj_set_style_pad_all(shell->root, 0, 0);
    lv_obj_remove_flag(shell->root, LV_OBJ_FLAG_SCROLLABLE);

    shell->background = lv_image_create(shell->root);
    if (!shell->background) goto failed;
    lv_obj_set_pos(shell->background, 0, 0);
    lv_obj_set_size(shell->background, BSP_LCD_W, BSP_LCD_H);
    lv_image_set_antialias(shell->background, false);

    shell->short_quota_draw = (passport_ui_quota_draw_context_t){
        .weekly_palette = false,
    };
    shell->short_quota_bar = lv_obj_create(shell->root);
    if (!shell->short_quota_bar) goto failed;
    lv_obj_set_pos(shell->short_quota_bar, PASSPORT_UI_QUOTA_BAR_X,
                   PASSPORT_UI_SHORT_BAR_Y);
    lv_obj_set_size(shell->short_quota_bar, PASSPORT_UI_QUOTA_BAR_WIDTH,
                    PASSPORT_UI_QUOTA_BAR_HEIGHT);
    lv_obj_set_style_bg_opa(shell->short_quota_bar, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(shell->short_quota_bar, 0, 0);
    lv_obj_set_style_radius(shell->short_quota_bar, 0, 0);
    lv_obj_set_style_pad_all(shell->short_quota_bar, 0, 0);
    lv_obj_remove_flag(shell->short_quota_bar, LV_OBJ_FLAG_SCROLLABLE);
    if (!lv_obj_add_event_cb(shell->short_quota_bar, draw_quota_bar,
                             LV_EVENT_DRAW_MAIN,
                             &shell->short_quota_draw)) {
        goto failed;
    }

    shell->weekly_quota_draw = (passport_ui_quota_draw_context_t){
        .weekly_palette = true,
    };
    shell->weekly_quota_bar = lv_obj_create(shell->root);
    if (!shell->weekly_quota_bar) goto failed;
    lv_obj_set_pos(shell->weekly_quota_bar, PASSPORT_UI_QUOTA_BAR_X,
                   PASSPORT_UI_WEEKLY_BAR_Y);
    lv_obj_set_size(shell->weekly_quota_bar, PASSPORT_UI_QUOTA_BAR_WIDTH,
                    PASSPORT_UI_QUOTA_BAR_HEIGHT);
    lv_obj_set_style_bg_opa(shell->weekly_quota_bar, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(shell->weekly_quota_bar, 0, 0);
    lv_obj_set_style_radius(shell->weekly_quota_bar, 0, 0);
    lv_obj_set_style_pad_all(shell->weekly_quota_bar, 0, 0);
    lv_obj_remove_flag(shell->weekly_quota_bar, LV_OBJ_FLAG_SCROLLABLE);
    if (!lv_obj_add_event_cb(shell->weekly_quota_bar, draw_quota_bar,
                             LV_EVENT_DRAW_MAIN,
                             &shell->weekly_quota_draw)) {
        goto failed;
    }

    shell->short_quota_readout = create_quota_readout(
        shell->root, PASSPORT_UI_QUOTA_READOUT_SHORT_Y,
        COLOR_QUOTA_TEXT_FIVE, shell->short_quota_text);
    if (!shell->short_quota_readout) goto failed;
    shell->weekly_quota_readout = create_quota_readout(
        shell->root, PASSPORT_UI_QUOTA_READOUT_WEEKLY_Y,
        COLOR_QUOTA_TEXT_WEEK, shell->weekly_quota_text);
    if (!shell->weekly_quota_readout) goto failed;

    if (!passport_ui_shell_update(shell, initial_view)) goto failed;
    lv_screen_load(shell->root);
    return true;

failed:
    if (shell->root) lv_obj_delete(shell->root);
    memset(shell, 0, sizeof(*shell));
    return false;
}
