// board.h
// Назначение выводов микроконтроллера. Все нагрузки включаются нулём.

#ifndef BOARD_H
#define BOARD_H

#include "compat.h"

#define FOSC_HZ     12000000UL
#define TICK_US     250u              // прерывание таймера 0 каждые 250 мкс
#define TICKS_PER_S 4000u             // столько прерываний в одной секунде

#define SEG_PORT    P2
#define DIG_PORT    P1
#define DIG_MASK    0x0F              // разряды занимают младшие 4 бита P1

SBIT(LED_ALARM, 0x90, 4);             // P1.4 светодиод будильника
SBIT(LED_TIMER, 0x90, 5);             // P1.5 светодиод таймера
SBIT(DHT_PIN,   0xB0, 6);             // P3.6 линия датчика
SBIT(BUZZER,    0xB0, 7);             // P3.7 динамик

// Единица закрывает ключ, динамик молчит
#define BUZ_OFF     1

#define KEY_SHIFT   2                 // кнопки начинаются с бита 2 порта P3

#endif
