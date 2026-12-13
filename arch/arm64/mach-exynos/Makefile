# arch/arm64/mach-exynos/Makefile
#
# Built from the 5433 sources in arch/arm/mach-exynos, NOT from the 7420
# arm64 mach dir: 7420's arm64 copy of this directory is 7420-only and has no
# arm64 counterpart for pmu.c / cpuidle-exynos5433.c / asv-exynos5433.c.
# 5433 suspend uses pm-exynos5433.c, where 7420 uses exynos-powermode.c.

obj-y                          :=
obj-m                          :=
obj-n                          :=
obj-                           :=

obj-$(CONFIG_ARCH_EXYNOS)      += common.o

obj-$(CONFIG_SOC_EXYNOS5433)   += asv-exynos.o
obj-$(CONFIG_SOC_EXYNOS5433)   += asv-exynos5433.o asv-exynos5433_cal.o
obj-$(CONFIG_SOC_EXYNOS5433)   += pm_domains-exynos5433.o otp.o
obj-$(CONFIG_SOC_EXYNOS5433)   += pmu-exynos5433.o
obj-$(CONFIG_EXYNOS5433_BTS)   += bts-exynos5433.o
# NOTE(arm64): this read CONFIG_EXYNOS_SS, which is not a Kconfig symbol
# anywhere in the tree -- so exynos-ss.o was never built, while
# kernel/softirq.c and kernel/panic.c call exynos_ss_softirq() and
# exynos_ss_early_dump() unconditionally (their mach/exynos-ss.h no-op macros
# do not win in those TUs).  arch/arm gates it on CONFIG_EXYNOS_SNAPSHOT,
# which exists as a menuconfig.  Use the real symbol.
obj-$(CONFIG_EXYNOS_SNAPSHOT)  += exynos-ss.o

# NOTE(arm64): cpuidle.c is the EXYNOS5430 driver and cpuidle-exynos5433.c is
# the 5433 one.  Both define enable_mask_lock and log_en, so only one may be
# linked.  arch/arm/mach-exynos/Makefile already encodes that with a
# SOC_EXYNOS5430 / SOC_EXYNOS5433 ifeq pair; this tree had lost it and built
# both, which fails at link time with 'multiple definition of log_en'.
ifeq ($(CONFIG_SOC_EXYNOS5430),y)
obj-$(CONFIG_CPU_IDLE)         += cpuidle.o
endif

ifeq ($(CONFIG_SOC_EXYNOS5433),y)
obj-$(CONFIG_SUSPEND)          += pm-exynos5433.o
obj-$(CONFIG_CPU_IDLE)         += cpuidle-exynos5433.o cpuidle_profiler.o
obj-$(CONFIG_CAL_SYS_PWRDOWN)  += pmu_cal_sys_exynos5433.o
endif

obj-$(CONFIG_PM_RUNTIME)       += pm_domains.o

# QEMU virt machine descriptor -- CI smoke test only, never in a device
# defconfig.  See the file header for why it has to exist at all.
obj-$(CONFIG_QEMU_VIRT)        += mach-qemu-virt.o

obj-$(CONFIG_MACH_UNIVERSAL5433) += mach-universal5433.o

obj-$(CONFIG_MACH_UNIVERSAL5433) += cpu-ops-smc.o

# NOTE(arm64): arch/arm64/mach-exynos/exynos-smc.c defines exynos_smc(),
# exynos_smc_readsfr() and the SIP/OEM call logging, and nothing referenced it
# -- it was in no Makefile.  Four callers (common.c, cpu-ops-smc.c,
# cpuidle-exynos5433.c) plus mach/smc.h resolve against it.  The asm in
# arch/arm64/kernel/exynos-smc.S exports _exynos_smc, which is what this file
# calls internally; the two are complementary, not duplicates.
obj-$(CONFIG_ARCH_EXYNOS)      += exynos-smc.o

# NOTE(arm64): pmu_cal_sys.c is 14 lines and defines the two function
# pointers exynos_sys_powerdown_conf and exynos_central_sequencer_ctrl.  It was
# never copied across, so pmu_cal_sys_exynos5433.o assigned to undefined
# symbols.  Straight copy; mach/pmu.h is identical on both arches.
obj-$(CONFIG_CAL_SYS_PWRDOWN)  += pmu_cal_sys.o

# NOTE(arm64): exynos-pm.c defines exynos_lpa_exit(), which the cpuidle LPA
# paths call.  arch/arm gates it on CONFIG_CPU_IDLE; this Makefile had no line
# for it at all.
obj-$(CONFIG_CPU_IDLE)         += exynos-pm.o

# NOTE(arm64): setup-exynos5-mipiphy.c defines exynos5_csis_phy_enable() and
# exynos5_dism_phy_enable(), the only definitions in the tree (the arm32 copy
# under arch/arm is not built for arm64).  Without it the vmlinux link fails
# with five undefined references from the CSI and Decon MIPI-DSI drivers.
# Ported to ioremap because it used the S5P_VA_SYSREG_* static mappings that
# arm64 never installs.
obj-$(CONFIG_SOC_EXYNOS5433)   += setup-exynos5-mipiphy.o

# NOTE(arm64): drm_gsc_enable_locked() -- see the header of secmem-arm64.c.
# The arm32 definition is a return 0 under CONFIG_SOC_EXYNOS5433, which is set
# here, so this is behaviour-identical; s5p_mfc.c references it four times.
obj-$(CONFIG_SOC_EXYNOS5433)   += secmem-arm64.o

# NOTE(arm64): the FIMC-IS clock/power callbacks.  fimc-is-dt.c installs nine
# of them into exynos_platform_fimc_is->{clk_cfg,clk_on,clk_off,print_*} and
# the sensor DT parser installs six more; fimc-is-hw-ischain.c calls them
# through those pointers at probe time (BUG_ON(!clk_cfg) at :238).  Only
# arch/arm/mach-exynos defines them, and that directory is not built for arm64
# -- 16 undefined references, the largest single cluster in the link.
#
# They port across unmodified: both files go through the clk and regulator
# frameworks rather than poking clock registers, reference no S5P_VA_* mapping,
# and every mach header they include also exists under arch/arm64/mach-exynos.
obj-$(CONFIG_SOC_EXYNOS5433)   += setup-fimc-is.o setup-fimc-is-sensor.o

# NOTE(arm64): g2d_cci_snoop_init/remove/control and g2d_dynamic_clock_gating.
# The fimg2d driver calls all four (probe, remove, per-bitblt and two clock
# paths), and dev-fimg2d.c is their only definition.  It needs no porting: it
# reaches its SYSREG through ioremap() and every constant it uses lives in
# plat/fimg2d.h, which exists on both arches.  Its static device registration is already
# inside "#ifndef CONFIG_OF", and this build sets CONFIG_OF, so only the
# helper functions are compiled in.
obj-$(CONFIG_SOC_EXYNOS5433)   += dev-fimg2d.o
