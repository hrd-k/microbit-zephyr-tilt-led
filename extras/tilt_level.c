/* Copyright (c) 2026 はらけん工房 (HARAKENWORKS)
 * SPDX-License-Identifier: MIT
 */
#include <errno.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/display/mb_display.h>

/* prj.conf: CONFIG_LIS2DH_ODR_6=y (200Hz) */
#define POLL_MS 5
#define INNER 600            /* 0.6 m/s² */
#define OUTER 1800           /* 1.8 m/s² */
#define HYSTERESIS 120       /* 境界でのちらつきを抑える */
#define FILTER_DIV 4         /* 新しい値に少しずつ近づける */
#define X_DIRECTION 1
#define Y_DIRECTION -1

/* 5×5の全25か所に光る点を用意 */
static const struct mb_image pictures[] = {
    MB_IMAGE({1,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,1,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,1,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,1,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,1}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {1,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,1,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,1,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,1,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,1}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {1,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,1,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,1,0,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,1,0}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,1}, {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {1,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,1,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,1,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,1,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,1}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {1,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,1,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,1,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,1,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,1}),
};
static const struct mb_image error_picture =
    MB_IMAGE({1,0,0,0,1}, {0,1,0,1,0}, {0,0,1,0,0},
             {0,1,0,1,0}, {1,0,0,0,1});

/* 5段階に変換。境界を戻る側と進む側に少しずらす。 */
static int position(int64_t value, int last)
{
    static const int edges[] = {-OUTER, -INNER, INNER, OUTER};

    while (last < 4 && value > edges[last] + HYSTERESIS) {
        last++;
    }
    while (last > 0 && value < edges[last - 1] - HYSTERESIS) {
        last--;
    }
    return last;
}

int main(void)
{
    const struct device *accel = DEVICE_DT_GET(DT_ALIAS(accel0));
    struct mb_display *display = mb_display_get();
    int col = 2, row = 2, previous = -1;
    int64_t fx = 0, fy = 0;
    int have_sample = 0;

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

            if (!have_sample) {
                fx = x;
                fy = y;
                have_sample = 1;
            } else {
                /* 短い揺れをならし、急な位置変化を抑える */
                fx += (x - fx) / FILTER_DIV;
                fy += (y - fy) / FILTER_DIV;
            }

            col = position(fx, col);
            row = position(fy, row);
            int next = 5 * row + col;
            if (next != previous) {
                mb_display_image(display, MB_DISPLAY_MODE_SINGLE,
                                 SYS_FOREVER_MS, &pictures[next], 1);
                previous = next;
            }
        } else if (rc != -ENODATA) {
            previous = -1;
            have_sample = 0;
            col = row = 2;
            mb_display_image(display, MB_DISPLAY_MODE_SINGLE,
                             SYS_FOREVER_MS, &error_picture, 1);
        }
        k_msleep(POLL_MS);
    }
}
