// Логика полива «Огород». Без обращений к железу, времени ОС и динамической памяти.
// Требования: docs/requirements/FUNC-005.md, FUNC-003.md; docs/architecture/ADR-006, 010, 012, 014, 015.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define IRR_ZONES 4
#define IRR_SCHED 8

// Краны. Номер бита совпадает с каналом DO: K1…K4 = DO1…4, K0 = DO5, KF = DO6 (P1_SPECS, «Выбор владельца при потере P2»).
enum { IRR_K1, IRR_K2, IRR_K3, IRR_K4, IRR_K0, IRR_KF, IRR_VALVES, IRR_NONE = 0xFF };
#define IRR_BIT(v) (1u << (v))

// Пороги CH4 в кодах АЦП: P1_CALC, «Возврат при 20,0 В на XP1» и ADR-006, «Порог разряда АКБ».
#define IRR_CH4_OK_CLOSE 1249   // 19,2 В: код ниже — закрыть сразу
#define IRR_CH4_OK_RETURN 1262  // 19,4 В: возврат, 10 с подряд
#define IRR_CH4_OK_BATT 1437    // 22,1 В: код ниже 10 с подряд при работе от АКБ — разряд

typedef enum { IRR_PWR_UNSET, IRR_PWR_NO_BATT, IRR_PWR_BATT } irr_power_t;      // ADR-006, «Профили питания»
typedef enum { IRR_SRC_BARREL, IRR_SRC_MAINS, IRR_SRC_WELL } irr_source_t;
typedef enum { IRR_MODE_OFF, IRR_MODE_AUTO } irr_mode_t;                       // ручной — команда с таймером
typedef enum { IRR_EMPTY_REFILL, IRR_EMPTY_REFILL_HOLD, IRR_EMPTY_STOP } irr_empty_t;
typedef enum { IRR_SOIL_WAIT, IRR_SOIL_SCHEDULE, IRR_SOIL_HALF, IRR_SOIL_NEIGHBOURS, IRR_SOIL_DELAYED } irr_soil_t;
typedef enum { IRR_T1_BLOCK, IRR_T1_WARM_SEASON } irr_t1_t;
typedef enum { IRR_LEAK_CLOSE, IRR_LEAK_WARN, IRR_LEAK_RESUME } irr_leak_t;
typedef enum { IRR_LEAKS_NONE, IRR_LEAKS_FLOAT, IRR_LEAKS_RELAY } irr_leak_sensor_t;

typedef struct {
    bool on;
    uint16_t minute;    // минута суток, 0…1439
    uint8_t days;       // бит 0 — понедельник … бит 6 — воскресенье; 0x7F — каждый день
} irr_sched_t;

typedef struct {
    bool on;
    bool soil_on;       // датчик почвы назначен; нет — полив только по времени
    uint16_t minutes;   // 30, предел 120
    uint8_t low, high;  // 30 % / 45 %
} irr_zone_cfg_t;

