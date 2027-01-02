// Логика полива, B-05. Номера в скобках — критерии приёмки FUNC-005.
#include "plant.h"

static plant_t P;
#define ZONES_OFF(a) do { for (int i_ = 0; i_ < 4; i_++) P.cfg.zone[i_].on = ((a) >> i_) & 1; } while (0)
static void start(uint32_t clock) { plant_init(&P, clock); plant_sched(&P, 6, 0); }
static void boot(void) { plant_boot(&P); }
static void t_(const char *n) { printf("· %s\n", n); }

static void t01_schedule(void)
{
    t_("(1) сутки по расписанию: зоны строго по одной, K0 через 10 с, лишних включений нет");
    start(AT(5, 0)); P.cfg.zone[1].minutes = 20; P.level = 1; P.cfg.refill_on_l1 = false; P.drain_per_s = 1.0 / 40000; boot();
    run_until(&P, AT(29, 0));
    for (int i = 0; i < 4; i++) CHECK(P.opens[i] == 1);
    CHECK(P.opens[IRR_K0] == 4 && P.opens[IRR_KF] == 0);
    CHECK(P.overlap == 0 && P.early_k0 == 0);
    CHECK(abs((int)P.open_ms[0] - 1810000) < 2000 && abs((int)P.open_ms[1] - 1210000) < 2000);
    CHECK(P.ev[IRR_EV_CYCLE_DONE] == 1 && P.ev[IRR_EV_FLOW_CLOSED] == 0);
    printf("    записей в память за сутки: %d\n", P.writes);
    CHECK(P.writes < 300);                       // оценка износа в ADR-014
}

static void t02_soil(void)
{
    t_("(2) влажность: зона пропущена, верхний порог закрывает раньше");
    start(AT(5, 0)); P.soil[0] = 30; P.soil[2] = 44; P.wet_per_min = 2.5; boot();
    run_until(&P, AT(9, 0));
    CHECK(P.opens[0] == 0 && P.opens[2] == 0 && P.opens[1] == 1);
    CHECK(P.open_ms[1] > 9 * 60000u && P.open_ms[1] < 12 * 60000u);      // 20 → 45 % за 10 мин
    CHECK(P.ev[IRR_EV_ZONE_SKIP_WET] == 2);
}

static void t03_alarms(void)
{
    t_("(3) аварии: рекомендуемая реакция и выбранные варианты");
    // протечка
    start(AT(5, 0)); P.cfg.leak_sensor = IRR_LEAKS_FLOAT; boot(); CHECK(wait_open(&P, IRR_K0, 7200)); run_s(&P, 60);
    P.in.leak_closed = false; plant_step(&P, 100); CHECK(P.s.out.valves == 0 && P.ev[IRR_EV_LEAK] == 1);
    CHECK(irr_cmd_zone(&P.s, 1, 5)); CHECK(wait_open(&P, IRR_K0, 30)); run_s(&P, 400); CHECK(P.s.out.valves == 0);   // дальше только вручную
    P.in.leak_closed = true; run_until(&P, AT(31, 0)); CHECK(P.ev[IRR_EV_SKIP_ALARM] == 1 && P.s.out.valves == 0);
    irr_cmd_ack(&P.s, IRR_AL_LEAK); clear_log(&P); run_until(&P, AT(55, 0)); CHECK(P.opens[0] == 1);
    // протечка: предупредить и продолжать — только с подтверждением
    irr_config_t c = P.cfg; c.leak = IRR_LEAK_WARN; CHECK(!irr_config_valid(&c)); c.leak_confirmed = true; CHECK(irr_config_valid(&c));
    start(AT(5, 0)); P.cfg.leak_sensor = IRR_LEAKS_FLOAT; P.cfg.leak = IRR_LEAK_WARN; P.cfg.leak_confirmed = true; boot(); wait_open(&P, IRR_K0, 7200);
    P.in.leak_closed = false; run_s(&P, 5); CHECK(P.s.out.valves && P.ev[IRR_EV_LEAK] == 1);
    // протечка: продолжить через N минут, если сухо
    start(AT(5, 0)); P.cfg.leak_sensor = IRR_LEAKS_FLOAT; P.cfg.leak = IRR_LEAK_RESUME; P.cfg.leak_resume_min = 20; boot(); wait_open(&P, IRR_K0, 7200);
    P.in.leak_closed = false; run_s(&P, 1800); CHECK(P.s.out.valves == 0); P.in.leak_closed = true; run_s(&P, 1190); CHECK(P.s.out.valves == 0);
    CHECK(wait_open(&P, IRR_K1, 30));
    // перелив
    start(AT(5, 0)); P.cfg.sched[0].on = false; P.level = 0.3; boot(); run_s(&P, 15); CHECK(irr_cmd_refill(&P.s)); CHECK(wait_open(&P, IRR_KF, 2));
    P.auto_floats = false; P.in.l4 = false; plant_step(&P, 100); CHECK(!(P.s.out.valves & IRR_BIT(IRR_KF)) && P.ev[IRR_EV_OVERFLOW] == 1);
    P.in.l1 = false; run_s(&P, 60); CHECK(P.s.out.valves == 0);                       // сам долив не начинается
    CHECK(irr_cmd_refill(&P.s)); CHECK(wait_open(&P, IRR_KF, 2)); run_s(&P, 1801); CHECK(P.s.out.valves == 0);   // вручную с таймером 30 мин
    // нет протока: следующая зона; два отказа подряд — остановка
    start(AT(5, 0)); P.flow_block[0] = true; boot(); run_until(&P, AT(9, 0));
    CHECK(P.ev[IRR_EV_NO_FLOW] == 1 && P.open_ms[0] < 72000 && P.opens[3] == 1 && P.ev[IRR_EV_CYCLE_STOPPED] == 0);
    start(AT(5, 0)); P.flow_block[0] = P.flow_block[1] = true; boot(); run_until(&P, AT(9, 0));
    CHECK(P.ev[IRR_EV_CYCLE_STOPPED] == 1 && P.opens[2] == 0 && P.ev_arg[IRR_EV_UNWATERED] == 0x0E);
    start(AT(5, 0)); P.flow_all_block = true; P.cfg.flow_check = false; boot(); run_until(&P, AT(9, 0)); CHECK(P.ev[IRR_EV_NO_FLOW] == 0 && P.opens[3] == 1);
    // проток пропал
    start(AT(5, 0)); boot(); wait_open(&P, IRR_K0, 7200); run_s(&P, 300); P.flow_all_block = true; run_s(&P, 9); CHECK(P.s.out.valves & 1); run_s(&P, 2); CHECK(!(P.s.out.valves & 1));
    // проток при закрытых кранах
    start(AT(5, 0)); boot(); run_s(&P, 30); P.leaky = true; run_s(&P, 90); CHECK(P.ev[IRR_EV_FLOW_CLOSED] == 1 && (P.s.p.alarms & IRR_AL_FLOW_CLOSED));
    P.leaky = false; run_until(&P, AT(7, 0)); CHECK(P.opens[0] == 0);
    start(AT(5, 0)); P.cfg.flow_closed_warn_only = true; boot(); P.leaky = true; run_s(&P, 90); P.leaky = false; run_until(&P, AT(7, 0)); CHECK(P.ev[IRR_EV_FLOW_CLOSED] == 1 && P.opens[0] == 1);
    // насос
    start(AT(5, 0)); P.cfg.pump_contact = true; P.cfg.sched[0].on = false; P.level = 0.05; boot(); CHECK(wait_open(&P, IRR_KF, 60));
    P.in.pump_closed = false; plant_step(&P, 100); CHECK(P.s.out.valves == 0); run_s(&P, 60); CHECK(P.s.out.valves == 0 && P.ev[IRR_EV_PUMP] == 1);
    start(AT(5, 0)); P.cfg.pump_contact = true; P.cfg.source = IRR_SRC_WELL; P.level = 0; boot(); CHECK(wait_open(&P, IRR_K0, 7200)); P.in.pump_closed = false; plant_step(&P, 100); CHECK(P.s.out.valves == 0);
    start(AT(5, 0)); P.cfg.pump_contact = P.cfg.pump_warn_only = true; P.cfg.source = IRR_SRC_WELL; boot(); wait_open(&P, IRR_K0, 7200); P.in.pump_closed = false; run_s(&P, 5); CHECK(P.s.out.valves && P.ev[IRR_EV_PUMP] == 1);
    // долив дольше предела, включая остаток списанного
    start(AT(5, 0)); P.cfg.sched[0].on = false; P.level = 0.05; P.fill_per_s = 0; boot(); wait_open(&P, IRR_KF, 60); run_s(&P, 3700);
    CHECK(P.s.out.valves == 0 && P.ev[IRR_EV_REFILL_LIMIT] == 1 && P.open_ms[IRR_KF] <= 3600000 && P.open_ms[IRR_KF] > 3590000);
    run_s(&P, 3600); CHECK(P.opens[IRR_KF] == 1); irr_cmd_ack(&P.s, IRR_AL_REFILL_LIMIT); CHECK(wait_open(&P, IRR_KF, 5));
    // дождь
    start(AT(5, 0)); P.cfg.rain_sensor = true; boot(); P.in.rain_closed = true; run_s(&P, 600); P.in.rain_closed = false; run_until(&P, AT(29, 0)); CHECK(P.ev[IRR_EV_SKIP_RAIN] == 1 && P.opens[0] == 0);
    run_until(&P, AT(31, 0)); CHECK(P.opens[0] == 1);
    // часы
    start(AT(5, 0)); P.in.clock_ok = false; boot(); run_until(&P, AT(7, 0)); CHECK(P.ev[IRR_EV_CLOCK] == 1 && P.opens[0] == 0);
    // мороз
    start(AT(5, 0)); P.t1 = 2.9f; boot(); run_until(&P, AT(7, 0)); CHECK(P.ev[IRR_EV_SKIP_FROST] == 1 && P.opens[0] == 0);
    start(AT(5, 0)); P.t1 = 3.0f; boot(); run_until(&P, AT(7, 0)); CHECK(P.opens[0] == 1);
    // не выбран профиль
    start(AT(5, 0)); P.cfg.power = IRR_PWR_UNSET; boot(); run_until(&P, AT(7, 0)); CHECK(P.s.out.valves == 0 && P.opens[0] == 0 && P.ev[IRR_EV_PROFILE_UNSET] == 1 && !irr_cmd_zone(&P.s, 0, 5));
}

