#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "passport_ui_model.h"

#define PASSPORT_UI_QUOTA_BAR_X 77
#define PASSPORT_UI_QUOTA_BAR_WIDTH 141
#define PASSPORT_UI_QUOTA_BAR_HEIGHT 8
#define PASSPORT_UI_SHORT_BAR_Y 255
#define PASSPORT_UI_WEEKLY_BAR_Y 276

typedef struct {
    bool valid_fill;
    uint16_t filled_pixels;
    uint8_t display_percent;
} passport_ui_quota_bar_t;

/* Uses only a valid, explicitly source-provided remaining percentage. */
passport_ui_quota_bar_t passport_ui_quota_bar_from_view(
    const passport_ui_quota_view_t *quota);