// Все значения по умолчанию — таблица «Настройки» FUNC-005, см. irr_config_default().
typedef struct {
    irr_power_t power;
    irr_source_t source;
    irr_mode_t mode;
    irr_sched_t sched[IRR_SCHED];
    irr_zone_cfg_t zone[IRR_ZONES];
    uint16_t flow_wait_s, flow_lost_s, flow_after_s;   // flow_lost_s — окно счёта, 1…60 с
    uint16_t flow_min;          // 10: меньше импульсов за окно — протока нет
    bool flow_check;            // false — «не проверять проток»
    bool flow_closed_warn_only; // проток при закрытых кранах: только предупредить
    bool pump_contact;          // вход аварии насоса подключён
    bool pump_warn_only;
    bool rain_sensor;
    bool rain_when_open;        // контакт датчика: разомкнут = дождь
    uint16_t rain_pause_h;
    float frost_c;
    uint16_t t1_fail_min, t1_warm_min;
    irr_t1_t t1_fail;
    uint32_t warm_season_end;   // локальное время, с от 1970; после него отметка снимается
    float cabinet_min_c;        // +6 °C
    irr_soil_t soil_fail;
    irr_soil_t soil_after_wait; // для IRR_SOIL_DELAYED: SCHEDULE или HALF
    uint16_t soil_wait_h, soil_fail_min;
    irr_leak_sensor_t leak_sensor;
    irr_leak_t leak;
    bool leak_confirmed;        // отдельное подтверждение для IRR_LEAK_WARN
    uint16_t leak_resume_min;
    bool refill_evening, refill_on_l1, refill_on_l2, refill_with_watering;
    uint16_t refill_minute;     // 20:00
    uint16_t refill_limit_min;  // 60
    irr_empty_t empty;
    uint16_t empty_hold_min;    // 240
    uint16_t l1_confirm_s;      // 10
    uint16_t manual_min;        // 30
    uint16_t valve_gap_s;       // 10
    uint16_t sensor_warm_s;     // 30
    bool invalid_allow_manual;
    bool nosens_by_time;        // нет питания датчиков: поливать по времени
    uint16_t batt_limit_min;    // 60
    bool batt_refill;
    bool restart_finish;        // полить оставшиеся зоны прерванного цикла
    bool restart_missed;        // выполнить пропущенное расписание
    uint16_t restart_missed_h;
} irr_config_t;

typedef struct {
    uint32_t ms;                // монотонное время, с переполнением
    uint32_t clock;             // местное время, с от 1970
    bool clock_ok;
    bool inputs_valid;          // div_check(): годны все 10 входов
    bool adc_ok;                // последняя пара CH4, CH5 годна
    uint16_t ch4;
    bool io_ready;              // 0x74 отвечает, команды стёрты, P1_SPECS, требования 2 и 3
    bool efuse_fault;           // 0x20.P10 = 0
    uint8_t do_fault;           // бит на канал DO1…DO8
    bool sens_ok;               // 0x20.P17 = 1, как прочитано; первые 0,5 с после P14 логика пропускает сама
    uint32_t flow;              // зачтённые импульсы F1, только растёт
    bool l1, l2, l3, l4;        // контакт замкнут
    bool leak_closed;           // замкнут = сухо
    bool pump_closed;           // замкнут = норма
    bool rain_closed;           // замкнут; что это значит — rain_when_open
    bool mains_closed;          // замкнут = сеть есть
    uint8_t soil_new;           // бит: пришли верные данные зоны
    uint8_t soil[IRR_ZONES];    // %
    bool t1_new;                // пришёл верный ответ T1
    float t1_c;
    float cabinet_c;
} irr_in_t;

typedef struct {
    uint8_t valves;             // биты IRR_K1…IRR_KF
    bool out_en_req;            // запрос разрешения выходов; фронт 0 → 1 только с новой командой
    bool sens_power;            // 0x20.P14, при замыкании снимается (ADR-015)
    bool link_off;              // P1_SPECS п. 15: U1_DE, U2_DE, P12 в 0. Только порог 19,2 В
    bool low_power;             // режим минимального потребления
} irr_out_t;

