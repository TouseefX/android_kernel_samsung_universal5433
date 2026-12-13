/*
 * SAMSUNG EXYNOS5433 Flattened Device Tree enabled machine
 *
 * Copyright (c) 2014 Samsung Electronics Co., Ltd.
 *		http://www.samsung.com
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
*/

#include <linux/of_platform.h>
#include <linux/of_fdt.h>
#include <linux/memblock.h>
#include <linux/io.h>
#include <linux/clocksource.h>
#include <linux/exynos_ion.h>

#include <asm/mach/arch.h>
#include <mach/regs-pmu.h>

#include <plat/cpu.h>
#include <plat/mfc.h>

#include <linux/sec_debug.h>

#include "common.h"
/* for mipi-lli reserve */
#ifdef CONFIG_MIPI_LLI
#include <linux/mipi-lli.h>
#endif

static void __init universal5433_dt_map_io(void)
{
	exynos_init_io(NULL, 0);
#ifdef CONFIG_SEC_DEBUG
	sec_debug_init();
#endif
}

static void __init universal5433_dt_init_early(void)
{
#ifdef CONFIG_SEC_DEBUG
	sec_debug_magic_init();
#endif
}

static void __init universal5433_dt_machine_init(void)
{
	of_platform_populate(NULL, of_default_bus_match_table, NULL, NULL);
}

static char const *universal5433_dt_compat[] __initdata = {
	"samsung,exynos5433",
	NULL
};

static void __init universal5433_reserve(void)
{
#ifdef CONFIG_MIPI_LLI
	/* mipi-lli */
	lli_phys_addr = memblock_alloc_base(MIPI_LLI_RESERVE_SIZE,
			MIPI_LLI_RESERVE_SIZE, MEMBLOCK_ALLOC_ANYWHERE);
	pr_info("memblock_reserve: [%#08lx-%#08lx] for mipi-lli\n",
			(unsigned long)lli_phys_addr,
			(unsigned long)lli_phys_addr + MIPI_LLI_RESERVE_SIZE);
#endif
	init_exynos_ion_contig_heap();
#if defined(CONFIG_SEC_DEBUG) && defined(CONFIG_SPARSEMEM)
	sec_debug_memblock_reserve();
#endif
}
DT_MACHINE_START(UNIVERSAL5433, "UNIVERSAL5433")
	/* arm64 is DT-only: arch/arm64/kernel/setup.c never calls init_irq
	 * or init_time -- the irqchip and clocksource come from the DT. The
	 * arm32 machine descriptor set them here, but on arm64 they are dead
	 * pointers, and neither exynos5_init_irq() nor exynos_init_time()
	 * exists in the arm64 tree. */
	/* NOTE(arm64): arm32 filled this with exynos_smp_ops from platsmp.c
	 * (smp_init_cpus / prepare_cpus / boot_secondary / cpu_die).  None of
	 * that exists in the arm64 tree, and none of it is wanted: on AArch64
	 * secondary CPUs are brought up through PSCI, which the ported device
	 * tree already says for every cpu node --
	 *     enable-method = "psci";
	 * arch/arm64/kernel/smp.c falls back to set_smp_ops_by_method() on the
	 * DT when the machine descriptor supplies nothing, so leaving .smp
	 * empty selects the PSCI path.  Setting it to a non-existent
	 * exynos_smp_ops gave 'undefined reference to exynos_smp_ops' with no
	 * possible definition.
	 */
	.map_io		= universal5433_dt_map_io,
	.init_early	= universal5433_dt_init_early,
	.init_machine	= universal5433_dt_machine_init,
	.init_late	= exynos_init_late,
	.dt_compat	= universal5433_dt_compat,
	.restart        = exynos5_restart,
	.reserve	= universal5433_reserve,
MACHINE_END
