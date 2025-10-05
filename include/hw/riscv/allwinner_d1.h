/*
 * Allwinner D1 SoC machine interface
 *
 * Copyright (c) 2024
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2 or later, as published by the Free Software Foundation.
 */

#ifndef HW_RISCV_ALLWINNER_D1_H
#define HW_RISCV_ALLWINNER_D1_H

#include "hw/boards.h"
#include "hw/riscv/riscv_hart.h"
#include "hw/sysbus.h"

#define ALLWINNER_D1_CPUS_MAX 1
#define ALLWINNER_D1_SOCKETS_MAX 1

#define TYPE_ALLWINNER_D1_MACHINE MACHINE_TYPE_NAME("allwinner-d1")
typedef struct AllwinnerD1State AllwinnerD1State;
DECLARE_INSTANCE_CHECKER(AllwinnerD1State, ALLWINNER_D1_MACHINE,
                         TYPE_ALLWINNER_D1_MACHINE)

struct AllwinnerD1State {
    /*< private >*/
    MachineState parent;

    /*< public >*/
    RISCVHartArrayState soc[ALLWINNER_D1_SOCKETS_MAX];
    void *fdt;
    int fdt_size;
};

enum {
    ALLWINNER_D1_MROM,
    ALLWINNER_D1_UART0,
    ALLWINNER_D1_CLINT,
    ALLWINNER_D1_PLIC,
    ALLWINNER_D1_DRAM
};

/* D1 SoC Memory Map - Based on Allwinner D1 datasheet */
#define ALLWINNER_D1_DEV_UART0   0x02500000
#define ALLWINNER_D1_DEV_UART1   0x02500400
#define ALLWINNER_D1_DEV_UART2   0x02500800
#define ALLWINNER_D1_DEV_UART3   0x02500C00
#define ALLWINNER_D1_DEV_UART4   0x02501000
#define ALLWINNER_D1_DEV_UART5   0x02501400

/* D1 specific peripherals */
#define ALLWINNER_D1_DEV_CCU     0x02001000  /* Clock Control Unit */
#define ALLWINNER_D1_DEV_PIO     0x02000000  /* GPIO */
#define ALLWINNER_D1_DEV_TIMER   0x02050000  /* Timer */
#define ALLWINNER_D1_DEV_WDT     0x020500A0  /* Watchdog Timer */
#define ALLWINNER_D1_DEV_RTC     0x07000000  /* Real Time Clock */
#define ALLWINNER_D1_DEV_MMC0    0x04020000  /* SD/MMC Controller 0 */
#define ALLWINNER_D1_DEV_MMC1    0x04021000  /* SD/MMC Controller 1 */
#define ALLWINNER_D1_DEV_SPI0    0x04025000  /* SPI Controller 0 */
#define ALLWINNER_D1_DEV_SPI1    0x04026000  /* SPI Controller 1 */
#define ALLWINNER_D1_DEV_I2C0    0x02502000  /* I2C Controller 0 */
#define ALLWINNER_D1_DEV_I2C1    0x02502400  /* I2C Controller 1 */
#define ALLWINNER_D1_DEV_I2C2    0x02502800  /* I2C Controller 2 */
#define ALLWINNER_D1_DEV_I2C3    0x02502C00  /* I2C Controller 3 */
#define ALLWINNER_D1_DEV_USB0    0x05100000  /* USB Controller 0 */
#define ALLWINNER_D1_DEV_USB1    0x05200000  /* USB Controller 1 */
#define ALLWINNER_D1_DEV_EMAC    0x04500000  /* Ethernet MAC */
#define ALLWINNER_D1_DEV_CODEC   0x02030000  /* Audio Codec */
#define ALLWINNER_D1_DEV_I2S     0x02031000  /* I2S Audio */
#define ALLWINNER_D1_DEV_HDMI    0x055A0000  /* HDMI Controller */

#endif
