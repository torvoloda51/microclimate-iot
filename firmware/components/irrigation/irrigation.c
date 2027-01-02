#include "irrigation.h"
#include <string.h>

#define SEC 1000u
#define MIN 60000u
#define HOUR_S 3600u
#define DAY_S 86400u
#define TICK_MARGIN 250u           // закрыть до конца списанной минуты, шаг не реже 100 мс
#define CHARGE_AHEAD (2u * SEC)    // следующую минуту списывать за 2 с до конца текущей
#define WATER_MASK 0x1Fu           // K1…K4, K0
// Питание датчиков, ADR-015
#define SENS_BLANK 500u            // первые 0,5 с после P14 признак P17 не годен
#define SENS_TRIP (2u * SEC)       // отказ дольше — питание снять
#define SENS_CLEAR (1u * SEC)      // столько P17 = 1 подряд, чтобы отказ считать прошедшим
#define SENS_RETRY (60u * SEC)
#define SENS_PROBE (1u * SEC)
#define RAIN_STUCK (72u * 60u * MIN)

_Static_assert(sizeof(irr_persist_t) == 52, "в записи состояния появились пустые байты");

// ---------------------------------------------------------------- служебное

static void ev(irr_t *s, uint8_t code, uint8_t arg)
{
    s->ev[s->ev_w] = (irr_event_t){ code, arg, s->in.clock_ok ? s->in.clock : 0 };
    s->ev_w = (s->ev_w + 1) % IRR_EVQ;
    if (s->ev_w == s->ev_r) s->ev_r = (s->ev_r + 1) % IRR_EVQ;   // теряется самое старое
}

bool irr_event_pop(irr_t *s, irr_event_t *e)
{
    if (s->ev_r == s->ev_w) return false;
    *e = s->ev[s->ev_r];
    s->ev_r = (s->ev_r + 1) % IRR_EVQ;
    return true;
}

static uint32_t since(const irr_t *s, uint32_t t) { return s->now - t; }

// Запись с проверкой. Не удалась — состояние в ОЗУ возвращается к прежнему.
static bool commit(irr_t *s, const irr_persist_t *n)
{
    if (s->save && s->save(s->ctx, n)) { s->p = *n; return true; }
    ev(s, IRR_EV_STORE_FAIL, 0);
    return false;
}

// Для признаков аварии: действуют в ОЗУ, даже если память отказала.
static void commit_alarm(irr_t *s)
{
    if (!s->save || !s->save(s->ctx, &s->p)) ev(s, IRR_EV_STORE_FAIL, 1);
}

static void alarm_set(irr_t *s, uint8_t a) { if (!(s->p.alarms & a)) { s->p.alarms |= a; commit_alarm(s); } }

bool irr_valve_locked(const irr_t *s, uint8_t v)
{
    return v < IRR_VALVES && ((s->p.locked & IRR_BIT(v)) || s->p.fails[v] >= 2);
}

static bool is_open(const irr_t *s, uint8_t v) { return s->out.valves & IRR_BIT(v); }
static bool barrel(const irr_t *s) { return s->cfg.source == IRR_SRC_BARREL; }

// ---------------------------------------------------------------- настройки

void irr_config_default(irr_config_t *c)
{
    memset(c, 0, sizeof *c);
    c->power = IRR_PWR_UNSET;            // выбрать при вводе в эксплуатацию, ADR-006
    c->source = IRR_SRC_BARREL;
    c->mode = IRR_MODE_OFF;
    for (int i = 0; i < IRR_ZONES; i++) c->zone[i] = (irr_zone_cfg_t){ true, true, 30, 30, 45 };
    c->flow_wait_s = 60; c->flow_lost_s = 10; c->flow_after_s = 60; c->flow_min = 10; c->flow_check = true;
    c->pump_contact = false; c->rain_sensor = false; c->rain_pause_h = 24;
    c->frost_c = 3.0f; c->t1_fail_min = 30; c->t1_warm_min = 10; c->t1_fail = IRR_T1_BLOCK; c->cabinet_min_c = 6.0f;
    c->soil_fail = IRR_SOIL_WAIT; c->soil_after_wait = IRR_SOIL_HALF; c->soil_wait_h = 24; c->soil_fail_min = 30;
    c->leak_sensor = IRR_LEAKS_NONE; c->leak = IRR_LEAK_CLOSE; c->leak_resume_min = 60;
    c->refill_evening = true; c->refill_minute = 20 * 60; c->refill_on_l1 = true; c->refill_limit_min = 60;
    c->empty = IRR_EMPTY_REFILL; c->empty_hold_min = 240; c->l1_confirm_s = 10;
    c->manual_min = 30; c->valve_gap_s = 10; c->sensor_warm_s = 30; c->batt_limit_min = 60;
    c->restart_missed_h = 2;
}

bool irr_config_valid(const irr_config_t *c)
{
    for (int i = 0; i < IRR_ZONES; i++) {
        const irr_zone_cfg_t *z = &c->zone[i];
        if (z->on && (z->minutes < 1 || z->minutes > 120)) return false;
        if (z->on && z->soil_on && (z->high > 100 || z->low >= z->high)) return false;
    }
    for (int i = 0; i < IRR_SCHED; i++) if (c->sched[i].on && c->sched[i].minute >= 1440) return false;
    if (c->leak == IRR_LEAK_WARN && !c->leak_confirmed) return false;     // отдельное подтверждение
    if (c->empty_hold_min > 24 * 60 || c->batt_limit_min > 240 || c->refill_minute >= 1440) return false;
    if (c->refill_limit_min < 1 || c->refill_limit_min > 1000) return false;
    if (c->valve_gap_s < 10) return false;                               // метка крана живёт 10 с, ADR-014
    if (c->soil_after_wait != IRR_SOIL_SCHEDULE && c->soil_after_wait != IRR_SOIL_HALF) return false;
    // Пределы — FUNC-005, «Правила, которых не хватало прошивке», п. 4.
    if (c->soil_wait_h < 1 || c->soil_wait_h > 168 || c->leak_resume_min < 10 || c->leak_resume_min > 1440) return false;
    if (c->restart_missed_h < 1 || c->restart_missed_h > 12) return false;
    return c->manual_min >= 1 && c->flow_lost_s >= 1 && c->flow_lost_s <= 60 && c->flow_min >= 1;
}

// ---------------------------------------------------------------- краны и списание времени

static uint32_t day_now(const irr_t *s) { return s->in.clock / DAY_S; }

static void day_roll(const irr_t *s, irr_persist_t *n)
{
    // Новые сутки только вперёд: перевод часов назад лимита не даёт.
    if (s->in.clock_ok && day_now(s) > n->day) { n->day = day_now(s); n->day_s = 0; }
}

static uint32_t batt_left(const irr_t *s)
{
    irr_persist_t n = s->p;
    day_roll(s, &n);
    const uint32_t lim = s->cfg.batt_limit_min * 60u, used = n.day_s > n.outage_s ? n.day_s : n.outage_s;
    return used >= lim ? 0 : lim - used;
}

static uint32_t refill_left(const irr_t *s)
{
    const uint32_t lim = s->cfg.refill_limit_min * 60u;
    return s->p.refill_s >= lim ? 0 : lim - s->p.refill_s;
}

static uint32_t charge(const irr_t *s, irr_persist_t *n, bool batt)
{
    const uint32_t left = batt ? batt_left(s) : refill_left(s), c = left < 60 ? left : 60;
    if (batt) { day_roll(s, n); n->outage_s += c; n->day_s += c; } else n->refill_s += c;
    return c;
}