static void t04_floats(void)
{
    t_("(4) обрыв провода каждого поплавка: бочка не переливается, без L1 полив не начинается");
    for (int w = 1; w <= 4; w++) {
        start(AT(5, 0)); P.level = 0.4; P.auto_floats = false; boot();
        P.cfg.refill_evening = true; P.s.cfg = P.cfg;
        double top = 0;
        for (uint32_t i = 0; i < 36 * 36000u; i++) {
            P.in.l1 = w != 1 && P.level > 0.10; P.in.l2 = w != 2 && P.level > 0.50; P.in.l3 = w != 3 && P.level < 0.95; P.in.l4 = w != 4 && P.level < 0.98;
            plant_step(&P, 100); if (P.level > top) top = P.level;
        }
        CHECK(top < 0.99);
        if (w == 1) CHECK(P.opens[0] == 0);
    }
    start(AT(5, 0)); P.auto_floats = false; P.in.l3 = false; P.in.l1 = false; boot(); run_s(&P, 30);   // полная и пустая сразу
    CHECK(P.ev[IRR_EV_FLOAT_FAULT] == 1 && P.opens[IRR_KF] == 0); P.in.l3 = true; run_s(&P, 60); CHECK(P.opens[IRR_KF] == 0);
    irr_cmd_ack(&P.s, IRR_AL_FLOAT); CHECK(wait_open(&P, IRR_KF, 5));
}

static void t05_refill(void)
{
    t_("(5) каждое условие долива отдельно, долив всегда до L3");
    start(AT(19, 0)); P.cfg.sched[0].on = false; P.cfg.refill_evening = true; P.cfg.refill_on_l1 = false; P.level = 0.6; boot(); run_until(&P, AT(19, 59)); CHECK(P.opens[IRR_KF] == 0);
    run_until(&P, AT(21, 0)); CHECK(P.opens[IRR_KF] == 1 && P.level >= 0.95 && P.level < 0.96 && P.s.p.refill_s == 0);
    start(AT(5, 0)); P.cfg.sched[0].on = false; P.level = 0.05; boot(); run_s(&P, 3600); CHECK(P.opens[IRR_KF] == 1 && P.level >= 0.95);
    start(AT(5, 0)); P.cfg.sched[0].on = false; P.cfg.refill_on_l1 = false; P.cfg.refill_on_l2 = true; P.level = 0.45; boot(); run_s(&P, 3600); CHECK(P.opens[IRR_KF] == 1 && P.level >= 0.95);
    start(AT(5, 0)); P.cfg.sched[0].on = false; P.cfg.refill_on_l1 = false; P.level = 0.05; boot(); run_s(&P, 600); CHECK(P.opens[IRR_KF] == 0); CHECK(irr_cmd_refill(&P.s)); CHECK(wait_open(&P, IRR_KF, 2));
    // одновременно с поливом выключено: долив ждёт конца цикла
    start(AT(5, 0)); P.cfg.refill_evening = true; P.cfg.refill_minute = 6 * 60 + 5; boot(); wait_open(&P, IRR_K0, 7200);
    bool both = false; while (P.s.cy != IRR_CY_IDLE) { plant_step(&P, 100); if ((P.s.out.valves & IRR_BIT(IRR_KF)) && (P.s.out.valves & 0x1F)) both = true; }
    CHECK(!both); CHECK(wait_open(&P, IRR_KF, 5));
    irr_config_t d, e; irr_config_default(&d); irr_config_default(&e); d.refill_on_l2 = true; irr_config_default(&d); CHECK(!memcmp(&d, &e, sizeof d));   // возврат к рекомендуемым
}

