// Случайные отказы и сбросы. Проверяются запреты, которые не должны нарушаться никогда.
#include "plant.h"
static plant_t P;
static uint32_t rnd(uint32_t n) { return (uint32_t)rand() % n; }

int main(int argc, char **argv)
{
    const int runs = argc > 1 ? atoi(argv[1]) : 60;
    unsigned long steps = 0; double hours = 0;
    for (int r = 0; r < runs; r++) {
        srand(1000u + (unsigned)r);
        plant_init(&P, AT(5, 0));
        irr_config_t *c = &P.cfg;
        for (int i = 0; i < 4; i++) c->sched[i] = (irr_sched_t){ rnd(2), (uint16_t)rnd(1440), (uint8_t)(1 + rnd(127)) };
        c->power = rnd(2) ? IRR_PWR_BATT : IRR_PWR_NO_BATT;
        c->empty = (irr_empty_t)rnd(3); c->empty_hold_min = (uint16_t)rnd(120); c->soil_fail = (irr_soil_t)rnd(5); c->soil_wait_h = (uint16_t)(1 + rnd(5));
        c->refill_evening = rnd(2); c->refill_on_l2 = rnd(2); c->refill_with_watering = rnd(2); c->refill_limit_min = (uint16_t)(5 + rnd(60));
        c->leak_sensor = (irr_leak_sensor_t)rnd(3); c->leak = rnd(2) ? IRR_LEAK_CLOSE : IRR_LEAK_RESUME; c->leak_resume_min = 10;
        c->pump_contact = rnd(2); c->rain_sensor = rnd(2); c->rain_pause_h = 1; c->restart_finish = rnd(2); c->restart_missed = rnd(2);
        c->batt_limit_min = (uint16_t)(5 + rnd(60)); c->nosens_by_time = rnd(2); c->rain_when_open = rnd(2);
        c->t1_fail = rnd(2) ? IRR_T1_WARM_SEASON : IRR_T1_BLOCK; c->warm_season_end = AT(5 + rnd(72), 0); P.in.cabinet_c = (float)(3 + rnd(10));
        P.level = rnd(100) / 100.0; P.fill_per_s = 1.0 / (600 + rnd(6000)); P.drain_per_s = 1.0 / (600 + rnd(20000)); P.wet_per_min = rnd(3);
        if (!irr_config_valid(c)) { printf("негодная настройка\n"); return 1; }
        plant_boot(&P);
        uint32_t refill_ms = 0, batt_ms = 0, last = 0, short_ms = 0;
        uint8_t lastv = 0;
        for (uint32_t k = 0; k < 3 * 86400u * 10; k++, steps++) {
            if (!rnd(20000)) switch (rnd(16)) {
                case 0: P.in.inputs_valid = false; break;
                case 1: P.in.adc_ok = P.in.inputs_valid = false; break;
                case 2: P.in.ch4 = (uint16_t)(1150 + rnd(350)); break;
                case 3: P.sens_short = true; P.sens_blink_ms = rnd(2) ? 200 + (int)rnd(600) : 0; break;
                case 4: P.in.mains_closed = false; break;
                case 5: P.t1 = (float)rnd(20) - 8; break;
                case 6: P.t1_dead = !P.t1_dead; break;
                case 7: P.port1_dead = !P.port1_dead; break;
                case 8: P.in.leak_closed = !P.in.leak_closed; break;
                case 9: P.in.pump_closed = !P.in.pump_closed; break;
                case 10: P.in.io_ready = false; break;
                case 11: P.flow_all_block = !P.flow_all_block; break;
                case 12: P.reset_on_write = 1 + (int)rnd(2); break;
                case 13: P.in.do_fault = (uint8_t)(1u << rnd(6)); break;
                case 14: P.s.out.valves = 0; plant_reset(&P, rnd(600)); break;
                case 15: P.in.rain_closed = !P.in.rain_closed; break;
            }
            if (!rnd(9000)) { P.sens_short = false; P.sens_blink_ms = 0; P.in.inputs_valid = P.in.adc_ok = P.in.sens_ok = P.in.io_ready = P.in.mains_closed = P.in.leak_closed = P.in.pump_closed = true; P.in.ch4 = CODE(24); P.in.do_fault = 0; }
            if (!rnd(40000)) irr_cmd_zone(&P.s, (uint8_t)rnd(4), (uint16_t)rnd(20));
            if (!rnd(40000)) irr_cmd_refill(&P.s);
            if (!rnd(60000)) { if (P.s.p.alarms & IRR_AL_REFILL_LIMIT) refill_ms = 0; irr_cmd_ack(&P.s, IRR_AL_ALL); if (!P.s.p.refill_s) refill_ms = 0; for (uint8_t v = 0; v < 6; v++) irr_cmd_unlock(&P.s, v); }
            const uint8_t before = P.s.out.valves;
            plant_step(&P, 100);
            const irr_t *s = &P.s; const uint8_t v = s->out.valves, opened = v & ~before;
            if (!P.in.inputs_valid || P.in.ch4 < 1249 || !P.in.io_ready) CHECK(v == 0);
            CHECK(__builtin_popcount(v & 0x0F) <= 1);
            CHECK(!(v & IRR_BIT(IRR_K0)) || (v & 0x0F));
            CHECK(s->out.out_en_req == (v != 0));
            for (uint8_t i = 0; i < 6; i++) if (opened & IRR_BIT(i)) { CHECK(!irr_valve_locked(s, i)); CHECK(P.flash.marker == i); CHECK(!last || P.in.ms - last >= 10000 || lastv == i || !(v & IRR_BIT(lastv))); last = P.in.ms; lastv = i; }
            if (v & IRR_BIT(IRR_KF)) { CHECK(P.in.l3); refill_ms += 100; CHECK(refill_ms <= c->refill_limit_min * 60000u); }
            if (!P.s.p.refill_s && !(v & IRR_BIT(IRR_KF))) refill_ms = 0;
            if (s->outage && (v & 0x1F)) { batt_ms += 100; CHECK(batt_ms <= c->batt_limit_min * 60000u); }
            if (!s->outage && !s->p.outage_s) batt_ms = 0;
            if (s->p.batt_low) CHECK(v == 0);
            // Мороз: зона открывается сама только при свежем тепле или в отмеченный тёплый сезон.
            if ((opened & 0x0F) && !s->manual) {
                if (s->t1_have) CHECK(s->t1_c >= c->frost_c);
                else CHECK(c->t1_fail == IRR_T1_WARM_SEASON && P.in.clock <= c->warm_season_end && P.in.cabinet_c >= c->cabinet_min_c);
            }
            if (s->sens_fault && !s->cfg.nosens_by_time) CHECK(!(opened & 0x0F) || s->manual);
            short_ms = P.sens_short && !P.sens_blink_ms && s->out.sens_power ? short_ms + 100 : 0;
            CHECK(short_ms <= 2700);                            // 0,5 + 2 с и шаг: дольше в замыкание не питать
            if (fails > 10) { printf("прогон %d, шаг %u\n", r, (unsigned)k); return 1; }
        }
        CHECK(P.overlap == 0 && P.early_k0 == 0);
        hours += 72;
    }
    printf("test_fuzz: прогонов %d, %.0f ч модельного времени, шагов %lu, проверок %llu, отказов %d\n", runs, hours, steps, checks, fails);
    return fails != 0;
}