// Открыть кран: метка и списанная минута одной записью, затем сам кран.
static bool valve_open(irr_t *s, uint8_t v)
{
    if (!s->power_ok || s->p.marker != IRR_NONE || irr_valve_locked(s, v)) return false;
    irr_persist_t n = s->p;
    uint32_t c = 0;
    const bool batt = s->outage && v != IRR_KF && !s->q_batt.on;
    n.marker = v;
    if (v == IRR_KF || batt) {
        c = charge(s, &n, batt);
        if (!c) return false;
    }
    if (!commit(s, &n)) return false;
    if (v == IRR_KF) s->q_refill = (irr_quota_t){ true, false, s->now + c * SEC };
    if (batt) s->q_batt = (irr_quota_t){ true, false, s->now + c * SEC };
    s->out.valves |= IRR_BIT(v);
    s->open_ms[v] = s->now;
    return true;
}

static uint32_t refund(irr_t *s, irr_quota_t *q)
{
    const int32_t rest = (int32_t)(q->until_ms - s->now);
    q->on = false;
    return rest > 0 ? (uint32_t)rest / SEC : 0;
}

// Неудача крана v: питание пропало в первые 10 с после открытия. ADR-014 п. 3.
static void valve_failed(irr_t *s, irr_persist_t *n, uint8_t v)
{
    const uint8_t prev = n->fail_last;
    if (prev < IRR_VALVES && prev != v) {       // разные краны подряд: виновато питание, а не кран
        n->fails[v] = 0;
        if (n->fails[prev] < 2) n->fails[prev] = 0;    // уже заблокированный ждёт решения владельца
        n->fail_last = IRR_NONE;
        if (!(n->alarms & IRR_AL_WEAK_24V)) { n->alarms |= IRR_AL_WEAK_24V; ev(s, IRR_EV_WEAK_24V, 0); }
        return;
    }
    if (n->fails[v] < 255) n->fails[v]++;
    n->fail_last = v;
    if (n->fails[v] >= 2) ev(s, IRR_EV_VALVE_LOCKED, v);
}

// Закрыть краны. power_lost: питание ушло в первые 10 с после открытия — это неудача крана.
static void valves_close(irr_t *s, uint8_t mask, bool power_lost)
{
    mask &= s->out.valves;
    if (!mask) return;
    s->out.valves &= ~mask;
    irr_persist_t n = s->p;
    if (n.marker != IRR_NONE && (mask & IRR_BIT(n.marker))) {
        if (power_lost) valve_failed(s, &n, n.marker);
        n.marker = IRR_NONE;
    }
    if ((mask & IRR_BIT(IRR_KF)) && s->q_refill.on) {
        const uint32_t r = refund(s, &s->q_refill);
        n.refill_s = n.refill_s > r ? n.refill_s - r : 0;
    }
    if (s->q_batt.on && !(s->out.valves & WATER_MASK)) {
        const uint32_t r = refund(s, &s->q_batt);
        n.outage_s = n.outage_s > r ? n.outage_s - r : 0;
        n.day_s = n.day_s > r ? n.day_s - r : 0;
    }
    if (memcmp(&n, &s->p, sizeof n)) {
        if (!commit(s, &n)) s->p = n;      // краны уже закрыты, продолжаем с верным состоянием в ОЗУ
    }
    if (!(s->out.valves & WATER_MASK)) { s->closed_ms = s->now; s->flow_told = false; }
}

// Метка снимается через 10 с нормальной работы.
static void marker_step(irr_t *s)
{
    const uint8_t v = s->p.marker;
    if (v == IRR_NONE || !is_open(s, v) || since(s, s->open_ms[v]) < 10 * SEC || since(s, s->clear_ms) < SEC) return;
    irr_persist_t n = s->p;
    n.marker = n.fail_last = IRR_NONE;
    n.fails[v] = 0;
    s->clear_ms = s->now;                  // при отказе памяти повтор раз в секунду
    commit(s, &n);
}

// true — время вышло, кран закрыть.
static bool quota_step(irr_t *s, irr_quota_t *q, bool batt)
{
    if (!q->on) return false;
    const int32_t rest = (int32_t)(q->until_ms - s->now);
    if (rest <= (int32_t)CHARGE_AHEAD && !q->last) {
        irr_persist_t n = s->p;
        const uint32_t c = charge(s, &n, batt);
        if (c && commit(s, &n)) q->until_ms += c * SEC;
        else q->last = true;               // предел или отказ записи: доработать списанное
    }
    return (int32_t)(q->until_ms - s->now) <= (int32_t)TICK_MARGIN;
}

// ---------------------------------------------------------------- проток F1

static void flow_restart(irr_t *s)
{
    for (int i = 0; i < 11; i++) s->fl_cnt[i] = s->in.flow;
    s->fl_i = 0;
    s->fl_ms = s->flow_ms = s->now;
    s->flowing = s->flow_ok = s->cl_run = false;
}

// «Вода идёт» — не меньше flow_min импульсов за последнее окно (от 1,0 до 1,1 flow_lost_s).
static void flow_step(irr_t *s)
{
    const uint32_t part = s->cfg.flow_lost_s * SEC / 10;
    for (int k = 0; k < 11 && since(s, s->fl_ms) >= part; k++) {
        s->fl_i = (s->fl_i + 1) % 11;
        s->fl_cnt[s->fl_i] = s->in.flow;
        s->fl_ms += part;
    }
    s->flowing = s->in.flow - s->fl_cnt[(s->fl_i + 1) % 11] >= s->cfg.flow_min;
}

// Вода при закрытых кранах: порог превышен в двух окнах подряд.
static bool flow_closed(irr_t *s)
{
    if ((s->out.valves & WATER_MASK) || s->flow_told || !s->cfg.flow_check ||
        since(s, s->closed_ms) < s->cfg.flow_after_s * SEC) { s->cl_run = false; return false; }
    if (!s->cl_run) { s->cl_run = true; s->cl_hits = 0; }
    else if (since(s, s->cl_ms) < s->cfg.flow_lost_s * SEC) return false;
    else s->cl_hits = s->in.flow - s->cl_cnt >= s->cfg.flow_min ? s->cl_hits + 1 : 0;
    s->cl_cnt = s->in.flow;
    s->cl_ms = s->now;
    return s->cl_hits >= 2;
}

// ---------------------------------------------------------------- цикл полива

static void cycle_end(irr_t *s, bool power_lost)
{
    if (s->cy == IRR_CY_IDLE) return;
    valves_close(s, WATER_MASK, power_lost);
    const uint8_t left = s->manual ? 0 : s->zones;
    if (left) { ev(s, IRR_EV_UNWATERED, left); s->unwatered = left; }
    if (s->p.cycle_zones || s->p.cycle_cur != IRR_NONE) {
        irr_persist_t n = s->p;
        n.cycle_zones = 0; n.cycle_cur = IRR_NONE;
        if (!commit(s, &n)) s->p = n;
    }
    s->cy = IRR_CY_IDLE;
    s->zones = 0;
    s->resume_left = s->manual = false;
}

static void refill_end(irr_t *s, bool power_lost)
{
    valves_close(s, IRR_BIT(IRR_KF), power_lost);
    s->refill = s->refill_manual = false;
}

