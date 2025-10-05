/*
 * QEMU Allwinner D1 SoC Machine (Simplified)
 *
 * Copyright (c) 2024
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2 or later, as published by the Free Software Foundation.
 */

#include "qemu/osdep.h"
#include "qemu/units.h"
#include "qemu/error-report.h"
#include "qapi/error.h"
#include "hw/boards.h"
#include "hw/loader.h"
#include "hw/sysbus.h"
#include "hw/qdev-properties.h"
#include "hw/char/serial.h"
#include "hw/char/serial-mm.h"
#include "target/riscv/cpu.h"
#include "hw/riscv/riscv_hart.h"
#include "hw/riscv/allwinner_d1.h"
#include "hw/riscv/boot.h"
#include "hw/intc/riscv_aclint.h"
#include "hw/intc/sifive_plic.h"
#include "chardev/char.h"
#include "system/device_tree.h"
#include "system/system.h"

#include <libfdt.h>

static const MemMapEntry allwinner_d1_memmap[] = {
    [ALLWINNER_D1_MROM] =   {     0x1000,    0x10000 },
    [ALLWINNER_D1_UART0] =  { 0x02500000,      0x400 },
    [ALLWINNER_D1_CLINT] =  { 0x14000000,    0x10000 },
    [ALLWINNER_D1_PLIC] =   { 0x10000000,  0x4000000 },
    [ALLWINNER_D1_DRAM] =   { 0x40000000,        0x0 },
};


