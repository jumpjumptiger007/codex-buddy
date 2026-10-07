#include "passport_ui_quota_bar.h"

#include <math.h>

passport_ui_quota_bar_t passport_ui_quota_bar_from_view(
    const passport_ui_quota_view_t *quota)
{
    passport_ui_quota_bar_t bar = {0};
    if (!quota || !quota->available || !quota->remaining_percent_present ||
        !isfinite(quota->remaining_percent) || quota->remaining_percent < 0.0 ||
        quota->remaining_percent > 100.0) {
        return bar;
    }

    bar.valid_fill = true;
    bar.filled_pixels = (uint16_t)(
        (quota->remaining_percent * PASSPORT_UI_QUOTA_BAR_WIDTH + 50.0) / 100.0);
    bar.display_percent = (uint8_t)(quota->remaining_percent + 0.5);
    return bar;
}
