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
obj-$(CONFIG_EXYNOS_SS)        += exynos-ss.o

obj-$(CONFIG_CPU_IDLE)         += cpuidle.o

ifeq ($(CONFIG_SOC_EXYNOS5433),y)
obj-$(CONFIG_SUSPEND)          += pm-exynos5433.o
obj-$(CONFIG_CPU_IDLE)         += cpuidle-exynos5433.o cpuidle_profiler.o
obj-$(CONFIG_CAL_SYS_PWRDOWN)  += pmu_cal_sys_exynos5433.o
endif

obj-$(CONFIG_PM_RUNTIME)       += pm_domains.o

obj-$(CONFIG_MACH_UNIVERSAL5433) += mach-universal5433.o

obj-$(CONFIG_MACH_UNIVERSAL5433) += cpu-ops-smc.o
