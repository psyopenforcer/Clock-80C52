// compat.h
// Макросы для особых слов компилятора SDCC и короткие имена типов.

#ifndef COMPAT_H
#define COMPAT_H

#include <8052.h>                     // регистры микроконтроллера 8052

#define INTERRUPT(n)        __interrupt(n)
#define USING(n)            __using(n)
#define CODE                __code    // константа хранится в памяти программ
#define SBIT(name, addr, b) __sbit __at((addr) + (b)) name

// Короткие имена целых типов
typedef unsigned char u8;   // от 0 до 255
typedef unsigned int  u16;  // от 0 до 65535
typedef signed char   s8;   // от -128 до 127

#endif
