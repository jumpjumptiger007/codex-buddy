#include <assert.h>
#include <math.h>
#include <stddef.h>

#include "passport_ui_quota_bar.h"

static passport_ui_quota_bar_t bar_for(double percent)
{
    passport_ui_quota_view_t quota = {
        .available = true,
        .remaining_percent_present = true,
        .remaining_percent = percent,
    };
    return passport_ui_quota_bar_from_view(&quota);
}

int main(void)
{
    assert(PASSPORT_UI_QUOTA_BAR_X == 77);
    assert(PASSPORT_UI_SHORT_BAR_Y == 255);
    assert(PASSPORT_UI_WEEKLY_BAR_Y == 276);
    assert(PASSPORT_UI_QUOTA_BAR_WIDTH == 141);
    assert(PASSPORT_UI_QUOTA_BAR_HEIGHT == 8);

    passport_ui_quota_bar_t bar = bar_for(0.0);
    assert(bar.valid_fill && bar.filled_pixels == 0);
    bar = bar_for(1.0);
    assert(bar.valid_fill && bar.filled_pixels == 1);
    bar = bar_for(50.0);
    assert(bar.valid_fill && bar.filled_pixels == 71);
    bar = bar_for(99.0);
    assert(bar.valid_fill && bar.filled_pixels == 140);
    bar = bar_for(100.0);
    assert(bar.valid_fill && bar.filled_pixels == 141);
    bar = bar_for(12.4);
    assert(bar.valid_fill && bar.filled_pixels == 17);

    passport_ui_quota_view_t quota = {
        .available = true,
        .used_percent_present = true,
        .used_percent = 82.0,
    };
    assert(!passport_ui_quota_bar_from_view(&quota).valid_fill);
    quota.remaining_percent_present = true;
    quota.remaining_percent = 18.0;
    assert(passport_ui_quota_bar_from_view(&quota).filled_pixels == 25);

    quota.available = false;
    assert(!passport_ui_quota_bar_from_view(&quota).valid_fill);
    quota.available = true;
    quota.remaining_percent_present = false;
    assert(!passport_ui_quota_bar_from_view(&quota).valid_fill);

    quota.remaining_percent_present = true;
    const double invalid[] = {NAN, INFINITY, -INFINITY, -0.01, 100.01};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        quota.remaining_percent = invalid[i];
        assert(!passport_ui_quota_bar_from_view(&quota).valid_fill);
    }
    return 0;
}
