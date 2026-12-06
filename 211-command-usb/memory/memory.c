#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include "pico/stdlib.h"
#include "hardware/regs/addressmap.h"
#include "command.h"
#include "device.h"

/* main объявлен в main.c, заголовка у него нет */
int main(void);

/* ---------- символы линкера для mem_info ---------- */
extern char __flash_binary_start;
extern char __flash_binary_end;
extern char __boot2_start__;
extern char __boot2_end__;
extern char __etext;
extern char __data_start__;
extern char __data_end__;
extern char __bss_start__;
extern char __bss_end__;
extern char __HeapLimit;
extern char __StackTop;

#ifndef ROM_END
#define ROM_END (ROM_BASE + 0x4000)
#endif

/* ---------- переменные для fw_info ---------- */
uint32_t data_variable = 100;
uint32_t bss_variable;


/* ====================== mem_info ====================== */

static void row(const char *name, uintptr_t start, uintptr_t end)
{
    printf("%-10s 0x%08x 0x%08x %8u\n",
           name, (unsigned)start, (unsigned)end, (unsigned)(end - start));
}


void mem_info(void)
{
    printf("area       start      end        size\n");

    row("flash", XIP_BASE, XIP_BASE + PICO_FLASH_SIZE_BYTES);
    row("sram",  SRAM_BASE, SRAM_END);
    row("rom",   ROM_BASE,  ROM_END);

    uintptr_t image_start = (uintptr_t)&__flash_binary_start;
    uintptr_t image_end   = (uintptr_t)&__flash_binary_end;
    row("image", image_start, image_end);
    row("free",  image_end, XIP_BASE + PICO_FLASH_SIZE_BYTES);

    uintptr_t boot2_start = (uintptr_t)&__boot2_start__;
    uintptr_t boot2_end   = (uintptr_t)&__boot2_end__;
    row("boot2", boot2_start, boot2_end);

    uintptr_t text_start = boot2_end;
    uintptr_t text_end   = (uintptr_t)&__etext;
    row("text", text_start, text_end);

    uintptr_t data_ram_start = (uintptr_t)&__data_start__;
    uintptr_t data_ram_end   = (uintptr_t)&__data_end__;
    uintptr_t data_size      = data_ram_end - data_ram_start;
    row("data flash", text_end,       text_end + data_size);
    row("data ram",   data_ram_start, data_ram_end);

    uintptr_t bss_start = (uintptr_t)&__bss_start__;
    uintptr_t bss_end   = (uintptr_t)&__bss_end__;
    row("bss", bss_start, bss_end);

    uintptr_t heap_end = (uintptr_t)&__HeapLimit;
    row("heap", bss_end, heap_end);

    uintptr_t stack_top    = (uintptr_t)&__StackTop;
    uintptr_t stack_bottom = stack_top - 2048;
    row("stack", stack_bottom, stack_top);

    uintptr_t boot2_size = boot2_end - boot2_start;
    uintptr_t text_size  = text_end  - text_start;
    uintptr_t bss_size   = bss_end   - bss_start;
    uintptr_t heap_size  = heap_end  - bss_end;
    uintptr_t stack_size = stack_top - stack_bottom;

    uintptr_t flash_image = boot2_size + text_size + data_size;
    uintptr_t flash_free  = PICO_FLASH_SIZE_BYTES - flash_image;
    uintptr_t ram_used    = data_size + bss_size;

    printf("total\n");
    printf("  %-12s%8u = boot2 %u + text %u + data %u\n",
           "flash image", (unsigned)flash_image,
           (unsigned)boot2_size, (unsigned)text_size, (unsigned)data_size);
    printf("  %-12s%8u of %u\n",
           "flash free", (unsigned)flash_free, (unsigned)PICO_FLASH_SIZE_BYTES);
    printf("  %-12s%8u = data %u + bss %u\n",
           "ram used", (unsigned)ram_used,
           (unsigned)data_size, (unsigned)bss_size);
    printf("  %-12s%8u for heap and %u for stack\n",
           "ram free", (unsigned)heap_size, (unsigned)stack_size);
}


/* ====================== fw_info ====================== */

static void print_code(const char *name, uintptr_t raw)
{
    uintptr_t addr = raw & ~1u;
    uint16_t code = *(uint16_t *)addr;

    printf("%-16s 0x%08x  0x%04x\n",
           name, (unsigned)raw, (unsigned)code);
}


void fw_info(void)
{
    data_variable++;
    bss_variable++;

    printf("object          address     value\n");

    /* маска & ~1u — у каждого адреса функции отдельно */
    uintptr_t main_addr    = (uintptr_t)main    & ~1u;
    uintptr_t fw_info_addr = (uintptr_t)fw_info & ~1u;

    uint16_t main_code    = *(uint16_t *)main_addr;
    uint16_t fw_info_code = *(uint16_t *)fw_info_addr;

    printf("%-16s 0x%08x  0x%04x\n",
           "main",    (unsigned)(uintptr_t)main,    (unsigned)main_code);
    printf("%-16s 0x%08x  0x%04x\n",
           "fw_info", (unsigned)(uintptr_t)fw_info, (unsigned)fw_info_code);

    printf("%-16s 0x%08x\n",
           "commands", (unsigned)(uintptr_t)commands);

    for (uint i = 0; i < command_count; i++)
    {
        printf("- %-14s 0x%08x\n",
               commands[i].name,
               (unsigned)(uintptr_t)commands[i].handler);
    }

    printf("%-16s 0x%08x  %s\n",
           "DEVICE_PROJECT",
           (unsigned)(uintptr_t)DEVICE_PROJECT,
           DEVICE_PROJECT);

    printf("%-16s 0x%08x  %s\n",
           "DEVICE_BOARD",
           (unsigned)(uintptr_t)DEVICE_BOARD,
           DEVICE_BOARD);

    printf("%-16s 0x%08x  %u\n",
           "data_variable",
           (unsigned)(uintptr_t)&data_variable,
           (unsigned)data_variable);

    printf("%-16s 0x%08x  %u\n",
           "bss_variable",
           (unsigned)(uintptr_t)&bss_variable,
           (unsigned)bss_variable);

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

    free(heap_variable);
}