static void t06_soil_fail(void)
{
    t_("(6) отказ датчика почвы: пять вариантов");
    const struct { irr_soil_t m, after; uint32_t lo, hi; } v[] = {
        { IRR_SOIL_WAIT, IRR_SOIL_HALF, 0, 0 }, { IRR_SOIL_SCHEDULE, IRR_SOIL_HALF, 30, 31 }, { IRR_SOIL_HALF, IRR_SOIL_HALF, 15, 16 }, { IRR_SOIL_NEIGHBOURS, IRR_SOIL_HALF, 30, 31 } };
    for (int i = 0; i < 4; i++) {
        start(AT(5, 0)); P.cfg.soil_fail = v[i].m; P.soil_dead[0] = true; boot(); run_until(&P, AT(9, 0));
        CHECK(P.ev[IRR_EV_SOIL_FAIL] == 1 && P.ev_arg[IRR_EV_SOIL_FAIL] == 1);
        CHECK(P.open_ms[0] >= v[i].lo * 60000 && P.open_ms[0] <= v[i].hi * 60000); CHECK(P.opens[1] == 1);
    }
    start(AT(5, 0)); P.cfg.soil_fail = IRR_SOIL_NEIGHBOURS; P.soil_dead[0] = true; P.soil[1] = P.soil[2] = P.soil[3] = 40; boot(); run_until(&P, AT(9, 0)); CHECK(P.opens[0] == 0);
    start(AT(5, 0)); P.cfg.soil_fail = IRR_SOIL_DELAYED; P.cfg.soil_wait_h = 24; P.soil_dead[0] = true; boot(); run_until(&P, AT(29, 0)); CHECK(P.opens[0] == 0);
    run_until(&P, AT(33, 0)); CHECK(P.opens[0] == 1 &&   /* отказ в 5:30, сутки прошли к поливу второго дня */ P.open_ms[0] > 15 * 60000u && P.open_ms[0] < 16 * 60000u);
}

static void batt_cfg(void) { P.cfg.power = IRR_PWR_BATT; P.cfg.refill_on_l1 = false; P.drain_per_s = 1.0 / 400000; }

static void t07_battery(void)
{
    t_("(7) профиль «с АКБ»: пропажа сети во время полива, не больше 60 минут");
    start(AT(5, 0)); batt_cfg(); boot(); CHECK(wait_open(&P, IRR_K0, 7200)); run_s(&P, 600);
    P.in.mains_closed = false; clear_log(&P); run_s(&P, 59); CHECK(P.ev[IRR_EV_MAINS_LOST] == 0); run_s(&P, 2); CHECK(P.ev[IRR_EV_MAINS_LOST] == 1);
    P.water_ms = 0; run_until(&P, AT(12, 0));
    CHECK(P.water_ms <= 3600000 && P.water_ms > 3400000 && P.s.out.valves == 0 && !P.s.out.sens_power && P.s.out.low_power);
    printf("    полив от АКБ: %.1f мин\n", P.water_ms / 60000.0);
    run_until(&P, AT(30, 30)); CHECK(P.water_ms <= 3600000);              // второй день того же отключения: лимит за отключение исчерпан
    P.in.mains_closed = true; run_s(&P, 119); CHECK(P.s.outage); run_s(&P, 2); CHECK(!P.s.outage && P.ev[IRR_EV_MAINS_BACK] == 1 && P.s.out.sens_power);
    // расписание целиком от АКБ: по 15 минут на зону, датчики включены заранее ради прогрева T1
    start(AT(4, 0)); batt_cfg(); P.in.mains_closed = false; boot(); run_until(&P, AT(5, 40)); CHECK(!P.s.out.sens_power); run_until(&P, AT(5, 50)); CHECK(P.s.out.sens_power);
    run_until(&P, AT(9, 0)); for (int i = 0; i < 4; i++) { printf("    зона %d от АКБ: %.1f мин\n", i + 1, P.open_ms[i] / 60000.0); CHECK(P.opens[i] == 1 && P.open_ms[i] <= 930000 && P.open_ms[i] > 800000); } CHECK(P.water_ms <= 3600000);
    // долив от АКБ закрыт; обрыв XPWR читается как пропажа сети
    start(AT(5, 0)); batt_cfg(); P.cfg.sched[0].on = false; P.cfg.refill_on_l1 = true; P.level = 0.05; boot(); wait_open(&P, IRR_KF, 60); P.in.mains_closed = false; run_s(&P, 61); CHECK(P.s.out.valves == 0); run_s(&P, 600); CHECK(P.opens[IRR_KF] == 1);
    // бочка опустела от АКБ: вариант 3
    start(AT(5, 0)); batt_cfg(); P.drain_per_s = 1.0 / 300; P.in.mains_closed = false; boot(); run_until(&P, AT(8, 0)); CHECK(P.ev[IRR_EV_BARREL_EMPTY] == 1 && P.opens[IRR_KF] == 0 && P.opens[1] == 0);
}

static void t08_restart(void)
{
    t_("(8) питание снято во время полива на 1 мин и 1 ч; дополнительные варианты");
    const uint32_t off[] = { 60, 3600 };
    for (int i = 0; i < 2; i++) {
        start(AT(5, 0)); boot(); run_until(&P, AT(6, 45)); CHECK(P.s.out.valves == (IRR_BIT(1) | IRR_BIT(IRR_K0)));
        clear_log(&P); plant_reset(&P, off[i]); run_until(&P, AT(29, 50)); CHECK(P.ev[IRR_EV_UNWATERED] == 1 && P.ev_arg[IRR_EV_UNWATERED] == 0x0E);
        CHECK(P.opens[1] == 0 && P.opens[2] == 0); run_until(&P, AT(33, 0)); CHECK(P.opens[0] == 1 && P.opens[3] == 1);
    }
    start(AT(5, 0)); P.cfg.restart_finish = true; boot(); run_until(&P, AT(6, 45)); clear_log(&P); plant_reset(&P, 60); run_until(&P, AT(9, 0));
    CHECK(P.opens[0] == 0 && P.opens[1] == 0 && P.opens[2] == 1 && P.opens[3] == 1);          // прерванная пропускается
    start(AT(5, 0)); boot(); run_until(&P, AT(6, 45)); clear_log(&P); plant_reset(&P, 60); run_s(&P, 30); CHECK(irr_cmd_finish(&P.s)); run_until(&P, AT(9, 0)); CHECK(P.opens[1] == 1 && P.opens[3] == 1);   // «Полить сейчас»
    start(AT(5, 0)); boot(); run_s(&P, 600); plant_reset(&P, 5400); run_until(&P, AT(10, 0)); CHECK(P.opens[0] == 0 && P.ev[IRR_EV_MISSED] == 1);
    start(AT(5, 0)); P.cfg.restart_missed = true; boot(); run_s(&P, 600); plant_reset(&P, 5400); run_until(&P, AT(10, 0)); CHECK(P.opens[0] == 1);
    start(AT(5, 0)); P.cfg.restart_missed = true; boot(); run_s(&P, 600); plant_reset(&P, 4 * 3600); run_until(&P, AT(12, 0)); CHECK(P.opens[0] == 0);
}

static void t10_invalid(void)
{
    t_("(10) снять 12 В, затем отключить АЦП во время долива и полива: закрыто не позже 2 с");
    for (int k = 0; k < 4; k++) {
        start(AT(5, 0)); if (k & 1) { P.cfg.sched[0].on = false; P.level = 0.05; } boot(); CHECK(wait_open(&P, k & 1 ? IRR_KF : IRR_K0, 7200)); run_s(&P, 30);
        P.in.inputs_valid = false; if (k & 2) P.in.adc_ok = false; plant_step(&P, 100); CHECK(P.s.out.valves == 0);
        CHECK(P.ev[k & 2 ? IRR_EV_ADC_LOST : IRR_EV_INPUTS_INVALID] == 1 && !P.ev[IRR_EV_LEAK] && !P.ev[IRR_EV_OVERFLOW]);
        run_s(&P, 30); P.in.inputs_valid = P.in.adc_ok = true; run_until(&P, AT(9, 0)); if (!(k & 1)) CHECK(P.opens[0] == 1 && P.opens[1] == 0);
    }
    start(AT(5, 0)); boot(); run_s(&P, 20); P.in.inputs_valid = false; run_s(&P, 1); CHECK(!irr_cmd_zone(&P.s, 0, 5));
    P.cfg.invalid_allow_manual = true; CHECK(irr_set_config(&P.s, &P.cfg)); CHECK(irr_cmd_zone(&P.s, 0, 5)); CHECK(wait_open(&P, IRR_K0, 30)); run_s(&P, 301); CHECK(P.s.out.valves == 0);
}

