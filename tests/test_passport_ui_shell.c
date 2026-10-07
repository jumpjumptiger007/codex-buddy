#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "passport_ui_shell.h"
#include "codex_body_assets.h"

#define FAKE_OBJECT_CAPACITY 8
#define DRAW_CAPACITY 128

static lv_obj_t s_objects[FAKE_OBJECT_CAPACITY];
static size_t s_object_count;
static size_t s_root_count;
static size_t s_screen_load_count;
static size_t s_delete_count;
static size_t s_draw_count;
static lv_area_t s_draw_areas[DRAW_CAPACITY];
static lv_color_t s_draw_colors[DRAW_CAPACITY];
static lv_layer_t s_layer;

const uint8_t offline_data[1] __asm__(
    "_binary_generated_codex_body_offline_rgb565_start") = {0};
const uint8_t idle_data[1] __asm__(
    "_binary_generated_codex_body_idle_rgb565_start") = {0};
const uint8_t working_data[1] __asm__(
    "_binary_generated_codex_body_working_rgb565_start") = {0};
const uint8_t attention_data[1] __asm__(
    "_binary_generated_codex_body_attention_rgb565_start") = {0};
const uint8_t done_data[1] __asm__(
    "_binary_generated_codex_body_done_rgb565_start") = {0};

static lv_obj_t *new_object(lv_obj_t *parent)
{
    assert(s_object_count < FAKE_OBJECT_CAPACITY);
    lv_obj_t *object = &s_objects[s_object_count++];
    memset(object, 0, sizeof(*object));
    object->parent = parent;
    if (!parent) ++s_root_count;
    return object;
}

lv_obj_t *lv_obj_create(lv_obj_t *parent) { return new_object(parent); }
lv_obj_t *lv_image_create(lv_obj_t *parent)
{
    lv_obj_t *object = new_object(parent);
    object->image = true;
    return object;
}
lv_obj_t *lv_label_create(lv_obj_t *parent) { return new_object(parent); }
void lv_obj_set_pos(lv_obj_t *object, int32_t x, int32_t y)
{
    object->x = x;
    object->y = y;
}
void lv_obj_set_size(lv_obj_t *object, int32_t width, int32_t height)
{
    object->width = width;
    object->height = height;
}
void lv_obj_set_style_bg_color(lv_obj_t *object, lv_color_t color, uint32_t selector)
{
    (void)selector;
    object->background = color;
}
void lv_obj_set_style_bg_opa(lv_obj_t *object, uint8_t opa, uint32_t selector)
{
    (void)object;
    (void)opa;
    (void)selector;
}
void lv_obj_set_style_border_width(lv_obj_t *object, int32_t width, uint32_t selector)
{
    (void)object;
    (void)width;
    (void)selector;
}
void lv_obj_set_style_radius(lv_obj_t *object, int32_t radius, uint32_t selector)
{
    (void)object;
    (void)radius;
    (void)selector;
}
void lv_obj_set_style_pad_all(lv_obj_t *object, int32_t padding, uint32_t selector)
{
    (void)object;
    (void)padding;
    (void)selector;
}
void lv_obj_remove_flag(lv_obj_t *object, lv_obj_flag_t flag)
{
    (void)object;
    (void)flag;
}
void *lv_obj_add_event_cb(lv_obj_t *object,
                          void (*callback)(lv_event_t *),
                          lv_event_code_t filter,
                          void *user_data)
{
    assert(filter == LV_EVENT_DRAW_MAIN);
    object->event_cb = callback;
    object->event_user_data = user_data;
    return object;
}
void lv_obj_get_coords(lv_obj_t *object, lv_area_t *area)
{
    int32_t x = object->x;
    int32_t y = object->y;
    for (lv_obj_t *parent = object->parent; parent; parent = parent->parent) {
        x += parent->x;
        y += parent->y;
    }
    *area = (lv_area_t){ x, y, x + object->width - 1, y + object->height - 1 };
}
void lv_obj_invalidate(lv_obj_t *object) { ++object->invalidate_count; }
void lv_image_set_src(lv_obj_t *object, const void *source)
{
    assert(object->image);
    object->image_source = source;
}
void lv_image_set_antialias(lv_obj_t *object, bool enabled)
{
    (void)object;
    assert(!enabled);
}
void lv_draw_fill_dsc_init(lv_draw_fill_dsc_t *descriptor)
{
    memset(descriptor, 0, sizeof(*descriptor));
    descriptor->opa = LV_OPA_COVER;
}
void lv_draw_fill(lv_layer_t *layer,
                  const lv_draw_fill_dsc_t *descriptor,
                  const lv_area_t *area)
{
    (void)layer;
    assert(s_draw_count < DRAW_CAPACITY);
    s_draw_areas[s_draw_count] = *area;
    s_draw_colors[s_draw_count] = descriptor->color;
    ++s_draw_count;
}
lv_event_code_t lv_event_get_code(lv_event_t *event) { return event->code; }
lv_obj_t *lv_event_get_current_target_obj(lv_event_t *event) { return event->target; }
void *lv_event_get_user_data(lv_event_t *event) { return event->user_data; }
lv_layer_t *lv_event_get_layer(lv_event_t *event) { return event->layer; }
void lv_screen_load(lv_obj_t *screen)
{
    assert(screen && !screen->parent);
    ++s_screen_load_count;
}
void lv_obj_delete(lv_obj_t *object)
{
    assert(object);
    object->deleted = true;
    ++s_delete_count;
}