static void all_stop(irr_t *s, bool power_lost)
{
    // Сначала выключить всё одной записью, потом разбирать последствия.
    valves_close(s, 0x3F, power_lost);
    cycle_end(s, power_lost);
    if (s->refill) s->refill_evening = false;              // прерванный долив не продолжается
    refill_end(s, power_lost);
    s->refill_for_cycle = s->sched_wait = false;
}

static bool warm_season(const irr_t *s)
{
    return s->cfg.t1_fail == IRR_T1_WARM_SEASON && s->in.clock_ok && s->in.clock < s->cfg.warm_season_end &&
           s->in.cabinet_c >= s->cfg.cabinet_min_c;
}

enum { GO = 0, WAIT = 0xFF };

// Запреты автополива: GO, WAIT (отложить) или код сообщения.
// Без свежей T1 полив разрешает только настройка отказа T1, в том числе при «поливать по времени» (ADR-015).
static uint8_t auto_gate(const irr_t *s, bool first)
{
    if (s->p.alarms & (IRR_AL_LEAK | IRR_AL_FLOW_CLOSED | IRR_AL_WEAK_24V)) return IRR_EV_SKIP_ALARM;
    if (irr_valve_locked(s, IRR_K0)) return IRR_EV_SKIP_ALARM;
    if (!barrel(s) && s->pump_fault && !s->cfg.pump_warn_only) return IRR_EV_SKIP_ALARM;
    if (s->sens_fault && !s->cfg.nosens_by_time) return IRR_EV_SKIP_ALARM;
    if (s->rain_now || (s->cfg.rain_sensor && s->in.clock < s->p.rain_until)) return IRR_EV_SKIP_RAIN;
    if (first && barrel(s) && !s->in.l1) return IRR_EV_SKIP_EMPTY;
    if (s->outage && !batt_left(s)) return IRR_EV_BATT_LIMIT;
    if (s->t1_have) { if (s->t1_c < s->cfg.frost_c) return IRR_EV_SKIP_FROST; }
    else if (s->sens_fault || s->t1_failed) { if (!warm_season(s)) return IRR_EV_SKIP_T1; }
    else return WAIT;                      // прогрев или отказ ещё не признан: свежей температуры нет
    return GO;
}

// Сколько минут поливать зону, 0 — пропустить.
static uint32_t zone_time(irr_t *s, uint8_t z)
{
    const irr_zone_cfg_t *c = &s->cfg.zone[z];
    const uint32_t full = c->minutes * MIN;
    if (!c->soil_on || s->sens_fault) return full;
    uint32_t v = s->soil[z];
    if (!s->soil_have[z]) {
        irr_soil_t m = s->cfg.soil_fail;
        if (m == IRR_SOIL_DELAYED) {
            const uint32_t w = s->cfg.soil_wait_h * 60u * MIN + s->cfg.soil_fail_min * MIN;
            m = s->soil_wait[z] >= w ? s->cfg.soil_after_wait : IRR_SOIL_WAIT;
        }
        if (m == IRR_SOIL_SCHEDULE) return full;
        if (m == IRR_SOIL_HALF) return full / 2;
        uint32_t sum = 0, n = 0;
        if (m == IRR_SOIL_NEIGHBOURS)
            for (int i = 0; i < IRR_ZONES; i++)
                if (s->cfg.zone[i].on && s->cfg.zone[i].soil_on && s->soil_have[i]) { sum += s->soil[i]; n++; }
        if (!n) return 0;                  // ждать решения; предупреждение уже отправлено
        v = sum / n;
    }
    if (v >= c->low) { ev(s, IRR_EV_ZONE_SKIP_WET, z + 1); return 0; }
    return full;
}

static void zone_done(irr_t *s)
{
    s->zones &= ~IRR_BIT(s->zone);
    irr_persist_t n = s->p;
    n.cycle_zones = s->manual ? 0 : s->zones;
    n.cycle_cur = IRR_NONE;
    if (memcmp(&n, &s->p, sizeof n) && !commit(s, &n)) s->p = n;
}

static void zone_next(irr_t *s)
{
    while (s->zones) {
        for (s->zone = 0; !(s->zones & IRR_BIT(s->zone)); s->zone++) {}
        if (s->manual) { s->left_ms = s->manual_ms; }
        else {
            const uint8_t g = auto_gate(s, false);
            if (g == WAIT) { s->cy = IRR_CY_WAIT; return; }
            if (g) { ev(s, g, 0); cycle_end(s, false); return; }
            if (irr_valve_locked(s, s->zone)) { ev(s, IRR_EV_VALVE_LOCKED, s->zone); zone_done(s); continue; }
            if (!(s->left_ms = zone_time(s, s->zone))) { zone_done(s); continue; }
        }
        if (s->outage) {
            // Остаток лимита делится между оставшимися зонами поровну, ADR-010 и FUNC-005.
            const uint32_t share = batt_left(s) * SEC / (uint32_t)__builtin_popcount(s->zones);
            if (!share) { ev(s, IRR_EV_BATT_LIMIT, 0); cycle_end(s, false); return; }
            const uint32_t gap = s->cfg.valve_gap_s * SEC, net = share > gap ? share - gap : 0;   // пауза до K0 тоже списывается
            if (s->left_ms > net) s->left_ms = net;
        }
        s->cy = IRR_CY_OPEN_ZONE;
        return;
    }
    if (!s->manual) ev(s, IRR_EV_CYCLE_DONE, 0);
    cycle_end(s, false);
}

static void cycle_start(irr_t *s, uint8_t zones, bool manual, uint32_t ms)
{
    s->zones = zones;
    s->manual = manual;
    s->manual_ms = ms;
    s->noflow = 0;
    s->resume_left = false;
    s->unwatered = 0;
    if (!manual) {
        ev(s, IRR_EV_CYCLE_START, zones);
        irr_persist_t n = s->p;
        n.cycle_zones = zones;
        commit(s, &n);
    }
    s->cy = IRR_CY_BETWEEN;
    zone_next(s);
}

static void zone_close(irr_t *s, bool next)
{
    valves_close(s, IRR_BIT(IRR_K0), false);   // K0 первым, кран зоны — следующим шагом
    s->cy = next ? IRR_CY_BETWEEN : IRR_CY_BARREL;
    s->cy_ms = s->now;
}

static bool flow_checked(const irr_t *s)
{
    return s->cfg.flow_check && !s->sens_fault && s->in.inputs_valid;
}

