// dht11.h
// Датчик температуры и влажности DHT11.

#ifndef DHT11_H
#define DHT11_H

#include "compat.h"

extern u8 dht_ok;          // единица, если датчик отвечает
extern u8 dht_t;           // температура в градусах Цельсия
extern u8 dht_h;           // относительная влажность в процентах
extern u8 dht_err;         // сколько раз подряд чтение не удалось

void dht_start(void);
void dht_poll10ms(void);

#endif