static void reset_fake_lvgl(void)
{
    memset(s_objects, 0, sizeof(s_objects));
    memset(s_draw_areas, 0, sizeof(s_draw_areas));
    memset(s_draw_colors, 0, sizeof(s_draw_colors));
    s_object_count = s_root_count = s_screen_load_count = s_delete_count = 0;
    s_draw_count = 0;
}

static void test_lifecycle_asset_mapping(void)
{
    assert(passport_ui_shell_background_for_lifecycle(
               PASSPORT_UI_LIFECYCLE_OFFLINE)->data == offline_data);
    assert(passport_ui_shell_background_for_lifecycle(
               PASSPORT_UI_LIFECYCLE_OFFLINE) ==
           passport_ui_shell_background_for_lifecycle(
               (passport_ui_lifecycle_t)99));
    assert(passport_ui_shell_background_for_lifecycle(
               PASSPORT_UI_LIFECYCLE_IDLE)->data == idle_data);
    assert(passport_ui_shell_background_for_lifecycle(
               PASSPORT_UI_LIFECYCLE_WORKING)->data == working_data);
    assert(passport_ui_shell_background_for_lifecycle(
               PASSPORT_UI_LIFECYCLE_ATTENTION)->data == attention_data);
    assert(passport_ui_shell_background_for_lifecycle(
               PASSPORT_UI_LIFECYCLE_DONE)->data == done_data);
    assert(passport_ui_shell_background_flash_bytes() == 768000u);
}

