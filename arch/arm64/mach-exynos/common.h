/*
 * Copyright (c) 2011 Samsung Electronics Co., Ltd.
 *		http://www.samsung.com
 *
 * Common Header for EXYNOS machines
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#ifndef __ARCH_ARM_MACH_EXYNOS_COMMON_H
#define __ARCH_ARM_MACH_EXYNOS_COMMON_H

#include <linux/of.h>

void mct_init(void __iomem *base, int irq_g0, int irq_l0, int irq_l1);
extern unsigned long xxti_f, xusbxti_f;

struct map_desc;
void exynos_init_io(struct map_desc *mach_desc, int size);
void exynos_restart(char mode, const char *cmd);
void exynos_init_irq(void);

void exynos_firmware_init(void);

void exynos_set_timer_source(u8 channels);

#ifdef CONFIG_PM_GENERIC_DOMAINS
int exynos_pm_late_initcall(void);
#else
static inline int exynos_pm_late_initcall(void) { return 0; }
#endif

int exynos_pmu_init(void);

struct device_node;
void combiner_init(void __iomem *combiner_base, struct device_node *np,
			unsigned int max_nr, int irq_base);

extern struct smp_operations exynos_smp_ops;
extern void exynos_cpu_die(unsigned int cpu);

/* NOTE(arm64): the port dropped these two from common.h, yet common.c
 * still defines `struct exynos_cpu_power_ops exynos_cpu;` exactly as the
 * arm32 tree does, and pmu-exynos5433.c / pm.c fill it in. */
struct exynos_cpu_power_ops {
	int (*power_up)(unsigned int cpu);
	unsigned int (*power_state)(unsigned int cpu);
	int (*power_down)(unsigned int cpu);
	int (*cluster_down)(unsigned int cpu);
	unsigned int (*cluster_state)(unsigned int cpu);
	bool (*is_last_core)(void);
};
extern struct exynos_cpu_power_ops exynos_cpu;

extern void set_boot_flag(unsigned int cpu, unsigned int mode);
extern void clear_boot_flag(unsigned int cpu, unsigned int mode);
extern void cci_snoop_disable(unsigned int sif);

/* NOTE(arm64): all four are defined in arch/arm64/mach-exynos/common.c
 * and used by mach-universal5433.c. The arm32 common.h declares them;
 * the arm64 one did not. */
extern void exynos5_restart(char mode, const char *cmd);
extern void exynos_init_late(void);

#endif /* __ARCH_ARM_MACH_EXYNOS_COMMON_H */
