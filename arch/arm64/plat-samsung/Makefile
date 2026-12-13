# arch/arm/plat-samsung/Makefile
#
# Copyright 2009 Simtec Electronics
#
# Licensed under GPLv2

obj-y				:=
obj-m				:=
obj-n				:= dummy.o
obj-				:=

# Objects we always build independent of SoC choice

obj-y				+= init.o cpu.o

# NOTE(arm64): samsung_dmadev_get_ops() is referenced from
# include/linux/dma/dma-pl330.h via samsung_dma_get_ops(), used by
# spi-s3c64xx and by sound/soc/samsung/dma.c.  It is defined in
# arch/arm/plat-samsung/dma-ops.c, which had never been ported here, so
# vmlinux failed to link with 'undefined reference to
# samsung_dmadev_get_ops'.  mach/dma.h is byte-identical between the two
# arches, so the file is a straight copy.
obj-$(CONFIG_SAMSUNG_DMADEV)   += dma-ops.o

# NOTE(arm64): s3c_irq_wake / s3c_irqext_wake / s3c_pm_init are declared in
# plat/pm.h and called from mach-exynos/common.c but were only ever defined in
# arch/arm/plat-samsung/{pm.c,s5p-irq-pm.c}, neither of which exists here.
obj-$(CONFIG_S5P_PM)           += pm-irq.o

# NOTE(arm64): s3c_cpu_resume / firmware_ops / arch_send_wakeup_ipi_mask are
# arm32 suspend-path symbols with no AArch64 counterpart.  See sleep-arm64.c.
obj-$(CONFIG_SUSPEND)          += sleep-arm64.o