static void cycle_step(irr_t *s)
{
    const irr_zone_cfg_t *z = &s->cfg.zone[s->zone & 3];
    // Минуты от АКБ. Сеть могла пропасть, когда зона уже открыта.
    if (s->outage && (s->out.valves & WATER_MASK) && !s->q_batt.on) {
        irr_persist_t n = s->p;
        const uint32_t c = charge(s, &n, true);
        if (!c || !commit(s, &n)) { ev(s, IRR_EV_BATT_LIMIT, 0); cycle_end(s, false); return; }
        s->q_batt = (irr_quota_t){ true, false, s->now + c * SEC };
        const uint32_t share = (batt_left(s) + c) * SEC / (uint32_t)__builtin_popcount(s->zones);
        if (s->cy != IRR_CY_WATER && s->left_ms > share) s->left_ms = share;
        else if (s->cy == IRR_CY_WATER && since(s, s->cy_ms) + share < s->left_ms) s->left_ms = since(s, s->cy_ms) + share;
    }
    if (s->q_batt.on && quota_step(s, &s->q_batt, true)) {
        ev(s, IRR_EV_BATT_LIMIT, 0);
        cycle_end(s, false);
        return;
    }
    switch (s->cy) {
    case IRR_CY_IDLE: break;
    case IRR_CY_OPEN_ZONE:
        if (s->p.marker != IRR_NONE) break;
        {
            irr_persist_t keep = s->p;
            if (!s->manual) s->p.cycle_cur = s->zone;      // уходит в память той же записью, что и метка
            if (!valve_open(s, s->zone)) { s->p = keep; cycle_end(s, false); break; }
        }
        s->cy = IRR_CY_GAP;
        break;
    case IRR_CY_GAP:
        if (since(s, s->open_ms[s->zone]) >= s->cfg.valve_gap_s * SEC && s->p.marker == IRR_NONE) s->cy = IRR_CY_OPEN_K0;
        break;
    case IRR_CY_WAIT: zone_next(s); break;
    case IRR_CY_OPEN_K0:
        if (s->p.marker != IRR_NONE) break;
        if (!valve_open(s, IRR_K0)) { cycle_end(s, false); break; }
        s->cy = IRR_CY_WATER;
        s->cy_ms = s->now;
        flow_restart(s);
        break;
    case IRR_CY_WATER: {
        const uint32_t t = since(s, s->cy_ms);
        if (s->flowing) { s->flow_ok = true; s->noflow = 0; }
        if (flow_checked(s) && !s->flowing && (s->flow_ok || since(s, s->flow_ms) >= s->cfg.flow_wait_s * SEC)) {
            ev(s, IRR_EV_NO_FLOW, s->zone + 1);
            if (s->manual) { cycle_end(s, false); break; }
            if (++s->noflow >= 2) { ev(s, IRR_EV_CYCLE_STOPPED, 0); cycle_end(s, false); break; }
            zone_close(s, true);
            break;
        }
        if (barrel(s) && s->in.inputs_valid && s->l1_dry) {
            ev(s, IRR_EV_BARREL_EMPTY, 0);
            if (s->manual || s->outage || s->cfg.empty == IRR_EMPTY_STOP) { cycle_end(s, false); break; }
            s->left_ms = t < s->left_ms ? s->left_ms - t : 0;
            s->resume_left = true;
            s->refill_for_cycle = true;
            zone_close(s, false);
            break;
        }
        const bool wet = !s->manual && z->soil_on && s->soil_have[s->zone] && s->soil[s->zone] >= z->high;
        if (t >= s->left_ms || wet) zone_close(s, true);
        break;
    }
    case IRR_CY_BETWEEN:
        valves_close(s, IRR_BIT(s->zone), false);
        zone_done(s);
        zone_next(s);
        break;
    case IRR_CY_BARREL:
        valves_close(s, IRR_BIT(s->zone), false);
        if (!s->refill_for_cycle) {                        // долив закончен, см. refill_step()
            if (!s->in.l3) { s->cy = IRR_CY_HOLD; s->cy_ms = s->now; }   // L3 разомкнут — бочка полная
            else cycle_end(s, false);
        }
        break;
    case IRR_CY_HOLD:
        if (s->cfg.empty == IRR_EMPTY_REFILL_HOLD && since(s, s->cy_ms) < s->cfg.empty_hold_min * MIN) break;
        if (s->outage && !batt_left(s)) { ev(s, IRR_EV_BATT_LIMIT, 0); cycle_end(s, false); break; }
        {
            const uint8_t g = auto_gate(s, true);          // за выдержку мог пойти дождь или снег
            if (g == WAIT) break;
            if (g) { ev(s, g, 0); cycle_end(s, false); break; }
        }
        s->cy = s->left_ms ? IRR_CY_OPEN_ZONE : IRR_CY_BETWEEN;
        break;
    }
}

// ---------------------------------------------------------------- долив

static bool refill_allowed(const irr_t *s, bool manual)
{
    if (!barrel(s) || !s->in.inputs_valid || !s->power_ok || irr_valve_locked(s, IRR_KF)) return false;
    if (!s->in.l3) return false;                            // уже полная
    if (s->pump_fault && !s->cfg.pump_warn_only) return false;
    if (s->p.alarms & (IRR_AL_FLOAT | IRR_AL_REFILL_LIMIT)) return false;
    if (s->outage && !s->cfg.batt_refill && !manual) return false;
    if (manual) return true;
    return !s->overflow && s->cfg.mode == IRR_MODE_AUTO && s->in.clock_ok &&
           !(s->p.alarms & (IRR_AL_LEAK | IRR_AL_WEAK_24V));
}

static void refill_step(irr_t *s)
{
    if (s->refill) {
        const bool full = s->in.inputs_valid && !s->in.l3;
        bool stop = full || !refill_allowed(s, s->refill_manual);
        if (s->refill_manual && since(s, s->refill_ms) >= s->cfg.manual_min * MIN) stop = true;
        if (is_open(s, IRR_KF) && quota_step(s, &s->q_refill, false)) {
            stop = true;
            if (!refill_left(s) && !full) { ev(s, IRR_EV_REFILL_LIMIT, 0); alarm_set(s, IRR_AL_REFILL_LIMIT); }
        }
        if (stop) {
            refill_end(s, false);
            if (full && s->p.refill_s) { irr_persist_t n = s->p; n.refill_s = 0; if (!commit(s, &n)) s->p = n; }
            s->refill_for_cycle = s->refill_evening = false;
        } else if (!is_open(s, IRR_KF) && s->p.marker == IRR_NONE && !valve_open(s, IRR_KF)) {
            refill_end(s, false);                          // память или блокировка: сообщение уже есть
            s->refill_for_cycle = s->refill_evening = false;
        }
        return;
    }
    const bool may_now = s->cy == IRR_CY_IDLE || s->cy == IRR_CY_BARREL || s->cy == IRR_CY_HOLD ||
                         s->cfg.refill_with_watering;
    const bool want = s->refill_for_cycle || s->refill_evening || (s->cfg.refill_on_l1 && s->l1_dry) ||
                      (s->cfg.refill_on_l2 && s->l2_low);
    if (!want) return;
    if (!refill_left(s) && !(s->p.alarms & IRR_AL_REFILL_LIMIT)) {   // предел исчерпан до перезапуска
        ev(s, IRR_EV_REFILL_LIMIT, 0);
        alarm_set(s, IRR_AL_REFILL_LIMIT);
    }
    if (!refill_allowed(s, false)) { s->refill_for_cycle = s->refill_evening = false; return; }
    if (!may_now || (s->out.valves & WATER_MASK && !s->cfg.refill_with_watering)) return;
    s->refill = true;
    s->refill_manual = false;
    s->refill_ms = s->now;
}

// ---------------------------------------------------------------- расписание

// Ближайший пункт не позже clock (dir < 0) или позже clock (dir > 0); 0 — нет.
static uint32_t sched_find(const irr_config_t *c, uint32_t clock, int dir)
{
    uint32_t best = 0;
    const uint32_t day = clock / DAY_S;
    for (int i = 0; i < IRR_SCHED; i++) {
        if (!c->sched[i].on) continue;
        for (int d = 0; d <= 7; d++) {
            const uint32_t dd = dir < 0 ? day - (uint32_t)d : day + (uint32_t)d;
            if (!(c->sched[i].days & (1u << ((dd + 3) % 7)))) continue;    // 01.01.1970 — четверг
            const uint32_t t = dd * DAY_S + c->sched[i].minute * 60u;
            if (dir < 0 ? t > clock : t <= clock) continue;
            if (!best || (dir < 0 ? t > best : t < best)) best = t;
            break;
        }
    }
    return best;
}

