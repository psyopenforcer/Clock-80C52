// buzzer.c
// Шаблоны звуковых сигналов с шагом 10 мс. Сам тон 2 кГц создаёт прерывание.

#include "board.h"
#include "buzzer.h"
#include "systick.h"

u8 bz_mode;
static u8 bz_cnt;       // номер шага внутри секунды, от 0 до 99

void buzzer_set(u8 mode)
{
    bz_mode = mode;
    bz_cnt  = 0;
    if (mode == BZ_OFF) {
        // Порядок важен. Сначала запрещаем прерыванию трогать вывод,
        // потом закрываем ключ. Иначе прерывание может успеть
        // оставить динамик под током.
        bz_tone = 0;
        BUZZER  = BUZ_OFF;
    }
}

void buzzer_update(void)
{
    u8 on = 0;

    switch (bz_mode) {
    case BZ_ALARM:
        // Первые 0,8 с чередуем звук и паузу по 0,1 с, это четыре писка.
        // Последние 0,2 с молчим.
        on = (bz_cnt < 80) && !((bz_cnt / 10) & 1);
        break;
    case BZ_TIMER:
        // Звук первые полсекунды
        on = (bz_cnt < 50);
        break;
    default:
        break;
    }
    if (on) {
        bz_tone = 1;
    } else {
        bz_tone = 0;
        BUZZER  = BUZ_OFF;
    }
    if (++bz_cnt >= 100)    // секунда прошла, начинаем шаблон заново
        bz_cnt = 0;
}
