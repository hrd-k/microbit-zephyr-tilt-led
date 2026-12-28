/* Copyright (c) 2026 はらけん工房 (HARAKENWORKS)
 * SPDX-License-Identifier: MIT
 */
#include <errno.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/display/mb_display.h>

#define POLL_MS 50           /* 500 → 50 に変えて反応を比べよう */
#define THRESHOLD 2000       /* 2.0 m/s² = 2000 mm/s² */
#define X_DIRECTION 1       /* 左右が逆なら -1 にする */
#define Y_DIRECTION 1       /* 上下が逆なら -1 にする */

/* 上下左右の9か所に点を表示する */
static const struct mb_image pictures[] = {
    MB_IMAGE({1,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,1,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,1}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {1,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,1,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,1}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {1,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,1,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,1}),
};
static const struct mb_image error_picture =
    MB_IMAGE({1,0,0,0,1}, {0,1,0,1,0}, {0,0,1,0,0},
             {0,1,0,1,0}, {1,0,0,0,1});

/* 加速度を左(0)・中央(1)・右(2)に分ける */
static int position(int64_t x)
{
    if (x < -THRESHOLD) {
        return 0;
    }
    if (x > THRESHOLD) {
        return 2;
    }
    return 1;
}

int main(void)
{
    const struct device *accel = DEVICE_DT_GET(DT_ALIAS(accel0));
    struct mb_display *display = mb_display_get();
    int previous = -1;

    if (!device_is_ready(accel)) {
        mb_display_image(display, MB_DISPLAY_MODE_SINGLE,
                         SYS_FOREVER_MS, &error_picture, 1);
        return 0;
    }

    while (1) {
        struct sensor_value ax, ay;
        int rc = sensor_sample_fetch_chan(accel, SENSOR_CHAN_ACCEL_XYZ);

        if (rc == 0) {
            rc = sensor_channel_get(accel, SENSOR_CHAN_ACCEL_X, &ax);
        }
        if (rc == 0) {
            rc = sensor_channel_get(accel, SENSOR_CHAN_ACCEL_Y, &ay);
        }

        if (rc == 0) {
            int64_t x = X_DIRECTION * sensor_value_to_milli(&ax);
            int64_t y = Y_DIRECTION * sensor_value_to_milli(&ay);
            int next = 3 * position(y) + position(x);

            /* 位置が変わった場合だけ表示を更新する */
            if (next != previous) {
                mb_display_image(display, MB_DISPLAY_MODE_SINGLE,
                                 SYS_FOREVER_MS, &pictures[next], 1);
                previous = next;
            }
        } else if (rc != -ENODATA) {
            /* 読み取りエラー：×を表示し、次の周期に再試行 */
            if (previous != -1) {
                previous = -1;
            }
            mb_display_image(display, MB_DISPLAY_MODE_SINGLE,
                             SYS_FOREVER_MS, &error_picture, 1);
        }
        /* 新しいデータがないときは、直前の表示を保つ */
        k_msleep(POLL_MS);
    }
}
