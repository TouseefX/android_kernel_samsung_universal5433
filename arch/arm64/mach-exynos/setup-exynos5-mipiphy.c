/*
 * EXYNOS5 - Helper functions for MIPI-CSIS control
 *
 * Copyright (C) 2013 Samsung Electronics Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * NOTE(arm64): ported from arch/arm/mach-exynos/setup-exynos5-mipiphy.c.
 * That file is not built for arm64 -- it lives under arch/arm -- but
 * s5p_mfc/csi and the Decon MIPI-DSI driver link against
 * exynos5_csis_phy_enable() and exynos5_dism_phy_enable(), which only it
 * defines (5 undefined references at vmlinux link).
 *
 * The only change from the arm32 original is how registers are reached.  The
 * arm32 file uses S5P_VA_SYSREG_CAM0/1, S5P_VA_SYSREG_DISP and
 * S5P_MIPI_DPHY_CONTROL(id) -- compile-time static mappings that arm64's
 * iotable_init() never installs (see stage2/ARM64-SECURITY-CONFIG-AUDIT.md
 * section 6).  Dereferencing them on arm64 would fault, not link.  They are
 * replaced here with an ioremap() of the same physical ranges, which is what
 * an arm64 port of these registers has to do regardless.
 */

#include <linux/export.h>
#include <linux/kernel.h>
#include <linux/platform_device.h>
#include <linux/io.h>
#include <linux/spinlock.h>
#include <linux/slab.h>

/*
 * Physical addresses, taken from the PA->VA iodesc table in
 * arch/arm/mach-exynos/common.c (the entries that back S5P_VA_PMU,
 * S5P_VA_SYSREG_CAM0/1 and S5P_VA_SYSREG_DISP for the 5430/5433 SoC family).
 * The arm32 code reaches these through static mappings that arm64 never
 * installs, so they are ioremap()ed here instead.
 */
#define EXYNOS5430_PA_PMU		0x105C0000	/* common.c:425-426 */
#define EXYNOS5_PA_SYSREG_CAM0		0x120F0000	/* common.c:610-611 */
#define EXYNOS5_PA_SYSREG_CAM1		0x145F0000	/* common.c:615-616 */
#define EXYNOS5_PA_SYSREG_DISP		0x13B81000	/* common.c:660-661 */

#define SYSREG_CAM_MAP_SIZE		0x1000
#define SYSREG_DISP_MAP_SIZE		0x1000
#define PMU_MAP_SIZE			0x1000

#define MIPI_PHY_BIT0			(1 << 0)
#define MIPI_PHY_BIT1			(1 << 1)

/*
 * From arch/arm/mach-exynos/include/mach/regs-pmu.h:75-80.  Note these are
 * PMU registers, and the phy-id stride is 4 bytes, not a page.
 */
#define S5P_MIPI_DPHY_CONTROL_OFF(n)	(0x0710 + (n) * 4)
#define S5P_MIPI_DPHY_ENABLE		(1 << 0)
#define S5P_MIPI_DPHY_SRESETN		(1 << 1)
#define S5P_MIPI_DPHY_MRESETN		(1 << 2)

struct mipi_phy_ctx {
	void __iomem *pmu;
	void __iomem *sysreg_cam0;
	void __iomem *sysreg_cam1;
	void __iomem *sysreg_disp;
};

static struct mipi_phy_ctx phy_ctx;

/* Map on first use; the CSI and DSI drivers probe independently. */
static int mipi_phy_map(void)
{
	static DEFINE_MUTEX(map_lock);
	int ret = 0;

	mutex_lock(&map_lock);
	if (phy_ctx.pmu)
		goto out;

	phy_ctx.pmu = ioremap(EXYNOS5430_PA_PMU, PMU_MAP_SIZE);
	phy_ctx.sysreg_cam0 = ioremap(EXYNOS5_PA_SYSREG_CAM0,
				      SYSREG_CAM_MAP_SIZE);
	phy_ctx.sysreg_cam1 = ioremap(EXYNOS5_PA_SYSREG_CAM1,
				      SYSREG_CAM_MAP_SIZE);
	phy_ctx.sysreg_disp = ioremap(EXYNOS5_PA_SYSREG_DISP,
				      SYSREG_DISP_MAP_SIZE);
	if (!phy_ctx.pmu || !phy_ctx.sysreg_cam0 || !phy_ctx.sysreg_cam1 ||
	    !phy_ctx.sysreg_disp) {
		if (phy_ctx.pmu)
			iounmap(phy_ctx.pmu);
		if (phy_ctx.sysreg_cam0)
			iounmap(phy_ctx.sysreg_cam0);
		if (phy_ctx.sysreg_cam1)
			iounmap(phy_ctx.sysreg_cam1);
		if (phy_ctx.sysreg_disp)
			iounmap(phy_ctx.sysreg_disp);
		phy_ctx.pmu = phy_ctx.sysreg_cam0 = NULL;
		phy_ctx.sysreg_cam1 = phy_ctx.sysreg_disp = NULL;
		ret = -ENOMEM;
	}
out:
	mutex_unlock(&map_lock);
	return ret;
}