// Сообщения. Тексты — irr_event_text().
typedef enum {
    IRR_EV_NONE, IRR_EV_PROFILE_UNSET, IRR_EV_VALVE_LOCKED, IRR_EV_OVERLOAD, IRR_EV_UNWATERED,
    IRR_EV_LEAK, IRR_EV_OVERFLOW, IRR_EV_NO_FLOW, IRR_EV_CYCLE_STOPPED, IRR_EV_FLOW_CLOSED, IRR_EV_PUMP,
    IRR_EV_REFILL_LIMIT, IRR_EV_FLOAT_FAULT, IRR_EV_T1_FAIL, IRR_EV_T1_BACK, IRR_EV_SOIL_FAIL, IRR_EV_PORT1_FAIL,
    IRR_EV_SENS_POWER, IRR_EV_INPUTS_INVALID, IRR_EV_ADC_LOST, IRR_EV_INPUTS_BACK, IRR_EV_LOW_24V, IRR_EV_WEAK_24V,
    IRR_EV_MAINS_LOST, IRR_EV_MAINS_BACK, IRR_EV_BATT_LOW, IRR_EV_BATT_LIMIT, IRR_EV_STORE_FAIL, IRR_EV_INPUT_FAULT,
    IRR_EV_IO_LOST, IRR_EV_SKIP_T1, IRR_EV_MISSED,
    IRR_EV_SKIP_FROST, IRR_EV_SKIP_RAIN, IRR_EV_SKIP_EMPTY, IRR_EV_SKIP_ALARM, IRR_EV_BARREL_EMPTY, IRR_EV_CLOCK,
    IRR_EV_CYCLE_START, IRR_EV_CYCLE_DONE, IRR_EV_ZONE_SKIP_WET, IRR_EV_DENIED,
    IRR_EV_SENS_BACK, IRR_EV_RAIN_STUCK, IRR_EV_COUNT
} irr_ev_code_t;

typedef struct { uint8_t code; uint8_t arg; uint32_t clock; } irr_event_t;
#define IRR_EVQ 32

// Аварии, которые ждут решения пользователя. Хранятся в памяти.
#define IRR_AL_LEAK 0x01u
#define IRR_AL_FLOW_CLOSED 0x04u
#define IRR_AL_REFILL_LIMIT 0x08u
#define IRR_AL_FLOAT 0x10u
#define IRR_AL_WEAK_24V 0x20u
#define IRR_AL_ALL 0x3Du

// Сохраняемое состояние, ADR-014. Пишется целиком одной записью.
typedef struct {
    uint16_t version;
    uint8_t alarms;
    uint8_t marker;             // «открываю кран N», IRR_NONE — метки нет
    uint8_t fails[IRR_VALVES];  // неудач подряд; 2 — кран заблокирован
    uint8_t locked;             // блокировка по явной перегрузке
    uint8_t batt_low;           // АКБ разряжена, ждать 2 минуты сети
    uint8_t cycle_zones;        // ещё не политые зоны идущего цикла
    uint8_t cycle_cur;          // зона, которая поливалась, или IRR_NONE
    uint8_t fail_last;          // кран последней неудачи; IRR_NONE — после неё было успешное открытие
    uint8_t reserved[3];        // 0, чтобы в записи не было пустых байтов
    uint16_t refill_s;          // списано на текущий долив
    uint16_t outage_s;          // списано на полив от АКБ за отключение
    uint16_t day_s;             // то же за сутки
    uint32_t day;               // номер суток, к которым относится day_s
    uint32_t sched_done;        // время последнего обработанного пункта расписания
    uint32_t refill_done;       // то же для вечернего долива
    uint32_t rain_until;
    uint32_t trips[3];          // времена отключений по 19,2 В
} irr_persist_t;
#define IRR_PERSIST_VERSION 2   // 2: fail_last

// Записать и прочитать обратно. true — в памяти лежит именно эта запись.
typedef bool (*irr_save_fn)(void *ctx, const irr_persist_t *p);

typedef enum { IRR_CY_IDLE, IRR_CY_OPEN_ZONE, IRR_CY_GAP, IRR_CY_OPEN_K0, IRR_CY_WATER, IRR_CY_BETWEEN,
               IRR_CY_BARREL, IRR_CY_HOLD, IRR_CY_WAIT } irr_cycle_state_t;

// Минута, списанная вперёд (ADR-014, «Списание времени»).
typedef struct { bool on, last; uint32_t until_ms; } irr_quota_t;

