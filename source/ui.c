// ui.c
// Интерфейс: автомат состояний ST_SHOW, ST_MENU, ST_RING и меню,
// заданное таблицей menu.

#include "board.h"
#include "ui.h"
#include "keys.h"
#include "clock.h"
#include "alarm.h"
#include "dht11.h"
#include "buzzer.h"
#include "systick.h"

// Коды символов для семисегментного индикатора.
// Бит 0 отвечает за сегмент a, бит 6 за сегмент g, бит 7 за точку.
#define S_BL 0x00       // пустое место
#define S_DP 0x80       // точка
#define S_A  0x77
#define S_b  0x7C
#define S_C  0x39
#define S_d  0x5E
#define S_E  0x79
#define S_F  0x71
#define S_h  0x74
#define S_H  0x76
#define S_L  0x38
#define S_n  0x54
#define S_o  0x5C
#define S_r  0x50
#define S_t  0x78
#define S_DEG 0x63      // значок градуса
#define S_MI 0x40       // чёрточка, только средний сегмент

// Коды цифр от 0 до 9
static const u8 CODE dig7[10] =
    {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

// Способы показа пункта меню
#define F_TIME_H 0      // часы текущего времени
#define F_TIME_M 1      // минуты текущего времени
#define F_DATE_D 2      // число
#define F_DATE_M 3      // месяц
#define F_NUM2   4      // двузначное число с подписью, например год
#define F_CHOICE 5      // выбор из двух вариантов
#define F_ALM_H  6      // часы будильника
#define F_ALM_M  7      // минуты будильника
#define F_TIMER  8      // время таймера

// Описание одного пункта меню
typedef struct {
    u8 *val;          // адрес переменной, которую меняет пункт
    u8  lo, hi;       // наименьшее и наибольшее значение
    u8  fmt;          // способ показа
    u8  l0, l1;       // подпись из двух символов слева
    u8  aux;          // номер будильника или номер первого варианта выбора
} menu_item_t;

// Варианты для пунктов выбора, каждый из двух символов
static const u8 CODE opt7[4][2] = {
    {S_o, S_F},            // 0 выключено, на индикаторе oF
    {S_o, S_n},            // 1 включено, на индикаторе on
    {0x5B, 0x66},          // 2 формат 24 часа
    {0x06, 0x5B}           // 3 формат 12 часов
};

// При включении полная яркость и формат 24 часа
u8 bright_lvl = 3, fmt12 = 0;

// Таблица меню. Кнопка Режим переходит к следующей строке.
static const menu_item_t CODE menu[] = {
    {&hh,       0, 23, F_TIME_H, 0,    0,    0},
    {&mm,       0, 59, F_TIME_M, 0,    0,    0},
    {&year,     0, 99, F_NUM2,   0x5B, 0x3F, 0},   // год, слева подпись 20
    {&mon,      1, 12, F_DATE_M, 0,    0,    0},
    // Число, предел уточняется по месяцу
    {&day,      1, 31, F_DATE_D, 0,    0,    0},
    // Формат времени, h 24 или h 12
    {&fmt12,    0,  1, F_CHOICE, S_h,  S_BL, 2},
    // Будильник 1 включён, A1on
    {&a1en,     0,  1, F_CHOICE, S_A,  0x06, 0},
    {&a1h,      0, 23, F_ALM_H,  0,    0,    1},
    {&a1m,      0, 59, F_ALM_M,  0,    0,    1},
    // Будильник 2 включён, A2on
    {&a2en,     0,  1, F_CHOICE, S_A,  0x5B, 0},
    {&a2h,      0, 23, F_ALM_H,  0,    0,    2},
    {&a2m,      0, 59, F_ALM_M,  0,    0,    2},
    {&tmr_idx,  0,  8, F_TIMER,  0,    0,    0}    // таймер, t 15 ... t120
};
// Число пунктов считает компилятор
#define MENU_N (sizeof(menu) / sizeof(menu[0]))

// Всплывающие надписи поверх обычного экрана
#define POP_NONE   0
#define POP_BRIGHT 1               // показать ступень яркости
#define POP_ALARM  2               // показать, какие будильники включены
// Надпись держится 150 раз по 10 мс, это 1,5 с
#define POP_TIME   150
#define MENU_IDLE_S 30             // без нажатий меню закроется через 30 с
// После нажатия 0,5 с не мигаем, чтобы значение было видно
#define KEY_HOLD   50

// Сколько секунд держится каждый экран
static const u8 CODE view_len[4] = {10, 5, 3, 3};
// Тиков свечения для каждой ступени яркости
static const u8 CODE bright_tab[4] = {1, 2, 4, 8};

u8 ui_state = ST_SHOW, ui_view = V_TIME, ui_item;
u8 disp[4];

static u8 view_sec;                // сколько секунд показан текущий экран
// Какая надпись всплыла и сколько ей ещё висеть
static u8 popup, popup_t;
// Сколько секунд в меню не нажимали кнопок
static u8 idle_s;
static u8 key_vis;                 // пока не ноль, изменяемое поле не мигает
static u8 tmr_edited;              // единица, если в меню меняли таймер

// Вывести двузначное число в разряды pos и pos+1.
// Если blank_lead равен единице, ведущий ноль не показывается.
static void put2(u8 pos, u8 v, u8 blank_lead)
{
    disp[pos]     = (blank_lead && v < 10) ? S_BL : dig7[v / 10];
    disp[pos + 1] = dig7[v % 10];
}

// Вывести часы и минуты, при необходимости в 12-часовом формате
static void show_hm(u8 h, u8 m, u8 use12)
{
    u8 pm = 0;
    if (use12) {
        pm = (h >= 12);                // после полудня
        h %= 12;
        // Полночь и полдень показываются как 12
        if (h == 0) h = 12;
    }
    put2(0, h, use12);
    put2(2, m, 0);
    // Точка в последнем разряде означает вторую половину дня
    if (pm) disp[3] |= S_DP;
}

// Перейти к следующему экрану
static void next_view(void)
{
    if (++ui_view > V_HUM) ui_view = V_TIME;
    // Если датчик не отвечает, экраны температуры и влажности пропускаем
    if (!dht_ok && ui_view >= V_TEMP) ui_view = V_TIME;
    view_sec = 0;
}

static void menu_enter(void)
{
    ui_state   = ST_MENU;
    ui_item    = 0;                    // меню всегда начинается с часов
    idle_s     = 0;
    tmr_edited = 0;
}

static void menu_exit(void)
{
    ui_state = ST_SHOW;
    ui_view  = V_TIME;
    view_sec = 0;
    // Таймер запускается при выходе из меню, если его меняли.
    // Значение ноль при этом отменяет таймер.
    if (tmr_edited)
        timer_start();
}

// Изменить значение текущего пункта на единицу вверх или вниз
static void menu_change(u8 up)
{
    u8 *p  = menu[ui_item].val;
    u8 v   = *p;
    u8 lo  = menu[ui_item].lo;
    u8 hi  = menu[ui_item].hi;
    u8 fmt = menu[ui_item].fmt;

    if (fmt == F_DATE_D)
        // В феврале не дадим выбрать 30 число
        hi = days_in_month(mon, year);
    // Значения идут по кругу, после наибольшего снова наименьшее
    if (up)
        v = (v >= hi) ? lo : (u8)(v + 1);
    else
        v = (v <= lo) ? hi : (u8)(v - 1);
    *p = v;

    if (fmt == F_TIME_H || fmt == F_TIME_M) {
        // После установки времени минута начинается с нуля секунд
        ss = 0;
        systick_reset_second();
    }
    if (fmt == F_TIMER)
        tmr_edited = 1;
    // После смены месяца или года поправить число
    clock_clamp_day();
}

// Реакция на кнопки. Вызывается каждые 10 мс, ev содержит новые нажатия.
void ui_keys(u8 ev)
{
    // Счётчики времени для подавления мигания и всплывающих надписей
    if (key_vis) key_vis--;
    if (popup_t && --popup_t == 0) popup = POP_NONE;
    if (!ev) return;

    // Звучит сигнал. Кнопка Будильник откладывает его на 5 минут,
    // любая другая кнопка выключает совсем.
    if (ring_src != RING_NONE) {
        if (ev & KEY_AL) alarm_snooze();
        else             alarm_stop();
        return;
    }

    if (ui_state == ST_MENU) {
        // Пользователь что-то делает, меню не закрываем
        idle_s  = 0;
        key_vis = KEY_HOLD;
        if (ev & KEY_MODE) {
            // Следующий пункт, после последнего выходим из меню
            if (++ui_item >= MENU_N) menu_exit();
        } else if (ev & KEY_PLUS) {
            menu_change(1);
        } else if (ev & KEY_MINUS) {
            menu_change(0);
        } else if (ev & KEY_AL) {
            menu_exit();
        }
        return;
    }

    // Обычная работа. Автоповтор здесь не нужен, иначе яркость
    // и экраны мелькали бы при удержании кнопки.
    if (key_is_repeat) return;
    if (ev & KEY_MODE) {
        menu_enter();
    } else if (ev & KEY_PLUS) {
        // Следующая ступень яркости по кругу
        bright_lvl = (bright_lvl + 1) & 3;
        popup = POP_BRIGHT;  popup_t = POP_TIME;
    } else if (ev & KEY_MINUS) {
        next_view();                           // листать экраны вручную
    } else if (ev & KEY_AL) {
        if (snooze_left) {
            // Если ждём повтора, кнопка его отменяет
            snooze_left = 0;
        } else {
            // Перебор будильников по кругу. Выключены оба, включён первый,
            // включён второй, включены оба. Два бита признаков считаем
            // одним числом от 0 до 3 и прибавляем единицу.
            u8 c = (u8)((a2en << 1) | a1en);
            c = (c + 1) & 3;
            a1en = c & 1;
            a2en = c >> 1;
        }
        popup = POP_ALARM;  popup_t = POP_TIME;
    }
}

// Действия раз в секунду
void ui_second(void)
{
    if (ring_src != RING_NONE) {
        // Сигнал начался, переходим в состояние звонка
        ui_state = ST_RING;
        return;
    }
    if (ui_state == ST_RING) {
        // Сигнал закончился, возвращаемся к показу времени
        ui_state = ST_SHOW;
        ui_view  = V_TIME;
        view_sec = 0;
    }
    if (ui_state == ST_MENU) {
        // Меню забыли, закрываем само
        if (++idle_s >= MENU_IDLE_S) menu_exit();
        return;
    }
    if (++view_sec >= view_len[ui_view]) next_view(); // время экрана вышло
}

// Нарисовать текущий пункт меню.
// Если vis равен нулю, изменяемое поле гасится, так получается мигание.
static void render_menu(u8 vis)
{
    u8 fmt = menu[ui_item].fmt;
    u8 v   = *menu[ui_item].val;
    // Какую половину индикатора гасить при мигании
    u8 blank_lo = 0, blank_hi = 0;

    switch (fmt) {
    case F_TIME_H:
    case F_TIME_M:
        show_hm(hh, mm, 0);
        disp[1] |= S_DP;               // точка разделяет часы и минуты
        if (fmt == F_TIME_H) blank_lo = 1; else blank_hi = 1;
        break;
    case F_ALM_H:
    case F_ALM_M:
        // Номер будильника виден по точке, у первого она слева, у второго
        // справа
        if (menu[ui_item].aux == 1) { show_hm(a1h, a1m, 0); disp[0] |= S_DP; }
        else                        { show_hm(a2h, a2m, 0); disp[3] |= S_DP; }
        disp[1] |= S_DP;
        if (fmt == F_ALM_H) blank_lo = 1; else blank_hi = 1;
        break;
    case F_DATE_D:
    case F_DATE_M:
        put2(0, day, 0);
        put2(2, mon, 0);
        disp[1] |= S_DP;
        if (fmt == F_DATE_D) blank_lo = 1; else blank_hi = 1;
        break;
    case F_NUM2:
        disp[0] = menu[ui_item].l0;
        disp[1] = menu[ui_item].l1;
        put2(2, v, 0);
        blank_hi = 1;
        break;
    case F_CHOICE:
        disp[0] = menu[ui_item].l0;
        disp[1] = menu[ui_item].l1;
        // Номер варианта равен номеру первого варианта плюс значение 0 или 1
        disp[2] = opt7[menu[ui_item].aux + v][0];
        disp[3] = opt7[menu[ui_item].aux + v][1];
        blank_hi = 1;
        break;
    case F_TIMER:
        disp[0] = S_t;
        if (v == 0) {
            // Таймер выключен, toFF
            disp[1] = S_o; disp[2] = S_F; disp[3] = S_F;
        } else {
            // Переводим шаги в минуты
            u8 m = v * 15;
            disp[1] = (m >= 100) ? dig7[m / 100] : S_BL;
            put2(2, m % 100, 0);
        }
        if (!vis) { disp[1] = S_BL; blank_hi = 1; }
        break;
    }
    if (!vis) {
        // Гасим сегменты нужной половины, но точку оставляем
        if (blank_lo) { disp[0] &= S_DP; disp[1] &= S_DP; }
        if (blank_hi) { disp[2] &= S_DP; disp[3] &= S_DP; }
    }
}

// Экран температуры, например 23°C
static void render_temp(void)
{
    put2(0, dht_t, 1);
    disp[2] = S_DEG;
    disp[3] = S_C;
}

// Подготовить картинку для индикатора. Вызывается каждые 10 мс.
void ui_render(void)
{
    u8 phase = systick_phase();        // половина секунды, нужна для мигания
    u8 i;

    disp[0] = disp[1] = disp[2] = disp[3] = S_BL;

    if (ui_state == ST_RING || ring_src != RING_NONE) {
        // Звучит сигнал, индикатор мигает
        if (ring_src == RING_TIMER) {
            disp[0] = S_E; disp[1] = S_n; disp[2] = S_d;   // надпись End
        } else {
            show_hm(hh, mm, fmt12);
            disp[1] |= S_DP;
        }
        if (!phase) disp[0] = disp[1] = disp[2] = disp[3] = S_BL;
    } else if (ui_state == ST_MENU) {
        render_menu(phase || key_vis);
    } else if (popup == POP_BRIGHT) {
        // Например br 4
        disp[0] = S_b; disp[1] = S_r; disp[3] = dig7[bright_lvl + 1];
    } else if (popup == POP_ALARM) {
        // Надпись AL и номера включённых будильников, чёрточка значит
        // выключен
        disp[0] = S_A; disp[1] = S_L;
        disp[2] = a1en ? dig7[1] : S_MI;
        disp[3] = a2en ? dig7[2] : S_MI;
    } else {
        switch (ui_view) {
        case V_TIME:
            show_hm(hh, mm, fmt12);
            // Разделитель мигает раз в секунду
            if (phase) disp[1] |= S_DP;
            break;
        case V_DATE:
            put2(0, day, 0);
            put2(2, mon, 0);
            disp[1] |= S_DP;
            break;
        case V_TEMP:
            render_temp();
            break;
        default:                            // влажность, например 45rH
            put2(0, dht_h, 1);
            disp[2] = S_r; disp[3] = S_H;
            break;
        }
    }

    // У индикатора общий анод, сегмент горит от нуля, поэтому инвертируем
    for (i = 0; i < 4; i++)
        seg_buf[i] = (u8)~disp[i];

    // Передаём прерыванию выбранную яркость
    bright_on = bright_tab[bright_lvl];

    // Светодиод будильника горит, когда включён хотя бы один будильник,
    // и мигает, когда ждём повтора. Светодиод таймера горит, пока идёт
    // отсчёт.
    LED_ALARM = !((a1en || a2en || snooze_left) && (phase || !snooze_left));
    LED_TIMER = !(tmr_left != 0);
}
