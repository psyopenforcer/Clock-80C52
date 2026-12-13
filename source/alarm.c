// alarm.c
// Будильники, повтор сигнала и таймер. alarm_second вызывается раз в секунду.

#include "alarm.h"
#include "clock.h"
#include "buzzer.h"

// Начальные настройки, оба будильника выключены
u8  a1h = 7, a1m = 0,  a1en = 0;
u8  a2h = 8, a2m = 30, a2en = 0;
u8  tmr_idx  = 0;
u16 tmr_left;
u16 snooze_left;
u8  ring_src;

static u8 ring_left;    // сколько секунд ещё может звучать сигнал

// Начать сигнал и завести отсчёт до автоматической остановки
static void ring_start(u8 src)
{
    ring_src  = src;
    ring_left = RING_S;
    // У будильника и таймера разный звук, чтобы их было легко различить
    buzzer_set(src == RING_ALARM ? BZ_ALARM : BZ_TIMER);
}

void alarm_stop(void)
{
    ring_src = RING_NONE;
    buzzer_set(BZ_OFF);
}

void alarm_snooze(void)
{
    // Повтор имеет смысл только для будильника, таймер просто смолкает
    if (ring_src == RING_ALARM)
        snooze_left = SNOOZE_S;
    alarm_stop();
}

void timer_start(void)
{
    // Ноль шагов даёт ноль секунд, то есть выключает таймер
    tmr_left = (u16)tmr_idx * TMR_STEP_S;
}

void alarm_second(u8 ev)
{
    // Если сигнал звучит слишком долго, выключаем его сами
    if (ring_src != RING_NONE && --ring_left == 0)
        alarm_stop();

    // Прошло 5 минут после нажатия кнопки повтора, будильник звонит снова
    if (snooze_left && --snooze_left == 0)
        ring_start(RING_ALARM);

    // Отсчёт таймера. Когда он дошёл до нуля, подаём сигнал
    if (tmr_left && --tmr_left == 0) {
        tmr_idx = 0;
        ring_start(RING_TIMER);
    }

    // Время будильников сравниваем только в начале минуты, иначе
    // остановленный будильник зазвонил бы снова в ту же минуту
    if (ev & EV_MIN) {
        if ((a1en && hh == a1h && mm == a1m) ||
            (a2en && hh == a2h && mm == a2m)) {
            // Новый сигнал отменяет старый повтор
            snooze_left = 0;
            ring_start(RING_ALARM);
        }
    }
}
