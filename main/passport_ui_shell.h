#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"
#include "passport_ui_model.h"
#include "passport_ui_quota_bar.h"

#define PASSPORT_UI_SHELL_OBJECT_COUNT 6u
#define PASSPORT_UI_QUOTA_READOUT_X 75
#define PASSPORT_UI_QUOTA_READOUT_WIDTH 116
#define PASSPORT_UI_QUOTA_READOUT_HEIGHT 9
#define PASSPORT_UI_QUOTA_READOUT_SHORT_Y 7
#define PASSPORT_UI_QUOTA_READOUT_WEEKLY_Y 16
#define PASSPORT_UI_QUOTA_READOUT_TEXT_CAPACITY 16u

typedef struct {
    uint16_t filled_pixels;
    bool weekly_palette;
} passport_ui_quota_draw_context_t;

/* Caller owns and zero-initializes the retained shell. Call from the LVGL task
 * or while holding bsp_lvgl_lock() from another task. */
typedef struct {
    lv_obj_t *root;
    lv_obj_t *background;
    lv_obj_t *short_quota_bar;
    lv_obj_t *weekly_quota_bar;
    lv_obj_t *short_quota_readout;
    lv_obj_t *weekly_quota_readout;
    const lv_image_dsc_t *background_source;
    passport_ui_quota_draw_context_t short_quota_draw;
    passport_ui_quota_draw_context_t weekly_quota_draw;
    char short_quota_text[PASSPORT_UI_QUOTA_READOUT_TEXT_CAPACITY];
    char weekly_quota_text[PASSPORT_UI_QUOTA_READOUT_TEXT_CAPACITY];
} passport_ui_shell_t;

#define PASSPORT_UI_SHELL_INITIALIZER {0}

bool passport_ui_shell_create(passport_ui_shell_t *shell,
                              const passport_ui_view_t *initial_view);
bool passport_ui_shell_update(passport_ui_shell_t *shell,
                              const passport_ui_view_t *view);