static void t12_empty(void)
{
    t_("(12) бочка опустела во время полива: три варианта");
    for (int k = 0; k < 3; k++) {
        start(AT(5, 0)); ZONES_OFF(3); P.cfg.empty = (irr_empty_t)k; P.cfg.empty_hold_min = 60; P.cfg.refill_on_l1 = false; P.level = 0.5; P.drain_per_s = 0.4 / 600; P.wet_per_min = 0; boot();
        CHECK(wait_open(&P, IRR_K0, 7200)); run_s(&P, 660); CHECK(P.ev[IRR_EV_BARREL_EMPTY] == 1 && !(P.s.out.valves & 0x1F));
        if (k == 2) { run_s(&P, 7200); CHECK(P.opens[IRR_KF] == 0 && P.opens[0] == 1); continue; }
        CHECK(wait_open(&P, IRR_KF, 20)); while (P.s.out.valves & IRR_BIT(IRR_KF)) plant_step(&P, 100);
        CHECK(P.level >= 0.95); P.drain_per_s = 1.0 / 40000;
        if (k == 1) { run_s(&P, 3590); CHECK(P.s.out.valves == 0); }
        CHECK(wait_open(&P, IRR_K1, 20)); run_s(&P, 7200); CHECK(P.opens[1] == 1);
        CHECK(P.open_ms[0] > 1800000 && P.open_ms[0] < 1830000);     // остаток времени зоны сохранён
    }
    // во время выдержки подошло следующее расписание: остаток отброшен, новый цикл
    start(AT(5, 0)); ZONES_OFF(1); P.cfg.empty = IRR_EMPTY_REFILL_HOLD; P.cfg.empty_hold_min = 600; P.cfg.sched[1] = (irr_sched_t){ true, 8 * 60, 0x7F }; P.cfg.refill_on_l1 = false; P.level = 0.5; P.drain_per_s = 0.4 / 600; boot();
    run_until(&P, AT(7, 50)); P.drain_per_s = 0; clear_log(&P); run_until(&P, AT(9, 0)); CHECK(P.open_ms[0] > 1800000 && P.ev[IRR_EV_CYCLE_START] == 1);
}

static void t13_leak_wires(void)
{
    t_("(13) обрыв проводов протечки и насоса; датчик с реле: 20 перезапусков без ложной протечки");
    start(AT(5, 0)); P.cfg.leak_sensor = IRR_LEAKS_FLOAT; P.cfg.pump_contact = true; P.in.leak_closed = P.in.pump_closed = false; boot(); run_s(&P, 15); CHECK(P.ev[IRR_EV_LEAK] == 1 && P.ev[IRR_EV_PUMP] == 1);
    start(AT(10, 0)); P.cfg.leak_sensor = IRR_LEAKS_RELAY; boot();
    for (int i = 0; i < 20; i++) { P.in.leak_closed = false; run_s(&P, 20); P.in.leak_closed = true; run_s(&P, 40); plant_reset(&P, 2); }
    CHECK(P.ev[IRR_EV_LEAK] == 0); run_s(&P, 40); P.in.leak_closed = false; run_s(&P, 1); CHECK(P.ev[IRR_EV_LEAK] == 1);
}