static uint8_t zones_on(const irr_t *s)
{
    uint8_t m = 0;
    for (int i = 0; i < IRR_ZONES; i++) if (s->cfg.zone[i].on) m |= IRR_BIT(i);
    return m;
}

static void sched_step(irr_t *s)
{
    if (!s->in.clock_ok) {
        if (!s->clock_told && s->cfg.mode == IRR_MODE_AUTO) { ev(s, IRR_EV_CLOCK, 0); s->clock_told = true; }
        return;
    }
    s->clock_told = false;
    const uint32_t clock = s->in.clock;
    // Первый запуск или часы переведены назад больше чем на сутки: прошлое не навёрстывать.
    if (!s->p.sched_done || s->p.sched_done > clock + DAY_S || !s->p.refill_done || s->p.refill_done > clock + DAY_S) {
        s->p.sched_done = s->p.refill_done = clock;
        commit_alarm(s);
    }

    // Вечерний долив.
    uint32_t t = clock / DAY_S * DAY_S + s->cfg.refill_minute * 60u;
    if (t > clock) t -= DAY_S;
    if (s->cfg.refill_evening && t > s->p.refill_done) {
        irr_persist_t n = s->p;
        n.refill_done = t;
        const bool fresh = clock - t <= 60;
        if (!commit(s, &n)) s->p = n;
        if (fresh && barrel(s) && s->cfg.mode == IRR_MODE_AUTO) s->refill_evening = true;
    }

    const uint32_t due = sched_find(&s->cfg, clock, -1);
    bool run = false;
    if (due && due > s->p.sched_done) {
        const uint32_t late = clock - due;
        // Выдержка после долива: подошло следующее расписание — остаток отбросить.
        if (s->cy == IRR_CY_HOLD || s->cy == IRR_CY_BARREL) { refill_end(s, false); s->refill_for_cycle = false; cycle_end(s, false); }
        run = s->sched_wait || late <= 60 || (s->cfg.restart_missed && late <= s->cfg.restart_missed_h * HOUR_S);
        if (!run || s->cfg.mode != IRR_MODE_AUTO) {
            irr_persist_t n = s->p;
            n.sched_done = due;
            if (!commit(s, &n)) s->p = n;
            if (s->cfg.mode == IRR_MODE_AUTO) { ev(s, IRR_EV_MISSED, zones_on(s)); s->unwatered = zones_on(s); }
            return;
        }
    } else if (!s->rerun) { s->sched_wait = false; return; }
    if (s->cfg.mode != IRR_MODE_AUTO || !s->power_ok || !s->in.inputs_valid) return;
    if (!run && s->cfg.leak == IRR_LEAK_RESUME && (s->p.alarms & IRR_AL_LEAK)) return;   // ждём, пока высохнет
    if (s->cy != IRR_CY_IDLE || s->refill) { if (run) s->sched_wait = true; return; }

    const uint8_t g = auto_gate(s, true);
    if (g == WAIT) { if (run) s->sched_wait = true; return; }   // прогрев T1: пропущенным не считается
    const uint8_t zones = run ? zones_on(s) : s->rerun;
    s->rerun = 0;
    s->sched_wait = false;
    if (run) { s->p.sched_done = due; commit_alarm(s); }
    if (g) { ev(s, g, 0); s->unwatered = zones; return; }
    if (zones) cycle_start(s, zones, false, 0);
}

// ---------------------------------------------------------------- питание, ADR-006

static void batt_low_set(irr_t *s)
{
    s->power_ok = s->ret_run = false;
    all_stop(s, false);
    if (!s->p.batt_low) { s->p.batt_low = 1; commit_alarm(s); ev(s, IRR_EV_BATT_LOW, 0); }
}

static void power_step(irr_t *s)
{
    const irr_in_t *in = &s->in;
    if (s->cfg.power == IRR_PWR_BATT && in->inputs_valid) {
        if (in->mains_closed) {
            s->on_batt = s->loss_run = false;
            if (!s->mains_run) { s->mains_run = true; s->mains_ms = s->now; }
            if ((s->outage || s->p.batt_low || s->p.outage_s) && since(s, s->mains_ms) >= 2 * MIN) {
                irr_persist_t n = s->p;
                n.batt_low = 0; n.outage_s = 0;
                s->q_batt.on = false;
                s->outage = false;
                if (!commit(s, &n)) s->p = n;
                ev(s, IRR_EV_MAINS_BACK, 0);
            }
        } else {
            s->mains_run = false;
            s->on_batt = true;
            if (!s->loss_run) { s->loss_run = true; s->loss_ms = s->now; }
            if (!s->outage && since(s, s->loss_ms) >= MIN) { s->outage = true; ev(s, IRR_EV_MAINS_LOST, 0); }
        }
    } else if (s->cfg.power == IRR_PWR_BATT) {
        s->mains_run = false;                               // две минуты сети — подряд и по годным входам
    } else {
        s->on_batt = s->outage = s->loss_run = s->mains_run = false;
    }

    s->out.link_off = in->adc_ok && in->ch4 < IRR_CH4_OK_CLOSE;
    if (in->adc_ok && in->ch4 < IRR_CH4_OK_CLOSE) {
        if (s->power_ok) {
            s->power_ok = false;
            ev(s, IRR_EV_LOW_24V, 0);
            all_stop(s, true);
            if (s->on_batt) batt_low_set(s);
            else {
                // Три отключения за час. Время хранится, поэтому сброс счёт не обнуляет.
                bool weak = s->trip_n >= 2 && since(s, s->trip_ms[1]) < HOUR_S * SEC;
                s->trip_ms[2] = s->trip_ms[1]; s->trip_ms[1] = s->trip_ms[0]; s->trip_ms[0] = s->now;
                if (s->trip_n < 3) s->trip_n++;
                if (in->clock_ok) {
                    if (s->p.trips[1] && in->clock - s->p.trips[1] < HOUR_S) weak = true;
                    s->p.trips[2] = s->p.trips[1]; s->p.trips[1] = s->p.trips[0]; s->p.trips[0] = in->clock;
                }
                if (weak && !(s->p.alarms & IRR_AL_WEAK_24V)) { s->p.alarms |= IRR_AL_WEAK_24V; ev(s, IRR_EV_WEAK_24V, 0); }
                commit_alarm(s);
            }
        }
        s->ret_run = false;
    }
    // 22,1 В: только при достоверном «сети нет», 10 с подряд; 22,1 В и выше или негодная выборка — заново.
    if (s->on_batt && in->inputs_valid && in->adc_ok && in->ch4 < IRR_CH4_OK_BATT) {
        if (!s->batt_run) { s->batt_run = true; s->batt_ms = s->now; }
        else if (since(s, s->batt_ms) >= 10 * SEC) batt_low_set(s);
    } else s->batt_run = false;

    if (s->power_ok && !in->io_ready) {                     // железо само сняло «24 В в норме»
        s->power_ok = s->ret_run = false;
        ev(s, IRR_EV_IO_LOST, 0);
        all_stop(s, true);
    }
    if (!s->power_ok) {
        const bool good = in->adc_ok && in->ch4 >= IRR_CH4_OK_RETURN && in->io_ready && !s->p.batt_low;
        if (!good) s->ret_run = false;
        else if (!s->ret_run) { s->ret_run = true; s->ret_ms = s->now; }
        else if (since(s, s->ret_ms) >= 10 * SEC) s->power_ok = true;
    }
}

