// keys.h
// Опрос кнопок.

#ifndef KEYS_H
#define KEYS_H

#include "compat.h"

// Каждой кнопке соответствует свой бит в коде события
#define KEY_MODE  0x01   // P3.2 кнопка Режим
#define KEY_PLUS  0x02   // P3.3 кнопка плюс
#define KEY_MINUS 0x04   // P3.4 кнопка минус
#define KEY_AL    0x08   // P3.5 кнопка Будильник и Повтор

// Единица, если событие создано удержанием кнопки
extern u8 key_is_repeat;

// Вызывается каждые 10 мс и возвращает нажатия
u8 keys_scan(void);

#endif