static void t14_adr014(void)
{
    t_("(14) ADR-014: блокировка крана, предел долива и полива от АКБ при сбросах");
    // питание пропало в первые 10 с после открытия крана 2, дважды подряд
    start(AT(5, 0)); ZONES_OFF(0x0E); boot();
    for (int i = 0; i < 2; i++) { CHECK(irr_cmd_zone(&P.s, 1, 5) || i < 0 || (run_s(&P, 12), irr_cmd_zone(&P.s, 1, 5))); CHECK(wait_open(&P, IRR_K2, 5)); run_s(&P, 5); plant_reset(&P, 30); run_s(&P, 12); }
    CHECK(irr_valve_locked(&P.s, 1) && P.ev[IRR_EV_VALVE_LOCKED] >= 1 && !irr_cmd_zone(&P.s, 1, 5)); clear_log(&P); run_until(&P, AT(9, 0)); CHECK(P.opens[1] == 0 && P.opens[2] == 1);
    irr_cmd_unlock(&P.s, 1); CHECK(irr_cmd_zone(&P.s, 1, 1)); CHECK(wait_open(&P, IRR_K2, 5));
    // один раз, затем успешное открытие — блокировки нет
    start(AT(5, 0)); boot(); run_s(&P, 12); irr_cmd_zone(&P.s, 1, 5); wait_open(&P, IRR_K2, 5); run_s(&P, 5); plant_reset(&P, 30); run_s(&P, 12); irr_cmd_zone(&P.s, 1, 5); run_s(&P, 30); CHECK(P.s.p.fails[1] == 0);
    irr_cmd_stop(&P.s); irr_cmd_zone(&P.s, 1, 5); wait_open(&P, IRR_K2, 5); run_s(&P, 3); plant_reset(&P, 30); CHECK(!irr_valve_locked(&P.s, 1));
    // просадка без сброса контроллера в первые 10 с — тоже неудача
    start(AT(5, 0)); boot(); run_s(&P, 12); irr_cmd_zone(&P.s, 1, 5); wait_open(&P, IRR_K2, 5); run_s(&P, 2); P.in.ch4 = CODE(15); run_s(&P, 1); CHECK(P.s.p.fails[1] == 1 && P.s.out.valves == 0);
    // сброс во время самой записи метки: неудача засчитана не больше одного раза
    for (int m = 1; m <= 2; m++) { start(AT(5, 0)); boot(); run_s(&P, 12); irr_cmd_zone(&P.s, 1, 5); P.reset_on_write = m; run_s(&P, 2); CHECK(P.s.p.fails[1] == (m == 1)); CHECK(P.opens[1] == 0); }

    // 20 сбросов в долив: на 5, 50, 59 с и во время записи
    const int at[] = { 5, 50, 59, 0 };
    for (int k = 0; k < 4; k++) {
        start(AT(5, 0)); P.cfg.sched[0].on = false; P.level = 0.05; P.fill_per_s = 0; boot();
        for (int i = 0; i < 20; i++) { irr_cmd_unlock(&P.s, IRR_KF); if (!wait_open(&P, IRR_KF, 40)) break; if (at[k]) run_s(&P, at[k]); else { run_s(&P, 50); P.reset_on_write = 1 + i % 2; run_s(&P, 10); } if (at[k]) plant_reset(&P, 5); }
        irr_cmd_unlock(&P.s, IRR_KF); run_s(&P, 4000);
        CHECK(P.open_ms[IRR_KF] <= 3600000 && P.open_ms[IRR_KF] > 2000000 && P.s.out.valves == 0);
        printf("    долив, сброс на %2d с ×20: открыт %.1f мин из 60\n", at[k], P.open_ms[IRR_KF] / 60000.0);
    }
    // 20 сбросов в полив от АКБ, часы переводят назад
    for (int k = 0; k < 4; k++) {
        start(AT(5, 0)); batt_cfg(); P.in.mains_closed = false; boot(); run_s(&P, 75); P.water_ms = 0;
        for (int i = 0; i < 20; i++) {
            for (int v = 0; v < 6; v++) irr_cmd_unlock(&P.s, (uint8_t)v);
            irr_cmd_zone(&P.s, (uint8_t)(i % 4), 30); if (!wait_open(&P, IRR_K0, 30)) break;
            if (at[k]) { run_s(&P, at[k]); plant_reset(&P, 5); } else { run_s(&P, 38); P.reset_on_write = 1 + i % 2; run_s(&P, 15); }
            if (i == 10) P.in.clock -= 90000;
            run_s(&P, 75);                                     // пропажа сети снова подтверждается 60 с
        }
        for (int i = 0; i < 12; i++) { irr_cmd_zone(&P.s, (uint8_t)(i % 4), 30); run_s(&P, 1900); }
        CHECK(P.water_ms <= 3600000 && P.water_ms > 1800000); printf("    от АКБ, сброс на %2d с ×20: %.1f мин из 60\n", at[k], P.water_ms / 60000.0);
    }
    // лимит за сутки: сеть возвращалась, часы перевели назад — нового лимита нет; наступил новый день — есть
    start(AT(9, 0)); batt_cfg(); P.cfg.sched[0].on = false; P.cfg.batt_limit_min = 20; P.wet_per_min = 0; boot(); P.in.mains_closed = false; run_s(&P, 75);
    irr_cmd_zone(&P.s, 0, 60); run_s(&P, 1300); CHECK(P.s.out.valves == 0 && P.water_ms <= 1200000 && P.water_ms > 1190000);
    P.in.mains_closed = true; run_s(&P, 130); CHECK(P.s.p.outage_s == 0); P.in.mains_closed = false; P.in.clock -= 86400; run_s(&P, 75); CHECK(!irr_cmd_zone(&P.s, 0, 5));
    P.in.clock += 2 * 86400; run_s(&P, 1); CHECK(irr_cmd_zone(&P.s, 0, 5));
    // явная перегрузка: блокировка сразу, переживает сброс
    start(AT(5, 0)); boot(); wait_open(&P, IRR_K0, 7200); P.in.do_fault = 1; plant_step(&P, 100); P.in.do_fault = 0; CHECK(irr_valve_locked(&P.s, 0) && !(P.s.out.valves & 1)); CHECK(wait_open(&P, IRR_K2, 20)); plant_reset(&P, 5); CHECK(irr_valve_locked(&P.s, 0));
    start(AT(5, 0)); boot(); wait_open(&P, IRR_K0, 7200); P.in.do_fault = IRR_BIT(IRR_K0); plant_step(&P, 100); CHECK(P.s.out.valves == 0); P.in.do_fault = 0; run_until(&P, AT(31, 0)); CHECK(P.opens[1] == 0 && P.ev[IRR_EV_SKIP_ALARM] == 1);
    // память не пишется: краны не открываются
    start(AT(5, 0)); boot(); P.store_dead = true; run_until(&P, AT(7, 0)); CHECK(P.opens[0] == 0 && P.ev[IRR_EV_STORE_FAIL] > 0);
    // память отказала во время долива: кран закрыт в конце списанной минуты
    start(AT(5, 0)); P.cfg.sched[0].on = false; P.level = 0.05; boot(); wait_open(&P, IRR_KF, 60); run_s(&P, 20); P.store_dead = true; run_s(&P, 45); CHECK(P.s.out.valves == 0 && P.open_ms[IRR_KF] <= 60000);
}

static void t14_discharge(void)
{
    t_("(14, 5) разряд АКБ 22,1 В и порог 19,2 В");
    start(AT(5, 0)); batt_cfg(); boot(); wait_open(&P, IRR_K0, 7200); P.in.mains_closed = false; P.in.ch4 = 1436; run_s(&P, 9); CHECK(P.s.out.valves); P.in.ch4 = 1437; run_s(&P, 1);
    P.in.ch4 = 1436; run_s(&P, 9); CHECK(P.s.out.valves); run_s(&P, 2); CHECK(P.s.out.valves == 0 && !P.s.out.out_en_req && P.ev[IRR_EV_BATT_LOW] == 1 && !P.s.out.link_off && P.flash.batt_low);
    P.in.ch4 = CODE(26); run_s(&P, 7200); CHECK(!P.s.power_ok && !irr_cmd_zone(&P.s, 0, 5)); plant_reset(&P, 10); run_s(&P, 600); CHECK(!P.s.power_ok);     // подъём батареи и сброс — не возврат
    P.in.mains_closed = true; run_s(&P, 119); CHECK(P.s.p.batt_low); run_s(&P, 3); CHECK(!P.s.p.batt_low && !P.s.power_ok); run_s(&P, 10); CHECK(P.s.power_ok && P.s.out.valves == 0);
    // негодная выборка прерывает отсчёт; от сети 22,1 В не действует
    start(AT(5, 0)); batt_cfg(); P.in.mains_closed = false; boot(); run_s(&P, 15); P.in.ch4 = 1400; run_s(&P, 9); P.in.adc_ok = false; plant_step(&P, 100); P.in.adc_ok = true; run_s(&P, 9); CHECK(!P.ev[IRR_EV_BATT_LOW]); run_s(&P, 2); CHECK(P.ev[IRR_EV_BATT_LOW] == 1);
    start(AT(5, 0)); batt_cfg(); boot(); run_s(&P, 15); P.in.ch4 = 1262; run_s(&P, 600); CHECK(P.s.power_ok && !P.ev[IRR_EV_BATT_LOW]);
    // 19,2 В от АКБ — тоже разряд, без выдержки
    start(AT(5, 0)); batt_cfg(); P.in.mains_closed = false; boot(); run_s(&P, 15); P.in.ch4 = 1248; plant_step(&P, 100); CHECK(!P.s.power_ok && P.s.p.batt_low && P.s.out.link_off);
}

static void t15_sens(void)
{
    t_("(15) замкнут +12V_SENS: полив остановлен, протечки нет; вариант «по времени»");
    start(AT(5, 0)); P.cfg.leak_sensor = IRR_LEAKS_RELAY; boot(); wait_open(&P, IRR_K0, 7200); P.in.sens_ok = false; P.in.leak_closed = false; run_s(&P, 3);
    CHECK(P.s.out.valves == 0 && P.ev[IRR_EV_SENS_POWER] == 1 && !P.ev[IRR_EV_LEAK] && !P.ev[IRR_EV_NO_FLOW]); run_s(&P, 7200); CHECK(!P.ev[IRR_EV_T1_FAIL] && !P.ev[IRR_EV_PORT1_FAIL] && !P.ev[IRR_EV_LEAK]);
    // «поливать по времени»: пока показание T1 свежее, полив идёт, дальше — настройка отказа T1
    start(AT(5, 0)); P.cfg.nosens_by_time = true; boot(); run_until(&P, AT(5, 50)); P.sens_short = true; run_until(&P, AT(9, 0)); CHECK(P.opens[0] == 1 && P.opens[1] == 0 && P.ev[IRR_EV_SKIP_T1] == 1 && P.ev[IRR_EV_NO_FLOW] == 0);
}