static void create_fdt(AllwinnerD1State *s, MachineState *machine)
{
    MachineState *ms = MACHINE(s);
    void *fdt;
    int cpu;

    fdt = machine->fdt = create_device_tree(&s->fdt_size);
    if (!fdt) {
        error_report("create_device_tree() failed");
        exit(1);
    }

    /* Root node properties */
    qemu_fdt_setprop_string(fdt, "/", "model", "MangoPi MQ Pro");
    qemu_fdt_setprop_string(fdt, "/", "compatible", "allwinner,sun20i-d1");
    qemu_fdt_setprop_cell(fdt, "/", "#address-cells", 2);
    qemu_fdt_setprop_cell(fdt, "/", "#size-cells", 2);

    /* CPU node - XuanTie C906 RISC-V */
    qemu_fdt_add_subnode(fdt, "/cpus");
    qemu_fdt_setprop_cell(fdt, "/cpus", "#address-cells", 1);
    qemu_fdt_setprop_cell(fdt, "/cpus", "#size-cells", 0);
    qemu_fdt_setprop_cell(fdt, "/cpus", "timebase-frequency", 1000000);

    for (cpu = 0; cpu < 1; cpu++) {
        char *nodename = g_strdup_printf("/cpus/cpu@%d", cpu);
        qemu_fdt_add_subnode(fdt, nodename);
        qemu_fdt_setprop_string(fdt, nodename, "device_type", "cpu");
        qemu_fdt_setprop_string(fdt, nodename, "status", "okay");
        qemu_fdt_setprop_string(fdt, nodename, "compatible", "thead,c906");
        qemu_fdt_setprop_cell(fdt, nodename, "reg", cpu);
        qemu_fdt_setprop_string(fdt, nodename, "mmu-type", "riscv,sv39");
        qemu_fdt_setprop_string(fdt, nodename, "riscv,isa", "rv64imafdc");
        qemu_fdt_setprop_cell(fdt, nodename, "clock-frequency", 1000000000);
        g_free(nodename);
    }

    /* Memory node */
    qemu_fdt_add_subnode(fdt, "/memory@40000000");
    qemu_fdt_setprop_string(fdt, "/memory@40000000", "device_type", "memory");
    qemu_fdt_setprop_string(fdt, "/memory@40000000", "compatible", "qemu,ram");
    qemu_fdt_setprop_cells(fdt, "/memory@40000000", "reg",
                           0x0, allwinner_d1_memmap[ALLWINNER_D1_DRAM].base,
                           ms->ram_size >> 32, ms->ram_size);

    /* CLINT node */
    qemu_fdt_add_subnode(fdt, "/clint@14000000");
    qemu_fdt_setprop_string(fdt, "/clint@14000000", "compatible", "riscv,clint0");
    qemu_fdt_setprop_cell(fdt, "/clint@14000000", "reg", 0x1);
    qemu_fdt_setprop_cell(fdt, "/clint@14000000", "reg", 0x4000000);
    qemu_fdt_setprop_cell(fdt, "/clint@14000000", "reg", 0x0);
    qemu_fdt_setprop_cell(fdt, "/clint@14000000", "reg", 0x10000);

    /* PLIC node */
    qemu_fdt_add_subnode(fdt, "/plic@10000000");
    qemu_fdt_setprop_string(fdt, "/plic@10000000", "compatible", "riscv,plic0");
    qemu_fdt_setprop_cell(fdt, "/plic@10000000", "reg", 0x1);
    qemu_fdt_setprop_cell(fdt, "/plic@10000000", "reg", 0x0000000);
    qemu_fdt_setprop_cell(fdt, "/plic@10000000", "reg", 0x0);
    qemu_fdt_setprop_cell(fdt, "/plic@10000000", "reg", 0x4000000);
    qemu_fdt_setprop_cell(fdt, "/plic@10000000", "#interrupt-cells", 1);
    qemu_fdt_setprop(fdt, "/plic@10000000", "interrupt-controller", NULL, 0);
    qemu_fdt_setprop_cell(fdt, "/plic@10000000", "riscv,max-priority", 7);
    qemu_fdt_setprop_cell(fdt, "/plic@10000000", "riscv,num-interrupts", 127);

    /* UART0 node (console) */
    qemu_fdt_add_subnode(fdt, "/uart@02500000");
    qemu_fdt_setprop_string(fdt, "/uart@02500000", "compatible", "ns16550a");
    qemu_fdt_setprop_cells(fdt, "/uart@02500000", "reg",
                           0x0, allwinner_d1_memmap[ALLWINNER_D1_UART0].base,
                           0x0, 0x400);
    qemu_fdt_setprop_cell(fdt, "/uart@02500000", "interrupts", 3);
    qemu_fdt_setprop_cell(fdt, "/uart@02500000", "clock-frequency", 24000000);
    qemu_fdt_setprop_string(fdt, "/uart@02500000", "status", "okay");


    /* SoC */
    qemu_fdt_add_subnode(fdt, "/soc");
    qemu_fdt_setprop_string(fdt, "/soc", "compatible", "simple-bus");
    qemu_fdt_setprop_cells(fdt, "/soc", "#address-cells", 2);
    qemu_fdt_setprop_cells(fdt, "/soc", "#size-cells", 2);
    qemu_fdt_setprop(fdt, "/soc", "ranges", NULL, 0);

    /* CLINT */
    qemu_fdt_add_subnode(fdt, "/soc/clint@14000000");
    qemu_fdt_setprop_string(fdt, "/soc/clint@14000000", "compatible", "riscv,clint0");
    qemu_fdt_setprop_cells(fdt, "/soc/clint@14000000", "reg",
                           0x0, allwinner_d1_memmap[ALLWINNER_D1_CLINT].base,
                           0x0, 0x10000);
    qemu_fdt_setprop_cells(fdt, "/soc/clint@14000000", "interrupts-extended",
                           0x0, 3, 0x0, 7);

    /* PLIC */
    qemu_fdt_add_subnode(fdt, "/soc/plic@10000000");
    qemu_fdt_setprop_string(fdt, "/soc/plic@10000000", "compatible", "riscv,plic0");
    qemu_fdt_setprop_cells(fdt, "/soc/plic@10000000", "reg",
                           0x0, allwinner_d1_memmap[ALLWINNER_D1_PLIC].base,
                           0x0, 0x4000000);
    qemu_fdt_setprop_string(fdt, "/soc/plic@10000000", "interrupt-controller", "");
    qemu_fdt_setprop_cells(fdt, "/soc/plic@10000000", "#interrupt-cells", 1);
    qemu_fdt_setprop_cells(fdt, "/soc/plic@10000000", "riscv,ndev", 127);
    qemu_fdt_setprop_cells(fdt, "/soc/plic@10000000", "interrupts-extended",
                           0x0, 9, 0x0, 11);

    /* UART0 */
    qemu_fdt_add_subnode(fdt, "/soc/serial@25000000");
    qemu_fdt_setprop_string(fdt, "/soc/serial@25000000", "compatible", "snps,dw-apb-uart");
    qemu_fdt_setprop_cells(fdt, "/soc/serial@25000000", "reg",
                           0x0, ALLWINNER_D1_DEV_UART0,
                           0x0, 0x400);
    qemu_fdt_setprop_cells(fdt, "/soc/serial@25000000", "interrupts", 3);
    qemu_fdt_setprop_string(fdt, "/soc/serial@25000000", "status", "okay");

    /* Chosen */
    qemu_fdt_add_subnode(fdt, "/chosen");
    qemu_fdt_setprop_string(fdt, "/chosen", "stdout-path", "serial0:115200n8");
    qemu_fdt_setprop_string(fdt, "/chosen", "bootargs", "console=ttyS0,115200 root=/dev/mmcblk0p1 rootwait");
}