static void test_retained_shell_and_live_quota_bars(void)
{
    reset_fake_lvgl();
    passport_ui_view_t initial;
    passport_ui_view_init(&initial);
    passport_ui_shell_t shell = PASSPORT_UI_SHELL_INITIALIZER;
    assert(passport_ui_shell_create(&shell, &initial));
    assert(s_object_count == PASSPORT_UI_SHELL_OBJECT_COUNT);
    assert(s_root_count == 1 && s_screen_load_count == 1 && s_delete_count == 0);
    assert(shell.root->width == 240 && shell.root->height == 320);
    assert(shell.background->parent == shell.root);
    assert(shell.background->x == 0 && shell.background->y == 0);
    assert(shell.background->width == 240 && shell.background->height == 320);
    assert(shell.background->image_source ==
           passport_ui_shell_background_for_lifecycle(
               PASSPORT_UI_LIFECYCLE_OFFLINE));
    assert(shell.short_quota_bar->x == 77 && shell.short_quota_bar->y == 255);
    assert(shell.short_quota_bar->width == 141 &&
           shell.short_quota_bar->height == 8);
    assert(shell.weekly_quota_bar->x == 77 &&
           shell.weekly_quota_bar->y == 276);
    assert(shell.weekly_quota_bar->width == 141 &&
           shell.weekly_quota_bar->height == 8);
    assert(shell.short_quota_draw.filled_pixels == 0);
    assert(shell.weekly_quota_draw.filled_pixels == 0);

    lv_obj_t *const root = shell.root;
    lv_obj_t *const background = shell.background;
    lv_obj_t *const short_bar = shell.short_quota_bar;
    lv_obj_t *const weekly_bar = shell.weekly_quota_bar;
    passport_ui_view_t view;
    const double values[] = {82.0, 64.0, 19.0, 100.0};
    const uint16_t expected[] = {116, 90, 27, 141};
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        passport_ui_view_init(&view);
        view.lifecycle = PASSPORT_UI_LIFECYCLE_WORKING;
        view.short_window.available = true;
        view.short_window.remaining_percent_present = true;
        view.short_window.remaining_percent = values[i];
        view.weekly_window.available = true;
        view.weekly_window.remaining_percent_present = true;
        view.weekly_window.remaining_percent = values[i];
        assert(passport_ui_shell_update(&shell, &view));
        assert(shell.short_quota_draw.filled_pixels == expected[i]);
        assert(shell.weekly_quota_draw.filled_pixels == expected[i]);
        assert(shell.background->image_source ==
               passport_ui_shell_background_for_lifecycle(
                   PASSPORT_UI_LIFECYCLE_WORKING));
        assert(s_object_count == PASSPORT_UI_SHELL_OBJECT_COUNT);
        assert(shell.root == root && shell.background == background);
        assert(shell.short_quota_bar == short_bar &&
               shell.weekly_quota_bar == weekly_bar);
        assert(s_root_count == 1 && s_screen_load_count == 1 &&
               s_delete_count == 0);
    }

    passport_ui_view_init(&view);
    view.short_window.available = true;
    view.short_window.used_percent_present = true;
    view.short_window.used_percent = 18.0;
    assert(passport_ui_shell_update(&shell, &view));
    assert(shell.short_quota_draw.filled_pixels == 0);
    assert(shell.background->image_source ==
           passport_ui_shell_background_for_lifecycle(
               PASSPORT_UI_LIFECYCLE_OFFLINE));

    view.short_window.remaining_percent_present = true;
    view.short_window.remaining_percent = 35.0;
    assert(passport_ui_shell_update(&shell, &view));
    assert(shell.short_quota_draw.filled_pixels == 49);
    assert(shell.background->image_source ==
           passport_ui_shell_background_for_lifecycle(
               PASSPORT_UI_LIFECYCLE_OFFLINE));

    passport_ui_view_init(&view);
    view.lifecycle = PASSPORT_UI_LIFECYCLE_IDLE;
    view.weekly_window.available = true;
    view.weekly_window.remaining_percent_present = true;
    view.weekly_window.remaining_percent = 35.0;
    assert(passport_ui_shell_update(&shell, &view));
    assert(shell.weekly_quota_draw.filled_pixels == 49);
    assert(shell.short_quota_draw.filled_pixels == 0);
    assert(shell.background->image_source ==
           passport_ui_shell_background_for_lifecycle(
               PASSPORT_UI_LIFECYCLE_IDLE));
    assert(shell.root == root && shell.background == background);

    s_draw_count = 0;
    lv_event_t event = {
        .target = shell.weekly_quota_bar,
        .code = LV_EVENT_DRAW_MAIN,
        .user_data = &shell.weekly_quota_draw,
        .layer = &s_layer,
    };
    shell.weekly_quota_bar->event_cb(&event);
    assert(s_draw_count > 4);
    assert(s_draw_areas[0].x1 == 77 && s_draw_areas[0].y1 == 276);
    assert(s_draw_areas[0].x2 == 217 && s_draw_areas[0].y2 == 283);
    assert(s_draw_colors[0] == 0x1A1B2A);
    assert(s_draw_areas[s_draw_count - 1].y1 == 283);
    assert(s_draw_colors[s_draw_count - 1] == 0x627EAD);

    const size_t object_count = s_object_count;
    assert(!passport_ui_shell_create(&shell, &view));
    assert(s_object_count == object_count && s_root_count == 1);
}

int main(void)
{
    test_lifecycle_asset_mapping();
    test_retained_shell_and_live_quota_bars();
    return 0;
}
