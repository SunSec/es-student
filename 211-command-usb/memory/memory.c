#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include "pico/stdlib.h"
#include "command.h"
#include "device.h"

/* main объявлен в main.c, заголовка у него нет */
int main(void);

/* .data: есть начальное значение, хранится во флеше и копируется в ОЗУ */
uint32_t data_variable = 100;

/* .bss: начального значения нет, в образе не занимает байт */
uint32_t bss_variable;


static void print_code(const char *name, uintptr_t raw)
{
    /* младший разряд — признак Thumb, для чтения его надо сбросить */
    uintptr_t addr = raw & ~1u;
    uint16_t code = *(uint16_t *)addr;

    printf("%-16s 0x%08x  0x%04x\n",
           name, (unsigned)raw, (unsigned)code);
}


void fw_info(void)
{
    /* при каждом вызове обе переменные растут на единицу */
    data_variable++;
    bss_variable++;

    printf("object          address     value\n");

    /* адрес с признаком Thumb и первые два байта по сброшенному адресу */
    print_code("main",    (uintptr_t)main);
    print_code("fw_info", (uintptr_t)fw_info);

    /* адрес массива команд */
    printf("%-16s 0x%08x\n",
           "commands", (unsigned)(uintptr_t)commands);

    /* имя команды и адрес обработчика */
    for (uint i = 0; i < command_count; i++)
    {
        printf("- %-14s 0x%08x\n",
               commands[i].name,
               (unsigned)(uintptr_t)commands[i].handler);
    }

    /* строки паспорта из device.h: имя строки уже адрес */
    printf("%-16s 0x%08x  %s\n",
           "DEVICE_PROJECT",
           (unsigned)(uintptr_t)DEVICE_PROJECT,
           DEVICE_PROJECT);

    printf("%-16s 0x%08x  %s\n",
           "DEVICE_BOARD",
           (unsigned)(uintptr_t)DEVICE_BOARD,
           DEVICE_BOARD);

    /* .data и .bss */
    printf("%-16s 0x%08x  %u\n",
           "data_variable",
           (unsigned)(uintptr_t)&data_variable,
           (unsigned)data_variable);

    printf("%-16s 0x%08x  %u\n",
           "bss_variable",
           (unsigned)(uintptr_t)&bss_variable,
           (unsigned)bss_variable);

    /* стек и куча */
    uint32_t stack_variable = 1946;
    uint32_t *heap_variable = malloc(sizeof(uint32_t));

    if (heap_variable != NULL)
    {
        *heap_variable = 1951;
    }

    printf("%-16s 0x%08x  %u\n",
           "stack_variable",
           (unsigned)(uintptr_t)&stack_variable,
           (unsigned)stack_variable);

    if (heap_variable != NULL)
    {
        /* печатаем адрес блока, а не адрес указателя */
        printf("%-16s 0x%08x  %u\n",
               "heap_variable",
               (unsigned)(uintptr_t)heap_variable,
               (unsigned)*heap_variable);
    }
    else
    {
        printf("%-16s 0x%08x  NULL\n",
               "heap_variable", 0u);
    }

    /* блок нужно вернуть куче */
    free(heap_variable);
}