static void allwinner_d1_init(MachineState *machine)
{
    const MemMapEntry *memmap = allwinner_d1_memmap;
    AllwinnerD1State *s = ALLWINNER_D1_MACHINE(machine);
    MemoryRegion *system_memory = get_system_memory();
    MemoryRegion *mask_rom = g_new(MemoryRegion, 1);
    target_ulong firmware_end_addr = memmap[ALLWINNER_D1_DRAM].base;
    hwaddr firmware_load_addr = memmap[ALLWINNER_D1_DRAM].base;
    target_ulong kernel_start_addr;
    uint64_t fdt_load_addr;
    uint64_t kernel_entry;
    char *soc_name;
    RISCVBootInfo boot_info;

    /* Initialize SoC */
    soc_name = g_strdup_printf("soc%d", 0);
    object_initialize_child(OBJECT(machine), soc_name, &s->soc[0],
                            TYPE_RISCV_HART_ARRAY);
    g_free(soc_name);
    object_property_set_str(OBJECT(&s->soc[0]), "cpu-type",
                            machine->cpu_type, &error_abort);
    object_property_set_int(OBJECT(&s->soc[0]), "hartid-base",
                            0, &error_abort);
    object_property_set_int(OBJECT(&s->soc[0]), "num-harts",
                            1, &error_abort);
    sysbus_realize(SYS_BUS_DEVICE(&s->soc[0]), &error_fatal);

    /* register system main memory (actual RAM) - copied from spike machine */
    memory_region_add_subregion(system_memory, memmap[ALLWINNER_D1_DRAM].base, machine->ram);
    
    /* Initialize machine ROM at 0x1000 (where reset vector points) */
    memory_region_init_rom(mask_rom, NULL, "riscv.allwinner.d1.mrom",
                           memmap[ALLWINNER_D1_MROM].size, &error_fatal);
    memory_region_add_subregion(system_memory, memmap[ALLWINNER_D1_MROM].base, mask_rom);

    /* Create device tree */
    create_fdt(s, machine);

    /* Load kernel */
    riscv_boot_info_init(&boot_info, &s->soc[0]);
    if (machine->kernel_filename) {
        kernel_start_addr = riscv_calc_kernel_start_addr(&boot_info,
                                                         firmware_end_addr);

        riscv_load_kernel(machine, &boot_info, kernel_start_addr,
                          true, NULL);
        kernel_entry = boot_info.image_low_addr;
    } else {
        kernel_entry = 0;
    }

    fdt_load_addr = riscv_compute_fdt_addr(memmap[ALLWINNER_D1_DRAM].base,
                                           memmap[ALLWINNER_D1_DRAM].size,
                                           machine, &boot_info);
    riscv_load_fdt(fdt_load_addr, machine->fdt);

    /* load the reset vector */
    riscv_setup_rom_reset_vec(machine, &s->soc[0], firmware_load_addr,
                              memmap[ALLWINNER_D1_MROM].base,
                              memmap[ALLWINNER_D1_MROM].size, kernel_entry,
                              fdt_load_addr);

    /* Initialize UART0 - simple serial device */
    serial_mm_init(system_memory, memmap[ALLWINNER_D1_UART0].base, 0,
                   NULL, 115200, serial_hd(0), DEVICE_LITTLE_ENDIAN);
}

static void allwinner_d1_machine_instance_init(Object *obj)
{
    /* Initialize machine state */
}

static void allwinner_d1_machine_class_init(ObjectClass *oc, const void *data)
{
    printf("DEBUG: allwinner_d1_machine_class_init called!\n");
    fflush(stdout);
    MachineClass *mc = MACHINE_CLASS(oc);

    mc->desc = "Allwinner D1 SoC (MangoPi MQ Pro)";
    mc->init = allwinner_d1_init;
    mc->max_cpus = ALLWINNER_D1_CPUS_MAX;
    mc->default_cpus = 1;
    mc->default_cpu_type = TYPE_RISCV_CPU_BASE64;
    mc->default_ram_id = "allwinner.d1.ram.unique";
    mc->default_ram_size = 0x20000000; /* 512MB as per MangoPi MQ Pro specs */
}

static const TypeInfo allwinner_d1_machine_typeinfo = {
    .name       = MACHINE_TYPE_NAME("allwinner-d1"),
    .parent     = TYPE_MACHINE,
    .class_init = allwinner_d1_machine_class_init,
    .instance_init = allwinner_d1_machine_instance_init,
    .instance_size = sizeof(AllwinnerD1State),
};

static void allwinner_d1_machine_register_types(void)
{
    printf("DEBUG: allwinner_d1_machine_register_types called!\n");
    fflush(stdout);
    type_register_static(&allwinner_d1_machine_typeinfo);
}

type_init(allwinner_d1_machine_register_types)