// Содержимое открыто для чтения (страница состояния, тесты), менять только функциями ниже.
typedef struct {
    irr_config_t cfg;
    irr_persist_t p;
    irr_save_fn save;
    void *ctx;
    irr_out_t out;
    irr_in_t in;
    uint32_t now, dt;
    bool started;
    // питание, ADR-006
    bool power_ok, ret_run, batt_run, on_batt, loss_run, outage, mains_run;
    uint32_t ret_ms, batt_ms, loss_ms, mains_ms;
    uint32_t trip_ms[3]; uint8_t trip_n;
    // датчики
    bool was_valid, invalid_told; uint32_t boot_ms;
    bool sens_on;                       // P14 был включён к началу шага
    bool sens_bad;                      // P17 = 0 или после него ещё не прошла секунда: показаниям не верить
    bool sens_fault;                    // «нет питания датчиков», держится и при снятом P14
    bool sens_hold;                     // P14 снят правилом ADR-015
    bool sens_told, sens_mute;          // начало отказа сообщено; с прошлого сообщения не прошёл час
    uint32_t sens_ms, sens_warm_ms, sens_bad_ms, sens_low_ms, sens_off_ms, sens_told_ms;
    bool t1_have, t1_failed; uint32_t t1_age, t1_wait, t1_quiet, t1_warm_ms; float t1_c;
    bool soil_have[IRR_ZONES], soil_failed[IRR_ZONES], port1_failed; uint32_t soil_wait[IRR_ZONES];
    uint8_t soil[IRR_ZONES];
    bool leak_now, leak_wait; uint32_t leak_ms;
    bool overflow, pump_fault, rain_now, rain_told; uint32_t rain_ms;
    bool l1_run, l1_dry, l2_run, l2_low; uint32_t l1_ms, l2_ms;
    bool flowing, flow_told; uint32_t flow_ms, closed_ms;   // flow_ms — начало наблюдения за протоком
    uint32_t fl_cnt[11], fl_ms; uint8_t fl_i;               // счётчик F1 на границах десятых долей окна
    bool cl_run; uint8_t cl_hits; uint32_t cl_cnt, cl_ms;   // окна при закрытых кранах
    // краны
    uint32_t open_ms[IRR_VALVES], clear_ms;
    irr_quota_t q_refill, q_batt;
    // цикл
    irr_cycle_state_t cy;
    bool manual, flow_ok, resume_left;
    uint8_t zone, zones, unwatered, rerun, noflow;
    uint32_t cy_ms, left_ms, manual_ms;
    // долив
    bool refill, refill_manual, refill_evening, refill_for_cycle; uint32_t refill_ms;
    bool sched_wait, clock_told, profile_told;
    irr_event_t ev[IRR_EVQ]; uint8_t ev_w, ev_r;
} irr_t;

void irr_config_default(irr_config_t *c);
bool irr_config_valid(const irr_config_t *c);

// loaded = NULL, если записи нет или она не читается. Учитывает неснятую метку крана (ADR-014 п. 3).
void irr_init(irr_t *s, const irr_config_t *c, const irr_persist_t *loaded, irr_save_fn save, void *ctx);

// Один шаг, не реже раза в 100 мс.
const irr_out_t *irr_step(irr_t *s, const irr_in_t *in);

// Команды пользователя. false — отклонено, причина в сообщении IRR_EV_DENIED.
bool irr_cmd_zone(irr_t *s, uint8_t zone, uint16_t minutes);    // ручной полив с таймером, 0 — значение настройки
bool irr_cmd_refill(irr_t *s);                                  // «Долить сейчас»
void irr_cmd_stop(irr_t *s);                                    // закрыть все краны, цикл прекратить
void irr_cmd_ack(irr_t *s, uint8_t alarms);                     // решение по авариям IRR_AL_*
void irr_cmd_unlock(irr_t *s, uint8_t valve);                   // снять блокировку крана после проверки проводки
bool irr_cmd_finish(irr_t *s);                                  // «Полить сейчас» оставшиеся зоны прерванного цикла
bool irr_set_config(irr_t *s, const irr_config_t *c);

bool irr_event_pop(irr_t *s, irr_event_t *e);
const char *irr_event_text(uint8_t code);
bool irr_valve_locked(const irr_t *s, uint8_t valve);

#ifdef __cplusplus
}
#endif