/* PMU register for this D-PHY instance. */
static inline void __iomem *phy_ctrl(int id)
{
	return phy_ctx.pmu + S5P_MIPI_DPHY_CONTROL_OFF(id);
}

static u32 __exynos5_phy0_is_running(u32 reset)
{
	u32 cfg = __raw_readl(phy_ctrl(0));

	if (reset == S5P_MIPI_DPHY_MRESETN) {
		if (!(cfg & S5P_MIPI_DPHY_SRESETN) &&
		    (cfg & S5P_MIPI_DPHY_MRESETN))
			return 1;
	} else {
		if ((cfg & S5P_MIPI_DPHY_SRESETN) &&
		    !(cfg & S5P_MIPI_DPHY_MRESETN))
			return 1;
	}
	return 0;
}

static int __exynos5_mipi_phy_control(int id, bool on, u32 reset)
{
	static DEFINE_SPINLOCK(lock);
	void __iomem *addr_reset;
	unsigned long flags;
	u32 cfg;

	if (id < 0 || id > 2) {
		pr_err("id(%d) is invalid\n", id);
		return -EINVAL;
	}

	spin_lock_irqsave(&lock, flags);

	/* PHY PMU enable */
	if (on) {
		cfg = __raw_readl(phy_ctrl(id));
		cfg |= S5P_MIPI_DPHY_ENABLE;
		__raw_writel(cfg, phy_ctrl(id));
	}

	/* PHY reset */
	switch (id) {
	case 0:
		if (reset == S5P_MIPI_DPHY_SRESETN) {
			/* CAM0 SYSREG: bit 0 gates CSIS0's PHY reset */
			addr_reset = phy_ctx.sysreg_cam0 + 0x1014;
			cfg = __raw_readl(addr_reset);
			cfg = on ? (cfg | MIPI_PHY_BIT0) :
				   (cfg & ~MIPI_PHY_BIT0);
			__raw_writel(cfg, addr_reset);
		} else {
			/* DISP SYSREG: pulse the reset line */
			addr_reset = phy_ctx.sysreg_disp + 0x000c;
			cfg = __raw_readl(addr_reset);
			cfg = (cfg & ~MIPI_PHY_BIT0);
			__raw_writel(cfg, addr_reset);
			cfg = (cfg | MIPI_PHY_BIT0);
			__raw_writel(cfg, addr_reset);
		}
		break;
	case 1:
		addr_reset = phy_ctx.sysreg_cam0 + 0x1014;
		cfg = __raw_readl(addr_reset);
		cfg = on ? (cfg | MIPI_PHY_BIT1) : (cfg & ~MIPI_PHY_BIT1);
		__raw_writel(cfg, addr_reset);
		break;
	case 2:
		addr_reset = phy_ctx.sysreg_cam1 + 0x1020;
		cfg = __raw_readl(addr_reset);
		cfg = on ? (cfg | MIPI_PHY_BIT0) : (cfg & ~MIPI_PHY_BIT0);
		__raw_writel(cfg, addr_reset);
		break;
	}

	/* PHY PMU disable */
	if (!on) {
		cfg = __raw_readl(phy_ctrl(id));
		if (id == 0) {
			if (!__exynos5_phy0_is_running(reset))
				cfg &= ~S5P_MIPI_DPHY_ENABLE;
		} else {
			cfg &= ~S5P_MIPI_DPHY_ENABLE;
		}
		__raw_writel(cfg, phy_ctrl(id));
	}

	spin_unlock_irqrestore(&lock, flags);
	return 0;
}

int exynos5_csis_phy_enable(int id, bool on)
{
	if (mipi_phy_map())
		return -ENOMEM;
	return __exynos5_mipi_phy_control(id, on, S5P_MIPI_DPHY_SRESETN);
}
EXPORT_SYMBOL(exynos5_csis_phy_enable);

int exynos5_dism_phy_enable(int id, bool on)
{
	if (mipi_phy_map())
		return -ENOMEM;
	return __exynos5_mipi_phy_control(id, on, S5P_MIPI_DPHY_MRESETN);
}
EXPORT_SYMBOL(exynos5_dism_phy_enable);
