#include "stdio.h"                      // ради printf()
#include "stdint.h"                     // ради uintptr_t
#include "hardware/regs/addressmap.h"   // XIP_BASE, SRAM_BASE/SRAM_END, ROM_BASE
#include "pico/stdlib.h"                // PICO_FLASH_SIZE_BYTES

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

/* В некоторых версиях pico-sdk в addressmap.h нет ROM_END.
   Boot ROM RP2040 занимает 16 KiB от ROM_BASE. */
#ifndef ROM_END
#define ROM_END (ROM_BASE + 0x4000)
#endif


static void row(const char *name, uintptr_t start, uintptr_t end)
{
    printf("%-10s 0x%08x 0x%08x %8u\n",
           name, (unsigned)start, (unsigned)end, (unsigned)(end - start));
}


void mem_info(void)
{
    printf("area       start      end        size\n");

    /* ---------- физические банки МК ---------- */
    row("flash", XIP_BASE, XIP_BASE + PICO_FLASH_SIZE_BYTES);
    row("sram",  SRAM_BASE, SRAM_END);
    row("rom",   ROM_BASE,  ROM_END);

    /* ---------- образ прошивки во флеше ---------- */
    uintptr_t image_start = (uintptr_t)&__flash_binary_start;
    uintptr_t image_end   = (uintptr_t)&__flash_binary_end;
    row("image", image_start, image_end);
    row("free",  image_end, XIP_BASE + PICO_FLASH_SIZE_BYTES);

    /* ---------- секции образа ---------- */
    uintptr_t boot2_start = (uintptr_t)&__boot2_start__;
    uintptr_t boot2_end   = (uintptr_t)&__boot2_end__;
    row("boot2", boot2_start, boot2_end);

    uintptr_t text_start = boot2_end;
    uintptr_t text_end   = (uintptr_t)&__etext;        // == LOADADDR(.data)
    row("text", text_start, text_end);

    /* .data: два адреса — хранение во флеше и работа в ОЗУ */
    uintptr_t data_ram_start = (uintptr_t)&__data_start__;
    uintptr_t data_ram_end   = (uintptr_t)&__data_end__;
    uintptr_t data_size      = data_ram_end - data_ram_start;
    row("data flash", text_end,       text_end + data_size);
    row("data ram",   data_ram_start, data_ram_end);

    /* .bss */
    uintptr_t bss_start = (uintptr_t)&__bss_start__;
    uintptr_t bss_end   = (uintptr_t)&__bss_end__;
    row("bss", bss_start, bss_end);

    /* куча */
    uintptr_t heap_end = (uintptr_t)&__HeapLimit;
    row("heap", bss_end, heap_end);

    /* стек: ровно 2 КБ, вершина = конец SCRATCH_Y = __StackTop */
    uintptr_t stack_top    = (uintptr_t)&__StackTop;
    uintptr_t stack_bottom = stack_top - 2048;
    row("stack", stack_bottom, stack_top);

    /* ---------- итог ---------- */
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