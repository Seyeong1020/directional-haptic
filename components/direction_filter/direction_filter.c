#include "direction_filter.h"
#include <string.h>

vib_event_t df_event_for(direction_t dir)
{
    switch (dir) {
    case DIR_LEFT:   return VIB_LEFT;
    case DIR_RIGHT:  return VIB_RIGHT;
    case DIR_CENTER: return VIB_BOTH;
    default:         return VIB_NONE;
    }
}

void df_init(df_t *f, const df_config_t *cfg)
{
    memset(f, 0, sizeof(*f));
    f->cfg = *cfg;
    if (f->cfg.window_ms == 0 || f->cfg.min_votes == 0) f->cfg.min_votes = 1;
    f->confirmed = DIR_UNKNOWN;
}

/* 윈도우 밖의 오래된 샘플 제거 */
static void purge(df_t *f, uint32_t now)
{
    while (f->count > 0) {
        const df_sample_t *s = &f->buf[f->head];
        if ((uint32_t)(now - s->ts) > f->cfg.window_ms) {
            f->head = (f->head + 1) % DF_MAX_SAMPLES;
            f->count--;
        } else {
            break;
        }
    }
}

/* 짧은 침묵은 무시하고, 충분히 길 때만 이전 방향을 초기화 */
static void check_silence(df_t *f, uint32_t now)
{
    if (f->confirmed != DIR_UNKNOWN && f->has_valid &&
        (uint32_t)(now - f->last_valid_ts) > f->cfg.silence_reset_ms) {
        f->confirmed = DIR_UNKNOWN;
    }
}

static void push(df_t *f, uint32_t ts, direction_t d)
{
    if (f->count == DF_MAX_SAMPLES) {
        f->head = (f->head + 1) % DF_MAX_SAMPLES;
        f->count--;
    }
    uint8_t idx = (f->head + f->count) % DF_MAX_SAMPLES;
    f->buf[idx].ts = ts;
    f->buf[idx].dir = d;
    f->count++;
}

/* 윈도우 내 다수결. 과반(>50%)이 아니거나 표가 부족하면 UNKNOWN */
static direction_t vote(const df_t *f)
{
    uint8_t c[4] = {0};
    uint8_t valid = 0;
    for (uint8_t i = 0; i < f->count; i++) {
        direction_t d = f->buf[(f->head + i) % DF_MAX_SAMPLES].dir;
        if (d != DIR_UNKNOWN) { c[d]++; valid++; }
    }
    direction_t best = DIR_UNKNOWN;
    uint8_t best_c = 0;
    for (int d = DIR_LEFT; d <= DIR_RIGHT; d++) {
        if (c[d] > best_c) { best_c = c[d]; best = (direction_t)d; }
    }
    if (valid < f->cfg.min_votes || (uint16_t)best_c * 2 <= valid) return DIR_UNKNOWN;
    return best;
}

void df_update(df_t *f, const direction_result_t *r, df_output_t *out)
{
    uint32_t now = r->timestamp_ms;

    purge(f, now);
    check_silence(f, now);

    direction_t d = (r->confidence < f->cfg.min_confidence) ? DIR_UNKNOWN : r->direction;
    push(f, now, d);
    if (d != DIR_UNKNOWN) { f->has_valid = true; f->last_valid_ts = now; }

    vib_event_t ev = VIB_NONE;
    direction_t winner = vote(f);
    if (winner != DIR_UNKNOWN && winner != f->confirmed) {
        f->confirmed = winner;              /* 방향 전환(또는 첫 방향) 확정 */
        ev = df_event_for(winner);
    }

    out->raw = r->direction;
    out->stable = f->confirmed;
    out->event = ev;
}

void df_tick(df_t *f, uint32_t now_ms)
{
    purge(f, now_ms);
    check_silence(f, now_ms);
}