// ---------------------------------------------------------------- датчики

static void sens_warm(irr_t *s) { s->sens_warm_ms = s->t1_warm_ms = s->now; }

// Замыкание питания датчиков, ADR-015. Ограничитель 24 В при замыкании работает с паузами, и P17 может мигать,
// поэтому отказ прекращается только после секунды P17 = 1 подряд.
static void sens_power_step(irr_t *s)
{
    const bool on = s->out.sens_power;
    if (on && !s->sens_on) { s->sens_ms = s->now; sens_warm(s); s->t1_quiet = 0; s->sens_bad = false; }
    s->sens_on = on;
    const bool low = on && since(s, s->sens_ms) >= SENS_BLANK && !s->in.sens_ok;
    if (s->sens_mute && since(s, s->sens_told_ms) >= HOUR_S * SEC) s->sens_mute = false;

    if (!s->sens_fault) {
        if (low) {
            if (!s->sens_bad) { s->sens_bad = true; s->sens_bad_ms = s->now; }
            s->sens_low_ms = s->now;
            if (since(s, s->sens_bad_ms) >= SENS_TRIP) {
                s->sens_fault = s->sens_hold = true;
                s->sens_off_ms = s->now;
                if (!s->cfg.nosens_by_time) cycle_end(s, false);
            }
        } else if (s->sens_bad && since(s, s->sens_low_ms) >= SENS_CLEAR) { s->sens_bad = false; sens_warm(s); }
    } else if (s->sens_hold) {
        if (since(s, s->sens_off_ms) >= SENS_RETRY) s->sens_hold = false;      // P14 включится в конце шага
    } else if (low) {                                                         // проба не прошла
        s->sens_hold = true;
        s->sens_off_ms = s->now;
    } else if (on && since(s, s->sens_ms) >= SENS_PROBE) {                     // питание вернулось
        s->sens_fault = s->sens_bad = false;
        sens_warm(s);
        if (s->sens_told) { s->sens_told = false; ev(s, IRR_EV_SENS_BACK, 0); }
    }
    if (s->sens_hold) s->out.sens_power = s->sens_on = false;
    // Не чаще раза в час; отказ, начавшийся в «тихий» час, сообщается в его конце.
    if (s->sens_fault && !s->sens_told && !s->sens_mute) {
        ev(s, IRR_EV_SENS_POWER, 0);
        s->sens_told = s->sens_mute = true;
        s->sens_told_ms = s->now;
    }
}

static void sensors_step(irr_t *s)
{
    const irr_in_t *in = &s->in;
    sens_power_step(s);
    const bool alive = s->sens_on && !s->sens_bad && !s->sens_fault;

    // T1, FUNC-005 «Уличный датчик температуры не отвечает» и «Прогрев T1».
    const uint32_t lim = s->cfg.t1_fail_min * MIN;
    if (s->t1_have && (s->t1_age += s->dt) > lim) s->t1_have = false;
    if (alive) {
        s->t1_quiet += s->dt;
        if (in->t1_new && in->t1_c >= -40.0f && in->t1_c <= 60.0f) {
            if (s->t1_quiet > MIN) s->t1_warm_ms = s->now;  // молчал дольше минуты: прогрев заново
            s->t1_quiet = 0;
            if (since(s, s->t1_warm_ms) >= s->cfg.t1_warm_min * MIN) {
                s->t1_c = in->t1_c; s->t1_have = true; s->t1_age = s->t1_wait = 0;
                if (s->t1_failed) { s->t1_failed = false; ev(s, IRR_EV_T1_BACK, 0); }
            }
        }
        const bool warming = since(s, s->t1_warm_ms) < s->cfg.t1_warm_min * MIN &&
                             (s->t1_quiet <= MIN || since(s, s->sens_warm_ms) < s->cfg.t1_warm_min * MIN);
        if (!warming && !s->t1_failed && (s->t1_wait += s->dt) > lim) { s->t1_failed = true; ev(s, IRR_EV_T1_FAIL, 0); }
        if (since(s, s->t1_warm_ms) > 1000u * MIN) s->t1_warm_ms = s->now - 1000u * MIN;   // без переполнения
    }

    // Почва, порт 1.
    uint8_t cfg = 0, failed = 0, fresh = 0;
    for (int i = 0; i < IRR_ZONES; i++) {
        if (!s->cfg.zone[i].on || !s->cfg.zone[i].soil_on) continue;
        cfg |= IRR_BIT(i);
        if (alive) {
            if (in->soil_new & IRR_BIT(i)) {
                s->soil[i] = in->soil[i]; s->soil_have[i] = true; s->soil_failed[i] = false; s->soil_wait[i] = 0;
            } else if (s->soil_wait[i] < 0xF0000000u) s->soil_wait[i] += s->dt;
            if (!s->soil_failed[i] && s->soil_wait[i] >= s->cfg.soil_fail_min * MIN) {
                s->soil_failed[i] = true; s->soil_have[i] = false; fresh |= IRR_BIT(i);
            }
        }
        if (s->soil_failed[i]) failed |= IRR_BIT(i);
    }
    const bool port1 = cfg && failed == cfg && (cfg & (cfg - 1));
    if (port1 && !s->port1_failed) ev(s, IRR_EV_PORT1_FAIL, 0);   // одна авария, а не четыре
    else if (!port1) for (int i = 0; i < IRR_ZONES; i++) if (fresh & IRR_BIT(i)) ev(s, IRR_EV_SOIL_FAIL, i + 1);
    s->port1_failed = port1;
}

static bool held(irr_t *s, bool on, bool *run, uint32_t *t0, uint32_t ms)
{
    if (!on) { *run = false; return false; }
    if (!*run) { *run = true; *t0 = s->now; }
    return since(s, *t0) >= ms;
}