static void t15_adr015(void)
{
    t_("(15, ADR-015) питание датчиков: снять через 2 с, проба 1 с раз в минуту, возврат");
    start(AT(5, 0)); P.cfg.sched[0].on = false; boot(); run_s(&P, 900); CHECK(P.s.t1_have);
    P.sens_short = true; run_s(&P, 1); CHECK(P.s.out.sens_power && !P.ev[IRR_EV_SENS_POWER]); run_s(&P, 2); CHECK(!P.s.out.sens_power && P.ev[IRR_EV_SENS_POWER] == 1);
    clear_log(&P); run_s(&P, 3600); printf("    за час замыкания: включений %u, самое долгое %.1f с, всего %.1f с\n", (unsigned)P.sens_ons, P.sens_max_ms / 1000.0, P.sens_on_ms / 1000.0);
    CHECK(P.sens_ons >= 58 && P.sens_ons <= 60 && P.sens_max_ms <= 1000 && !P.ev[IRR_EV_SENS_POWER]);
    run_s(&P, 7200); CHECK(!P.ev[IRR_EV_T1_FAIL] && !P.ev[IRR_EV_PORT1_FAIL] && !P.ev[IRR_EV_SOIL_FAIL] && !P.ev[IRR_EV_SENS_POWER]);
    P.sens_short = false; P.in.sens_ok = true; run_s(&P, 63); CHECK(P.s.out.sens_power && !P.s.sens_fault && P.ev[IRR_EV_SENS_BACK] == 1);
    run_s(&P, 590); CHECK(!P.s.t1_have); run_s(&P, 60); CHECK(P.s.t1_have);                             // прогрев T1 заново
    // повторные отказы: начало сообщается не чаще раза в час, но не теряется
    start(AT(5, 0)); P.cfg.sched[0].on = false; boot(); run_s(&P, 60);
    for (int i = 0; i < 20; i++) { P.sens_short = true; run_s(&P, 10); P.sens_short = false; P.in.sens_ok = true; run_s(&P, 80); } CHECK(P.ev[IRR_EV_SENS_POWER] == 1 && P.ev[IRR_EV_SENS_BACK] == 1);
    P.sens_short = true; run_s(&P, 1700); CHECK(P.ev[IRR_EV_SENS_POWER] == 1); run_s(&P, 200); CHECK(P.ev[IRR_EV_SENS_POWER] == 2);
    // ограничитель 24 В при замыкании мигает: отказ всё равно распознан
    start(AT(5, 0)); P.cfg.sched[0].on = false; boot(); run_s(&P, 60); P.sens_short = true; P.sens_blink_ms = 400; run_s(&P, 5); CHECK(P.s.sens_fault && P.ev[IRR_EV_SENS_POWER] == 1);
    // короткий провал 1 с: не отказ, датчик с реле ложной протечки не даёт
    start(AT(5, 0)); P.cfg.leak_sensor = IRR_LEAKS_RELAY; boot(); CHECK(wait_open(&P, IRR_K0, 7200)); run_s(&P, 60); P.sens_short = true; P.in.leak_closed = false; run_s(&P, 1); P.sens_short = false; P.in.sens_ok = true; run_s(&P, 10); P.in.leak_closed = true; run_s(&P, 60);
    CHECK(!P.ev[IRR_EV_SENS_POWER] && !P.ev[IRR_EV_LEAK] && !P.ev[IRR_EV_NO_FLOW] && (P.s.out.valves & IRR_BIT(IRR_K0)));
    // питание вернулось посреди зоны: 60 с на появление протока, затем проверка снова работает
    start(AT(5, 0)); P.cfg.nosens_by_time = true; boot(); CHECK(wait_open(&P, IRR_K0, 7200)); run_s(&P, 120); P.sens_short = true; run_s(&P, 300); CHECK(P.s.out.valves & IRR_BIT(IRR_K0));
    P.sens_short = false; P.in.sens_ok = true; run_s(&P, 120); CHECK((P.s.out.valves & 1) && !P.ev[IRR_EV_NO_FLOW]); P.flow_all_block = true; run_s(&P, 12); CHECK(P.ev[IRR_EV_NO_FLOW] == 1);
    // то же с водяной пробкой: питание вернулось, а воды нет
    start(AT(5, 0)); P.cfg.nosens_by_time = true; boot(); CHECK(wait_open(&P, IRR_K0, 7200)); run_s(&P, 120); P.sens_short = true; run_s(&P, 65); P.flow_all_block = true; P.sens_short = false; P.in.sens_ok = true; run_s(&P, 125); CHECK(P.ev[IRR_EV_NO_FLOW] == 1);
}

static void t18_flow(void)
{
    t_("(18) порог протока: помеха раз в 9 с, сухая труба, утечка 18 л/ч");
    start(AT(5, 0)); P.noise_ms = 9000; P.flow_all_block = true; boot(); CHECK(wait_open(&P, IRR_K0, 7200)); run_s(&P, 59); CHECK(!P.ev[IRR_EV_NO_FLOW]); run_s(&P, 3); CHECK(P.ev[IRR_EV_NO_FLOW] == 1 && !(P.s.out.valves & IRR_BIT(IRR_K0)));
    start(AT(5, 0)); P.cfg.sched[0].on = false; P.noise_ms = 9000; boot(); run_s(&P, 4 * 3600); CHECK(!P.ev[IRR_EV_FLOW_CLOSED]);
    start(AT(5, 0)); P.noise_ms = 9000; boot(); run_until(&P, AT(9, 0)); CHECK(P.ev[IRR_EV_CYCLE_DONE] == 1 && !P.ev[IRR_EV_NO_FLOW] && !P.ev[IRR_EV_FLOW_CLOSED]);
    // вода пропала посреди зоны, помеха не скрывает
    start(AT(5, 0)); P.noise_ms = 9000; boot(); CHECK(wait_open(&P, IRR_K0, 7200)); run_s(&P, 300); P.flow_all_block = true; run_s(&P, 9); CHECK(!P.ev[IRR_EV_NO_FLOW]); run_s(&P, 3); CHECK(P.ev[IRR_EV_NO_FLOW] == 1);
    // утечка 18 л/ч после закрытия: не позже 90 с
    start(AT(5, 0)); P.cfg.sched[0].on = false; boot(); run_s(&P, 20); CHECK(irr_cmd_zone(&P.s, 0, 1)); CHECK(wait_open(&P, IRR_K0, 30)); while (P.s.out.valves) plant_step(&P, 100);
    P.leaky = true; P.leak_lph = 18; run_s(&P, 75); CHECK(!P.ev[IRR_EV_FLOW_CLOSED]); run_s(&P, 15); CHECK(P.ev[IRR_EV_FLOW_CLOSED] == 1 && (P.s.p.alarms & IRR_AL_FLOW_CLOSED));
    // одно окно с водой (остаток из трубы) — ещё не авария
    start(AT(5, 0)); P.cfg.sched[0].on = false; boot(); run_s(&P, 62); P.leaky = true; run_s(&P, 6); P.leaky = false; run_s(&P, 120); CHECK(!P.ev[IRR_EV_FLOW_CLOSED]);
    // порог: 9 импульсов за окно — нет, 11 — есть
    for (int k = 0; k < 2; k++) { start(AT(5, 0)); P.flow_all_block = true; boot(); CHECK(wait_open(&P, IRR_K0, 7200)); P.noise_ms = k ? 900 : 1250; run_s(&P, 70); CHECK((P.ev[IRR_EV_NO_FLOW] == 1) == (k == 0)); }
}

