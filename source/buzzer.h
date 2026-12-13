// buzzer.h
// Звуковые сигналы будильника и таймера.

#ifndef BUZZER_H
#define BUZZER_H

#include "compat.h"

// Виды сигналов
#define BZ_OFF    0
#define BZ_ALARM  1     // будильник, четыре коротких писка в секунду
#define BZ_TIMER  2     // таймер, полсекунды звук и полсекунды пауза

extern u8 bz_mode;      // какой сигнал звучит сейчас

void buzzer_set(u8 mode);
void buzzer_update(void);

#endif
