#pragma once

#include "lvgl.h"
#include "passport_ui_model.h"

const lv_image_dsc_t *passport_ui_shell_background_for_lifecycle(
    passport_ui_lifecycle_t lifecycle);

uint32_t passport_ui_shell_background_flash_bytes(void);