static void inputs_step(irr_t *s)
{
    const irr_in_t *in = &s->in;
    if (!in->inputs_valid) {
        s->leak_now = s->pump_fault = s->overflow = s->rain_now = s->l1_dry = s->l2_low = s->l1_run = s->l2_run = false;
        flow_restart(s);
        if (!s->invalid_told && (s->was_valid || since(s, s->boot_ms) > 15 * SEC)) {
            ev(s, in->adc_ok ? IRR_EV_INPUTS_INVALID : IRR_EV_ADC_LOST, 0);
            s->invalid_told = true;
        }
        if (!(s->cfg.invalid_allow_manual && s->manual && s->cy != IRR_CY_IDLE)) cycle_end(s, false);
        refill_end(s, false);
        return;
    }
    if (s->invalid_told) ev(s, IRR_EV_INPUTS_BACK, 0);
    s->invalid_told = false;
    s->was_valid = true;

    // Без питания F1 молчит, а первые 0,5 с после включения даёт лишние импульсы: наблюдение начать заново.
    if (!s->sens_on || s->sens_fault || since(s, s->sens_ms) < SENS_BLANK) flow_restart(s);
    else flow_step(s);
    if (flow_closed(s)) {
        s->flow_told = true;
        ev(s, IRR_EV_FLOW_CLOSED, 0);
        if (!s->cfg.flow_closed_warn_only) { cycle_end(s, false); alarm_set(s, IRR_AL_FLOW_CLOSED); }
    }

    const bool barrel_ = barrel(s);
    s->l1_dry = held(s, barrel_ && !in->l1, &s->l1_run, &s->l1_ms, s->cfg.l1_confirm_s * SEC);
    s->l2_low = held(s, barrel_ && !in->l2, &s->l2_run, &s->l2_ms, s->cfg.l1_confirm_s * SEC);

    const bool of = barrel_ && !in->l4;
    if (of && !s->overflow) { ev(s, IRR_EV_OVERFLOW, 0); refill_end(s, false); s->refill_for_cycle = s->refill_evening = false; }
    s->overflow = of;
    if (barrel_ && !in->l3 && s->l1_dry && !(s->p.alarms & IRR_AL_FLOAT)) {
        ev(s, IRR_EV_FLOAT_FAULT, 0);
        refill_end(s, false);
        alarm_set(s, IRR_AL_FLOAT);
    }

    const bool pf = s->cfg.pump_contact && !in->pump_closed;
    if (pf && !s->pump_fault) {
        ev(s, IRR_EV_PUMP, 0);
        if (!s->cfg.pump_warn_only) { refill_end(s, false); if (!barrel_) cycle_end(s, false); }
    }
    s->pump_fault = pf;

    const bool rain = s->cfg.rain_sensor && in->rain_closed != s->cfg.rain_when_open;
    if (rain != s->rain_now && in->clock_ok) { s->p.rain_until = in->clock + s->cfg.rain_pause_h * HOUR_S; commit_alarm(s); }
    s->rain_now = rain;
    if (!rain) { s->rain_ms = 0; s->rain_told = false; }
    else if (!s->rain_told && (s->rain_ms += s->dt) >= RAIN_STUCK) { s->rain_told = true; ev(s, IRR_EV_RAIN_STUCK, 0); }

    // Протечка. Датчик с реле без питания сам показывает протечку, поэтому ждём 30 с.
    const bool relay_ready = s->sens_on && !s->sens_bad && !s->sens_fault && since(s, s->sens_warm_ms) >= s->cfg.sensor_warm_s * SEC;
    const bool look = s->cfg.leak_sensor == IRR_LEAKS_FLOAT || (s->cfg.leak_sensor == IRR_LEAKS_RELAY && relay_ready);
    const bool leak = look && !in->leak_closed;
    if (leak && !s->leak_now) {
        ev(s, IRR_EV_LEAK, 0);
        if (s->cfg.leak != IRR_LEAK_WARN) {
            const uint8_t left = s->cy != IRR_CY_IDLE && !s->manual ? s->zones : 0;
            all_stop(s, false);
            alarm_set(s, IRR_AL_LEAK);
            s->rerun = s->cfg.leak == IRR_LEAK_RESUME ? left : 0;
        }
    }
    s->leak_now = leak;
    if (s->cfg.leak == IRR_LEAK_RESUME && (s->p.alarms & IRR_AL_LEAK) &&
        held(s, look && !leak, &s->leak_wait, &s->leak_ms, s->cfg.leak_resume_min * MIN)) {
        s->p.alarms &= ~IRR_AL_LEAK;
        commit_alarm(s);
    }
}

static void overload_step(irr_t *s)
{
    uint8_t bad = s->in.do_fault & s->out.valves;
    if (s->in.efuse_fault && s->power_ok && s->out.valves) {
        ev(s, IRR_EV_INPUT_FAULT, 0);
        bad |= s->p.marker != IRR_NONE ? IRR_BIT(s->p.marker) : 0;
        if (!bad) { all_stop(s, false); return; }
    }
    if (!bad) return;
    for (uint8_t v = 0; v < IRR_VALVES; v++) if (bad & IRR_BIT(v)) ev(s, IRR_EV_OVERLOAD, v);
    s->p.locked |= bad;
    const bool zone_only = !(bad & (IRR_BIT(IRR_K0) | IRR_BIT(IRR_KF))) && s->cy != IRR_CY_IDLE && !s->manual && !s->in.efuse_fault;
    if (bad & IRR_BIT(IRR_KF)) { refill_end(s, false); s->refill_for_cycle = s->refill_evening = false; }
    if (zone_only) { valves_close(s, WATER_MASK, false); s->cy = IRR_CY_BETWEEN; }
    else if (bad & WATER_MASK) cycle_end(s, false);
    commit_alarm(s);
}

// ---------------------------------------------------------------- шаг

void irr_init(irr_t *s, const irr_config_t *c, const irr_persist_t *loaded, irr_save_fn save, void *ctx)
{
    memset(s, 0, sizeof *s);
    s->cfg = *c;
    s->save = save;
    s->ctx = ctx;
    if (loaded && loaded->version == IRR_PERSIST_VERSION) s->p = *loaded;
    else { s->p.version = IRR_PERSIST_VERSION; s->p.marker = s->p.cycle_cur = s->p.fail_last = IRR_NONE; }

    if (s->p.marker < IRR_VALVES) valve_failed(s, &s->p, s->p.marker);   // питание пропало при открытии крана
    if (s->p.cycle_zones) {                                 // прерванный полив не продолжается
        s->unwatered = s->p.cycle_zones;
        ev(s, IRR_EV_UNWATERED, s->unwatered);
        if (c->restart_finish) s->rerun = s->p.cycle_cur < IRR_ZONES ? s->unwatered & ~IRR_BIT(s->p.cycle_cur) : s->unwatered;
    }
    s->p.marker = s->p.cycle_cur = IRR_NONE;
    s->p.cycle_zones = 0;
    commit_alarm(s);
}

const irr_out_t *irr_step(irr_t *s, const irr_in_t *in)
{
    s->dt = s->started ? in->ms - s->now : 0;
    s->now = in->ms;
    s->in = *in;
    if (!s->started) {
        s->started = true;
        flow_restart(s);
        s->boot_ms = s->now;
        s->clear_ms = s->now - MIN;
        s->closed_ms = s->now;
        for (int i = 0; i < IRR_VALVES; i++) s->open_ms[i] = s->now;
    }
    if (s->cfg.power == IRR_PWR_UNSET) {                    // автоматика заблокирована до выбора профиля
        if (!s->profile_told) { ev(s, IRR_EV_PROFILE_UNSET, 0); s->profile_told = true; }
        s->out = (irr_out_t){ .link_off = in->adc_ok && in->ch4 < IRR_CH4_OK_CLOSE };
        return &s->out;
    }
    overload_step(s);                                       // до проверки 24 В: явная перегрузка важнее просадки
    power_step(s);
    sensors_step(s);                                        // до входов: датчик протечки с реле без питания показывает воду
    inputs_step(s);
    if (!s->power_ok) all_stop(s, false);
    marker_step(s);
    if (s->power_ok) {
        cycle_step(s);
        refill_step(s);
    }
    sched_step(s);

    // От АКБ датчики включать заранее: прогрев T1 и 1 минута запаса.
    const bool busy = s->cy != IRR_CY_IDLE || s->refill || s->sched_wait || s->rerun;
    bool sens = true;
    if (s->p.batt_low) sens = false;
    else if (s->outage && !busy) {
        const uint32_t nx = in->clock_ok && s->cfg.mode == IRR_MODE_AUTO ? sched_find(&s->cfg, in->clock, 1) : 0;
        sens = nx && batt_left(s) && nx - in->clock <= (s->cfg.t1_warm_min + 1u) * 60u;
    }
    s->out.sens_power = sens && !s->sens_hold;
    s->out.low_power = s->p.batt_low || (s->outage && !sens);
    s->out.out_en_req = s->power_ok && s->out.valves;
    return &s->out;
}

// ---------------------------------------------------------------- команды

static bool deny(irr_t *s, uint8_t why) { ev(s, IRR_EV_DENIED, why); return false; }

