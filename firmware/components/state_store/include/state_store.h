// Состояние логики полива во Flash, раздел state (ADR-014: одна запись, чтение обратно).
#pragma once
#include "irrigation.h"

typedef struct { uint32_t writes, fails, last_us, max_us; } state_store_stat_t;

bool state_store_init(void);                                    // false — раздел недоступен, краны открывать нельзя
bool state_store_load(irr_persist_t *p);                        // false — записи нет
bool state_store_save(void *ctx, const irr_persist_t *p);       // irr_save_fn
state_store_stat_t state_store_stat(void);
