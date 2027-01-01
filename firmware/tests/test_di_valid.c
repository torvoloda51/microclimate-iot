// B-02+: зачтённый счёт при негодных выборках и паузах 99 / 100 / 101 / 180 мс. Дребезг входа ветра.
#include "di_valid.h"
#include <stdio.h>
#include <stdlib.h>

static int checks, fails;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("  ОТКАЗ строка %d  %s\n", __LINE__, #c); } } while (0)
static const div_sample_t GOOD = { true, 1560, 3264 };

static void warm(div_t_ *d, uint32_t *t, uint32_t *raw)
{
    div_init(d, 1);
    for (int i = 0; i < 110; i++) { *t += 100; *raw += 100; div_check(d, *t, &GOOD, raw); }
    for (int i = 0; i < 6; i++) { *t += 100; *raw += 100; div_check(d, *t, &GOOD, raw); }
}

static void gaps(void)
{
    const int g[] = { 99, 100, 101, 180 };
    const bool counted[] = { true, true, false, false };
    for (int i = 0; i < 4; i++) {
        div_t_ d; uint32_t t = 4294960000u, raw = 4294967000u;      // заодно переполнение времени и счётчика
        warm(&d, &t, &raw);
        const uint32_t c0 = d.credited[0];
        t += (uint32_t)g[i]; raw += (uint32_t)g[i];                 // 1 кГц
        CHECK(div_check(&d, t, &GOOD, &raw));                       // пауза сама по себе входы не портит
        CHECK(d.credited[0] - c0 == (counted[i] ? (uint32_t)g[i] : 0));
        t += 50; raw += 50; div_check(&d, t, &GOOD, &raw);
        CHECK(d.credited[0] - c0 == (counted[i] ? (uint32_t)g[i] : 0) + 50);   // дальше счёт идёт, ничего не засчитано дважды
        printf("  пауза %3d мс: зачтено %u\n", g[i], (unsigned)(d.credited[0] - c0));
    }
}

static void bad_samples(void)
{
    const div_sample_t bad[] = { { false, 1560, 3264 }, { true, 1560, 2779 }, { true, 1560, 3730 }, { true, 2277, 3264 }, { true, 1560, 360 } };
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; i++) {
        CHECK(!div_sample_ok(&bad[i]));
        div_t_ d; uint32_t t = 0, raw = 0;
        warm(&d, &t, &raw);
        const uint32_t c0 = d.credited[0], r0 = raw;
        t += 100; raw += 100; CHECK(!div_check(&d, t, &bad[i], &raw));    // входы недостоверны сразу
        uint32_t back = 0;
        for (int k = 0; k < 130; k++) { t += 100; raw += 100; if (div_check(&d, t, &GOOD, &raw) && !back) back = (uint32_t)k + 1; }
        CHECK(back == 101);                                               // 10 с подряд
        // отброшены: плохой промежуток, 10 с возврата и ещё 0,5 с
        CHECK(raw - r0 == (d.credited[0] - c0) + 100 + 10100 + 500);
        CHECK(d.credited[0] + d.discarded[0] == raw - 100);               // ни один импульс не потерян из учёта (первый опрос — база)
    }
    CHECK(div_sample_ok(&(div_sample_t){ true, 2276, 2780 }) && div_sample_ok(&(div_sample_t){ true, 0, 3729 }));
    // возврат только при 3001 и выше
    div_t_ d; uint32_t t = 0, raw = 0; div_init(&d, 1);
    for (int i = 0; i < 300; i++) { t += 100; div_check(&d, t, &(div_sample_t){ true, 1560, 3000 }, &raw); }
    CHECK(!d.inputs_valid);
}

static void adc_frame(void)
{
    uint16_t c = 0;
    CHECK(div_mcp3208_decode((uint8_t[]){ 0xFF, 0xEC, 0xC0 }, &c) && c == 0xCC0);
    CHECK(!div_mcp3208_decode((uint8_t[]){ 0xFF, 0xFF, 0xFF }, &c));      // обрыв MISO или CS: линия подтянута вверх
}

static void debounce(void)
{
    // Вертушка 20 Гц, каждый фронт с дребезгом 1–5 мс: импульсов ровно столько, сколько оборотов.
    srand(1);
    div_debounce_t b; uint32_t t = 4294000000u; bool lv = false;
    div_debounce_init(&b, 6000, false, t);
    for (int n = 0; n < 5000; n++) for (int half = 0; half < 2; half++) {
        const bool target = !half;
        const uint32_t start = t, len = 1000u + (uint32_t)rand() % 4000u;
        t += 300; lv = target; div_debounce_edge(&b, lv, t);
        while (t - start < len) { t += 50u + (uint32_t)rand() % 900u; lv = !lv; div_debounce_edge(&b, lv, t); }
        if (lv != target) { t += 100; lv = target; div_debounce_edge(&b, lv, t); }
        t = start + 25000;
    }
    CHECK(div_debounce_count(&b, t) == 5000);
    printf("  дребезг 1–5 мс, 5000 оборотов: %u\n", (unsigned)div_debounce_count(&b, t));
    // Короткая помеха не считается.
    div_debounce_init(&b, 6000, false, 0);
    div_debounce_edge(&b, true, 10000); div_debounce_edge(&b, false, 13000);
    CHECK(div_debounce_count(&b, 100000) == 0);
}

int main(void)
{
    gaps(); bad_samples(); adc_frame(); debounce();
    printf("test_di_valid: проверок %d, отказов %d\n", checks, fails);
    return fails != 0;
}