static void t19_rain(void)
{
    t_("(19) датчик дождя: оба вида контакта, предупреждение через 72 ч");
    for (int k = 0; k < 2; k++) {
        const bool dry = k == 1;                                   // k = 1: разомкнут = дождь, сухо — замкнут
        start(AT(5, 0)); P.cfg.rain_sensor = true; P.cfg.rain_when_open = k; P.in.rain_closed = dry; boot(); run_until(&P, AT(7, 0)); CHECK(P.opens[0] == 1 && !P.ev[IRR_EV_SKIP_RAIN]);
        start(AT(5, 0)); P.cfg.rain_sensor = true; P.cfg.rain_when_open = k; P.in.rain_closed = !dry; boot(); run_until(&P, AT(7, 0)); CHECK(P.opens[0] == 0 && P.ev[IRR_EV_SKIP_RAIN] == 1);
        run_until(&P, AT(76, 59)); CHECK(!P.ev[IRR_EV_RAIN_STUCK]); run_until(&P, AT(77, 1)); CHECK(P.ev[IRR_EV_RAIN_STUCK] == 1); run_until(&P, AT(100, 0)); CHECK(P.ev[IRR_EV_RAIN_STUCK] == 1);
    }
}

// Открыть кран вручную и снять питание через 5 с, k: 0 — сброс контроллера, 1 — просадка 24 В.
static void fail_on(uint8_t zone, int k)
{
    run_s(&P, 13); CHECK(irr_cmd_zone(&P.s, zone, 5)); CHECK(wait_open(&P, zone, 5)); run_s(&P, 5);
    if (k) { P.in.ch4 = CODE(15); run_s(&P, 1); P.in.ch4 = CODE(24); } else plant_reset(&P, 30);
}

static void t20_weak(void)
{
    t_("(20) две неудачи подряд: разные краны — слабое питание, один кран — блокировка");
    for (int k = 0; k < 2; k++) {
        start(AT(5, 0)); boot(); fail_on(0, k); CHECK(P.s.p.fails[0] == 1 && !(P.s.p.alarms & IRR_AL_WEAK_24V)); fail_on(1, k); run_s(&P, 1);
        CHECK(!irr_valve_locked(&P.s, 0) && !irr_valve_locked(&P.s, 1) && !P.s.p.fails[0] && !P.s.p.fails[1] && (P.flash.alarms & IRR_AL_WEAK_24V) && P.ev[IRR_EV_WEAK_24V] == 1);
        run_until(&P, AT(7, 0)); CHECK(P.ev[IRR_EV_SKIP_ALARM] == 1); irr_cmd_ack(&P.s, IRR_AL_WEAK_24V); clear_log(&P); run_until(&P, AT(31, 0)); CHECK(P.opens[0] == 1);
        start(AT(5, 0)); boot(); fail_on(0, k); fail_on(0, k); run_s(&P, 1); CHECK(irr_valve_locked(&P.s, 0) && !irr_valve_locked(&P.s, 1) && !(P.s.p.alarms & IRR_AL_WEAK_24V));
        // заблокированный кран чужая неудача не отпускает
        fail_on(1, k); run_s(&P, 1); CHECK(irr_valve_locked(&P.s, 0) && !P.s.p.fails[1] && (P.s.p.alarms & IRR_AL_WEAK_24V));
        // между неудачами было успешное открытие: причина не общая, неудачи крана 1 складываются
        start(AT(5, 0)); boot(); fail_on(0, k); run_s(&P, 13); CHECK(irr_cmd_zone(&P.s, 1, 1)); run_s(&P, 100); fail_on(2, k); run_s(&P, 1); CHECK(P.s.p.fails[0] == 1 && P.s.p.fails[2] == 1 && !(P.s.p.alarms & IRR_AL_WEAK_24V));
    }
}

static void t21_frost(void)
{
    t_("(21) замкнуто питание датчиков, −5 °C, «поливать по времени»");
    for (int k = 0; k < 6; k++) {
        // 0 — настройка T1 по умолчанию; 1 — тёплый сезон; 2 — сезон, шкаф 5,9 °C; 3 — сезон окончен; 4, 5 — замкнуто с самого включения
        start(AT(5, 0)); P.t1 = -5; P.cfg.nosens_by_time = true; P.in.cabinet_c = k == 2 ? 5.9f : 6.1f;
        if ((k >= 1 && k <= 3) || k == 5) { P.cfg.t1_fail = IRR_T1_WARM_SEASON; P.cfg.warm_season_end = k == 3 ? AT(5, 0) : AT(240, 0); }
        boot(); if (k < 4) run_s(&P, 900); P.sens_short = true; run_until(&P, AT(9, 0));
        CHECK((P.water_ms > 0) == (k == 1 || k == 5)); CHECK(P.ev[IRR_EV_SKIP_T1] == (k != 1 && k != 5)); CHECK(P.opens[3] == (k == 1 || k == 5));
        CHECK(irr_cmd_zone(&P.s, 0, 5));                            // вручную можно всегда
    }
    // показание −5 °C ещё свежее: мороз запрещает и в тёплый сезон
    start(AT(5, 0)); P.t1 = -5; P.cfg.nosens_by_time = true; P.cfg.t1_fail = IRR_T1_WARM_SEASON; P.cfg.warm_season_end = AT(240, 0); boot(); run_until(&P, AT(5, 50)); P.sens_short = true; run_until(&P, AT(9, 0)); CHECK(P.water_ms == 0 && P.ev[IRR_EV_SKIP_FROST] == 1);
}

static void t22_limits(void)
{
    t_("(DEC-064) пределы чисел");
    irr_config_t d, c; irr_config_default(&d); CHECK(irr_config_valid(&d)); CHECK(d.soil_wait_h == 24 && d.leak_resume_min == 60 && d.restart_missed_h == 2 && d.flow_min == 10 && !d.rain_when_open);
#define LIM(f, lo, hi) do { c = d; c.f = (lo); CHECK(irr_config_valid(&c)); c.f = (hi); CHECK(irr_config_valid(&c)); c.f = (lo) - 1; CHECK(!irr_config_valid(&c)); c.f = (hi) + 1; CHECK(!irr_config_valid(&c)); } while (0)
    LIM(soil_wait_h, 1, 168); LIM(leak_resume_min, 10, 1440); LIM(restart_missed_h, 1, 12); LIM(flow_lost_s, 1, 60);
    c = d; c.flow_min = 0; CHECK(!irr_config_valid(&c));
    // запись старой версии не принимается за новую
    start(AT(5, 0)); boot(); run_s(&P, 1); P.flash.version = 1; P.flash.alarms = IRR_AL_ALL; plant_reset(&P, 5); CHECK(P.s.p.version == IRR_PERSIST_VERSION && P.s.p.fail_last == IRR_NONE && !P.s.p.alarms);
}

