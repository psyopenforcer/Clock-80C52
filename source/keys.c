// keys.c
// Опрос кнопок раз в 10 мс, защита от дребезга (3 опроса подряд)
// и автоповтор для кнопок плюс и минус.

#include "board.h"
#include "keys.h"

#define DEBOUNCE_N   3      // сколько одинаковых опросов нужно подряд
#define REP_DELAY   60      // задержка автоповтора 60 опросов, это 0,6 с
#define REP_PERIOD  10      // период автоповтора 10 опросов, это 0,1 с

u8 key_is_repeat;

static u8 last_raw;         // что прочитали с порта в прошлый раз
static u8 stable_cnt;       // сколько раз подряд чтение не менялось
static u8 state;            // принятое устойчивое состояние кнопок
static u8 hold;             // сколько опросов кнопка удерживается

u8 keys_scan(void)
{
    // Читаем порт, сдвигаем кнопки в младшие биты и инвертируем,
    // чтобы нажатая кнопка давала единицу
    u8 raw = (u8)(~P3 >> KEY_SHIFT) & 0x0F;
    u8 ev  = 0;

    key_is_repeat = 0;

    if (raw != last_raw) {
        // Состояние изменилось, контакты ещё могут дребезжать, считаем
        // заново
        last_raw   = raw;
        stable_cnt = 0;
    } else if (stable_cnt < DEBOUNCE_N) {
        if (++stable_cnt == DEBOUNCE_N) {
            // Состояние устоялось. Событием считаем только кнопки,
            // которые раньше были отпущены, а теперь нажаты
            ev    = raw & (u8)~state;
            state = raw;
            hold  = 0;
        }
    }

    // Автоповтор работает только для плюса и минуса, нажатых поодиночке
    if (state == KEY_PLUS || state == KEY_MINUS) {
        if (++hold >= REP_DELAY) {
            // Откатываем счётчик назад, и следующий повтор будет через 0,1 с
            hold = REP_DELAY - REP_PERIOD;
            ev  |= state;
            key_is_repeat = 1;
        }
    } else {
        hold = 0;
    }
    return ev;
}
