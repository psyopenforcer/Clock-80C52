// main.c
// Настольные часы на 80C52, кварц 12 МГц. Главный цикл: раз в секунду
// время, будильники и экраны, каждые 10 мс кнопки, датчик, звук и индикатор.

#include "board.h"
#include "systick.h"
#include "clock.h"
#include "keys.h"
#include "buzzer.h"
#include "dht11.h"
#include "alarm.h"
#include "ui.h"

// Счётчик секунд до опроса датчика, первый опрос через 2 с
static u8 dht_div = 3;

// Всё, что нужно делать раз в секунду
static void on_second(void)
{
    u8 ev = clock_second();       // прибавляем секунду и узнаём события
    alarm_second(ev);
    ui_second();
    if (++dht_div >= 5) {         // датчик опрашиваем раз в 5 секунд
        dht_div = 0;
        dht_start();
    }
}

// Всё, что нужно делать каждые 10 мс
static void on_10ms(void)
{
    ui_keys(keys_scan());
    dht_poll10ms();
    buzzer_update();
    ui_render();
}

// Один проход главного цикла. Сначала накопившиеся секунды, потом
// дела, которые выполняются каждые 10 мс.
void main_step(void)
{
    if (sec_pending) {
        // Счётчик меняет и прерывание, поэтому уменьшаем его при запрете
        EA = 0;
        sec_pending--;
        EA = 1;
        on_second();
    }
    if (flag10ms) {
        flag10ms = 0;
        on_10ms();
    }
}

void hw_init(void)
{
    BUZZER    = BUZ_OFF;
    SEG_PORT  = 0xFF;
    DIG_PORT |= DIG_MASK;
    systick_init();
}

void main(void)
{
    hw_init();
    for (;;)
        main_step();
}
