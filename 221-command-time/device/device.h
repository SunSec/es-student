#pragma once

#include <stdint.h>

/* имя устройства, версия прошивки */
#define DEVICE_NAME "es-led-module"
#define FIRMWARE_VERSION "1.1.0"

/* название проекта и ссылка на репозиторий курса */
#define DEVICE_PROJECT "221-command-time"
#define DEVICE_REPO "https://github.com/<ваш логин>/es-student"

/* запасное значение DEVICE_BOARD на случай сборки без определения компилятора */
#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif

/* паспорт прибора как структура в памяти */
struct info_t
{
    uint32_t version;   /* 4 байта, строгое выравнивание — первым */
    char     name[13];  /* 13 байт, выравнивание 1 */
    uint8_t  revision;  /* 1 байт, выравнивание 1 — в хвост */
};

/* переменная живёт в device.c, наружу выставлена через extern */
extern struct info_t device_card;

void device_info(void);
void dev_info(void);