bool irr_cmd_zone(irr_t *s, uint8_t zone, uint16_t minutes)
{
    if (!s->started || zone >= IRR_ZONES || s->cfg.power == IRR_PWR_UNSET || !s->power_ok) return deny(s, IRR_EV_LOW_24V);
    if (!s->in.inputs_valid && !s->cfg.invalid_allow_manual) return deny(s, IRR_EV_INPUTS_INVALID);
    if (irr_valve_locked(s, zone) || irr_valve_locked(s, IRR_K0)) return deny(s, IRR_EV_VALVE_LOCKED);
    if (barrel(s) && s->in.inputs_valid && !s->in.l1) return deny(s, IRR_EV_SKIP_EMPTY);
    if (!barrel(s) && s->pump_fault && !s->cfg.pump_warn_only) return deny(s, IRR_EV_PUMP);
    if (s->outage && !batt_left(s)) return deny(s, IRR_EV_BATT_LIMIT);
    if (!minutes) minutes = s->cfg.manual_min;
    if (minutes > 120) minutes = 120;
    cycle_end(s, false);                                    // ручной важнее автоматического
    if (s->refill && !s->cfg.refill_with_watering) refill_end(s, false);
    s->refill_for_cycle = false;
    cycle_start(s, IRR_BIT(zone), true, minutes * MIN);
    return true;
}

bool irr_cmd_finish(irr_t *s)
{
    if (!s->unwatered || s->cy != IRR_CY_IDLE || s->cfg.mode != IRR_MODE_AUTO) return deny(s, IRR_EV_UNWATERED);
    s->rerun = s->unwatered;
    return true;
}

bool irr_cmd_refill(irr_t *s)
{
    if (!s->started || s->refill || !refill_allowed(s, true)) return deny(s, IRR_EV_OVERFLOW);
    if ((s->out.valves & WATER_MASK) && !s->cfg.refill_with_watering) return deny(s, IRR_EV_CYCLE_START);
    s->refill = s->refill_manual = true;
    s->refill_ms = s->now;
    return true;
}

void irr_cmd_stop(irr_t *s) { all_stop(s, false); s->rerun = 0; }

void irr_cmd_ack(irr_t *s, uint8_t a)
{
    irr_persist_t n = s->p;
    n.alarms &= ~a;
    if (a & s->p.alarms & IRR_AL_REFILL_LIMIT) n.refill_s = 0;   // новый предел только после настоящей аварии
    if (a & IRR_AL_WEAK_24V) { memset(n.trips, 0, sizeof n.trips); s->trip_n = 0; n.fail_last = IRR_NONE; }
    if (s->leak_now) n.alarms |= s->p.alarms & IRR_AL_LEAK;   // пока мокро, снять нельзя: действует ручной режим
    if (a & IRR_AL_FLOW_CLOSED) { s->flow_told = false; s->closed_ms = s->now; }
    commit(s, &n);
}

void irr_cmd_unlock(irr_t *s, uint8_t v)
{
    if (v >= IRR_VALVES) return;
    irr_persist_t n = s->p;
    n.locked &= ~IRR_BIT(v);
    n.fails[v] = 0;
    if (n.fail_last == v) n.fail_last = IRR_NONE;
    commit(s, &n);
}

bool irr_set_config(irr_t *s, const irr_config_t *c)
{
    if (!irr_config_valid(c)) return false;
    if (c->power != s->cfg.power || c->source != s->cfg.source) all_stop(s, false);
    s->cfg = *c;
    if (c->mode == IRR_MODE_OFF && !s->manual) cycle_end(s, false);
    return true;
}

const char *irr_event_text(uint8_t code)
{
    static const char *const t[IRR_EV_COUNT] = {
        [IRR_EV_PROFILE_UNSET] = "Не выбран профиль питания, автоматика заблокирована",
        [IRR_EV_VALVE_LOCKED] = "Кран заблокирован: питание дважды подряд пропало при его открытии",
        [IRR_EV_OVERLOAD] = "Перегрузка выхода, кран ждёт подтверждения",
        [IRR_EV_UNWATERED] = "Полив прерван, зоны не политы",
        [IRR_EV_LEAK] = "Протечка",
        [IRR_EV_OVERFLOW] = "Перелив бочки",
        [IRR_EV_NO_FLOW] = "Нет протока, зона закрыта",
        [IRR_EV_CYCLE_STOPPED] = "Два отказа протока подряд, цикл остановлен",
        [IRR_EV_FLOW_CLOSED] = "Проток при закрытых кранах",
        [IRR_EV_PUMP] = "Авария насоса",
        [IRR_EV_REFILL_LIMIT] = "Долив дольше предела",
        [IRR_EV_FLOAT_FAULT] = "Отказ поплавка: бочка одновременно полная и пустая",
        [IRR_EV_T1_FAIL] = "Датчик T1 не отвечает, порт 2",
        [IRR_EV_T1_BACK] = "Датчик T1 снова отвечает",
        [IRR_EV_SOIL_FAIL] = "Датчик почвы не отвечает",
        [IRR_EV_PORT1_FAIL] = "Порт 1 не отвечает",
        [IRR_EV_SENS_POWER] = "Нет питания датчиков",
        [IRR_EV_INPUTS_INVALID] = "Нет питания входов",
        [IRR_EV_ADC_LOST] = "Нет связи с АЦП",
        [IRR_EV_INPUTS_BACK] = "Входы снова достоверны",
        [IRR_EV_LOW_24V] = "24 В мало, краны закрыты",
        [IRR_EV_WEAK_24V] = "Слабое питание 24 В, автоматика ждёт решения",
        [IRR_EV_MAINS_LOST] = "Пропала сеть 230 В",
        [IRR_EV_MAINS_BACK] = "Сеть 230 В вернулась",
        [IRR_EV_BATT_LOW] = "АКБ разряжена, краны закрыты до возврата сети",
        [IRR_EV_BATT_LIMIT] = "Лимит полива от АКБ исчерпан",
        [IRR_EV_STORE_FAIL] = "Не удалось записать состояние",
        [IRR_EV_INPUT_FAULT] = "Сработала защита ввода 24 В",
        [IRR_EV_IO_LOST] = "Расширитель выходов не отвечает, краны закрыты",
        [IRR_EV_SKIP_T1] = "Полив пропущен: нет свежей температуры",
        [IRR_EV_MISSED] = "Полив по расписанию пропущен",
        [IRR_EV_SKIP_FROST] = "Полив пропущен: мороз",
        [IRR_EV_SKIP_RAIN] = "Полив пропущен: дождь",
        [IRR_EV_SKIP_EMPTY] = "Полив пропущен: бочка пустая",
        [IRR_EV_SKIP_ALARM] = "Полив пропущен: есть авария",
        [IRR_EV_BARREL_EMPTY] = "Бочка опустела во время полива",
        [IRR_EV_CLOCK] = "Неверное время, автоматика ждёт",
        [IRR_EV_CYCLE_START] = "Полив начат",
        [IRR_EV_CYCLE_DONE] = "Полив закончен",
        [IRR_EV_ZONE_SKIP_WET] = "Зона пропущена: влажность достаточная",
        [IRR_EV_DENIED] = "Команда отклонена",
        [IRR_EV_SENS_BACK] = "Питание датчиков вернулось",
        [IRR_EV_RAIN_STUCK] = "«Дождь» дольше 72 часов: проверьте датчик дождя",
    };
    return code < IRR_EV_COUNT && t[code] ? t[code] : "";
}
