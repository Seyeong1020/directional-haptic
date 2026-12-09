/* PC 단위 테스트:  gcc -I../../components/common/include -I../../components/direction_filter \
 *                    test_direction_filter.c ../../components/direction_filter/direction_filter.c -o t && ./t */
#include <assert.h>
#include <stdio.h>
#include "direction_filter.h"

static df_t f;
static uint32_t t;

static vib_event_t feed(direction_t d, float conf)
{
    direction_result_t r = {t, d, conf};
    df_output_t o;
    df_update(&f, &r, &o);
    t += 100;
    return o.event;
}

static int count_events(const direction_t *seq, int n, df_config_t cfg)
{
    df_init(&f, &cfg);
    t = 1000;
    int ev = 0;
    for (int i = 0; i < n; i++) ev += feed(seq[i], 0.8f) != VIB_NONE;
    return ev;
}

int main(void)
{
    df_config_t cfg = {.window_ms = 500, .min_votes = 2, .min_confidence = 0.3f, .silence_reset_ms = 3000};

    /* 1) 같은 방향 유지 -> 진동 1회 (첫 표에서는 확정 안 함) */
    df_init(&f, &cfg); t = 1000;
    assert(feed(DIR_LEFT, 0.8f) == VIB_NONE);
    assert(feed(DIR_LEFT, 0.8f) == VIB_LEFT);
    for (int i = 0; i < 20; i++) assert(feed(DIR_LEFT, 0.8f) == VIB_NONE);

    /* 2) 순간 오판(RIGHT 1개) 무시 */
    assert(feed(DIR_RIGHT, 0.8f) == VIB_NONE);
    for (int i = 0; i < 10; i++) assert(feed(DIR_LEFT, 0.8f) == VIB_NONE);

    /* 3) 실제 전환 LEFT -> RIGHT: 결국 RIGHT 1회, 이후 없음 */
    int right_events = 0;
    for (int i = 0; i < 10; i++) right_events += feed(DIR_RIGHT, 0.8f) == VIB_RIGHT;
    assert(right_events == 1);

    /* 4) RIGHT -> CENTER = 양쪽 */
    int both = 0;
    for (int i = 0; i < 10; i++) both += feed(DIR_CENTER, 0.8f) == VIB_BOTH;
    assert(both == 1);

    /* 5) 짧은 침묵(UNKNOWN 1초) 후 같은 방향 -> 진동 없음 */
    for (int i = 0; i < 10; i++) assert(feed(DIR_UNKNOWN, 0.1f) == VIB_NONE);
    for (int i = 0; i < 10; i++) assert(feed(DIR_CENTER, 0.8f) == VIB_NONE);

    /* 6) 긴 침묵(>3s) 후 같은 방향 -> 다시 진동 */
    for (int i = 0; i < 40; i++) assert(feed(DIR_UNKNOWN, 0.1f) == VIB_NONE);
    int again = 0;
    for (int i = 0; i < 5; i++) again += feed(DIR_CENTER, 0.8f) == VIB_BOTH;
    assert(again == 1);

    /* 7) 낮은 confidence는 UNKNOWN 취급 */
    df_init(&f, &cfg); t = 1000;
    for (int i = 0; i < 10; i++) assert(feed(DIR_LEFT, 0.1f) == VIB_NONE);

    /* 8) window 0 (필터 없음): 오판 하나도 그대로 진동 */
    df_config_t off = cfg; off.window_ms = 0;
    direction_t seq[] = {DIR_LEFT, DIR_LEFT, DIR_RIGHT, DIR_LEFT, DIR_LEFT};
    assert(count_events(seq, 5, off) == 3);        /* L, R, L */
    assert(count_events(seq, 5, cfg) == 1);        /* 필터 적용: L 한 번 */

    puts("all direction_filter tests passed");
    return 0;
}