static void t16_t1(void)
{
    t_("(16) отказы линий и прогрев T1");
    start(AT(3, 0)); boot(); run_s(&P, 900); P.t1_dead = true; run_s(&P, 1760); CHECK(!P.ev[IRR_EV_T1_FAIL]); run_s(&P, 50); CHECK(P.ev[IRR_EV_T1_FAIL] == 1);
    run_until(&P, AT(7, 0)); CHECK(P.opens[0] == 0 && P.ev[IRR_EV_SKIP_T1] == 1); CHECK(irr_cmd_zone(&P.s, 0, 5)); CHECK(wait_open(&P, IRR_K0, 30)); irr_cmd_stop(&P.s); P.level = 0.05; CHECK(wait_open(&P, IRR_KF, 30));
    P.t1_dead = false; run_s(&P, 540); CHECK(!P.ev[IRR_EV_T1_BACK]); run_s(&P, 90); CHECK(P.ev[IRR_EV_T1_BACK] == 1);
    // отказ во время цикла: текущая зона дополивается
    start(AT(5, 0)); boot(); run_until(&P, AT(6, 5)); P.t1_dead = true; run_until(&P, AT(9, 0)); CHECK(P.open_ms[0] > 1800000 && P.opens[1] == 1 && P.open_ms[1] > 1800000 && P.opens[2] == 0);
    // порт 1 молчит: одна авария, мороз работает
    start(AT(3, 0)); P.port1_dead = true; P.t1 = -5; P.cfg.soil_fail = IRR_SOIL_SCHEDULE; boot(); run_until(&P, AT(7, 0)); CHECK(P.ev[IRR_EV_PORT1_FAIL] == 1 && !P.ev[IRR_EV_SOIL_FAIL] && P.ev[IRR_EV_SKIP_FROST] == 1 && !P.opens[0]);
    // оба порта
    start(AT(3, 0)); P.port1_dead = P.t1_dead = true; P.cfg.soil_fail = IRR_SOIL_SCHEDULE; boot(); run_until(&P, AT(7, 0)); CHECK(P.ev[IRR_EV_PORT1_FAIL] == 1 && P.ev[IRR_EV_T1_FAIL] == 1 && !P.opens[0]);
    // включение за 3 минуты до полива: ложное тепло первые 10 минут при морозе
    start(AT(5, 57)); P.t1 = 15; boot(); run_until(&P, AT(6, 6)); P.t1 = -4; run_until(&P, AT(7, 0)); CHECK(P.opens[0] == 0 && P.ev[IRR_EV_SKIP_FROST] == 1);
    start(AT(5, 57)); boot(); run_until(&P, AT(6, 6)); CHECK(P.opens[0] == 0); run_until(&P, AT(6, 9)); CHECK(P.opens[0] == 1 && !P.ev[IRR_EV_MISSED]);
    // датчик молчал 2 минуты и ответил: прогрев заново, действует прежнее показание
    start(AT(5, 0)); boot(); run_until(&P, AT(5, 50)); P.t1_dead = true; run_s(&P, 130); P.t1_dead = false; P.t1 = -9; run_until(&P, AT(6, 1)); CHECK(P.opens[0] == 1 && P.s.t1_c == 15);
    // вариант 2: тёплый сезон, шкаф +6 °C, дата окончания
    for (int k = 0; k < 3; k++) { start(AT(3, 0)); P.cfg.t1_fail = IRR_T1_WARM_SEASON; P.cfg.warm_season_end = k == 1 ? AT(5, 0) : AT(240, 0); P.in.cabinet_c = k == 2 ? 5.9f : 6.0f; P.t1_dead = true; boot(); run_until(&P, AT(7, 0)); CHECK(P.opens[0] == (k == 0)); }
    // датчик, отвечающий раз в 2 минуты, не остаётся вечно «прогревающимся»
    start(AT(3, 0)); boot(); for (int i = 0; i < 60; i++) { P.t1_dead = false; run_s(&P, 30); P.t1_dead = true; run_s(&P, 90); } CHECK(P.ev[IRR_EV_T1_FAIL] == 1);
}

static void t17_low24(void)
{
    t_("(17) профиль «без АКБ»: 19,2 В, возврат 19,4 В 10 с, три отключения за час");
    start(AT(5, 0)); P.in.mains_closed = false; boot(); wait_open(&P, IRR_K0, 7200); run_s(&P, 300); CHECK(!P.s.outage && P.s.out.valves);
    P.in.ch4 = 1249; run_s(&P, 5); CHECK(P.s.out.valves); P.in.ch4 = 1248; plant_step(&P, 100); CHECK(P.s.out.valves == 0 && !P.s.out.out_en_req && P.s.out.link_off && P.ev[IRR_EV_LOW_24V] == 1);
    P.in.ch4 = 1261; run_s(&P, 30); CHECK(!P.s.power_ok && !P.s.out.link_off); P.in.ch4 = 1262; run_s(&P, 9); P.in.ch4 = 1261; plant_step(&P, 100); P.in.ch4 = 1262; run_s(&P, 9); P.in.io_ready = false; plant_step(&P, 100); P.in.io_ready = true; run_s(&P, 9); CHECK(!P.s.power_ok);
    run_s(&P, 2); CHECK(P.s.power_ok); run_s(&P, 600); CHECK(P.s.out.valves == 0);
    P.in.ch4 = 1200; run_s(&P, 300); P.in.ch4 = 1300; run_s(&P, 12); CHECK(!(P.s.p.alarms & IRR_AL_WEAK_24V));     // один долгий провал — одно отключение
    plant_reset(&P, 20); run_s(&P, 12); P.in.ch4 = 1200; run_s(&P, 1); CHECK((P.s.p.alarms & IRR_AL_WEAK_24V) && P.ev[IRR_EV_WEAK_24V] == 1);   // третий, после сброса
    plant_reset(&P, 20); P.in.ch4 = CODE(24); clear_log(&P); run_until(&P, AT(31, 0)); CHECK(P.opens[0] == 0); CHECK(irr_cmd_zone(&P.s, 0, 5)); irr_cmd_stop(&P.s);
    irr_cmd_ack(&P.s, IRR_AL_WEAK_24V); run_until(&P, AT(55, 0)); CHECK(P.opens[0] == 1);
    // две просадки с разницей больше часа не складываются
    start(AT(5, 0)); P.cfg.sched[0].on = false; boot(); for (int i = 0; i < 6; i++) { run_s(&P, 1900); P.in.ch4 = 1200; run_s(&P, 1); P.in.ch4 = CODE(24); } CHECK(!(P.s.p.alarms & IRR_AL_WEAK_24V));
    // расширитель выходов пропал: закрыто, сам ни один кран не открылся
    start(AT(5, 0)); boot(); wait_open(&P, IRR_K0, 7200); P.in.io_ready = false; plant_step(&P, 100); CHECK(P.s.out.valves == 0 && !P.s.out.out_en_req); P.in.io_ready = true; clear_log(&P); run_s(&P, 3600); CHECK(P.opens[0] + P.opens[1] + P.opens[4] == 0);
}

int main(void)
{
    t01_schedule(); t02_soil(); t03_alarms(); t04_floats(); t05_refill(); t06_soil_fail(); t07_battery(); t08_restart(); t10_invalid();
    t12_empty(); t13_leak_wires(); t14_adr014(); t14_discharge(); t15_sens(); t15_adr015(); t16_t1(); t17_low24();
    t18_flow(); t19_rain(); t20_weak(); t21_frost(); t22_limits();
    printf("test_irrigation: проверок %llu, отказов %d\n", checks, fails);
    return fails != 0;
}
