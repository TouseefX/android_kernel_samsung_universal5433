/*
 * Copyright (c) 2013 Samsung Electronics Co., Ltd.
 * Author: Hyosang Jung
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/spinlock.h>
#include <linux/syscore_ops.h>

#include <mach/exynos-pm.h>

static DEFINE_RWLOCK(exynos_pm_notifier_lock);
static RAW_NOTIFIER_HEAD(exynos_pm_notifier_chain);

static int exynos_pm_notify(enum exynos_pm_event event, int nr_to_call, int *nr_calls)
{
	int ret;

	ret = __raw_notifier_call_chain(&exynos_pm_notifier_chain, event, NULL,
		nr_to_call, nr_calls);

	return notifier_to_errno(ret);
}

int exynos_pm_register_notifier(struct notifier_block *nb)
{
	unsigned long flags;
	int ret;

	write_lock_irqsave(&exynos_pm_notifier_lock, flags);
	ret = raw_notifier_chain_register(&exynos_pm_notifier_chain, nb);
	write_unlock_irqrestore(&exynos_pm_notifier_lock, flags);

	return ret;
}
EXPORT_SYMBOL_GPL(exynos_pm_register_notifier);

int exynos_pm_unregister_notifier(struct notifier_block *nb)
{
	unsigned long flags;
	int ret;

	write_lock_irqsave(&exynos_pm_notifier_lock, flags);
	ret = raw_notifier_chain_unregister(&exynos_pm_notifier_chain, nb);
	write_unlock_irqrestore(&exynos_pm_notifier_lock, flags);

	return ret;
}
EXPORT_SYMBOL_GPL(exynos_pm_unregister_notifier);

#ifdef CONFIG_SEC_PM_DEBUG
static unsigned int lpa_log_en;
module_param(lpa_log_en, uint, 0644);
#endif

/*
 * NOTE(arm64): LPA_PREPARE does not exist in this tree.  enum exynos_pm_event
 * (mach/exynos-pm.h) stops at LPA_EXIT, and no driver anywhere in the tree
 * switches on LPA_PREPARE or LPC_PREPARE -- the notifiers that register
 * (i2c-exynos5, i2c-s3c2410, dw_mmc-exynos, pinctrl-samsung, pwm-samsung,
 * spi-s3c64xx, exynos_thermal) only handle LPA_ENTER / LPA_ENTER_FAIL /
 * LPA_EXIT.  "Prepare" was a hook with no consumer.
 *
 * It was also dead on arm32 for the same reason -- the arm32 copy of this
 * header does not define the constant either -- so this function could never
 * have compiled there once built; it simply was not built.
 *
 * Kept as a no-op rather than inventing an enum value: inserting LPA_PREPARE
 * before LPA_ENTER would renumber the existing events that the six drivers
 * above switch on.
 */
int exynos_lpa_prepare(void)
{
	return 0;
}
EXPORT_SYMBOL_GPL(exynos_lpa_prepare);
EXPORT_SYMBOL_GPL(exynos_lpa_prepare);

int exynos_lpa_enter(void)
{
	int nr_calls;
	int ret = 0;

	read_lock(&exynos_pm_notifier_lock);
	ret = exynos_pm_notify(LPA_ENTER, -1, &nr_calls);
	if (ret)
		/*
		 * Inform listeners (nr_calls - 1) about failure of CPU PM
		 * PM entry who are notified earlier to prepare for it.
		 */
		exynos_pm_notify(LPA_ENTER_FAIL, nr_calls - 1, NULL);
	read_unlock(&exynos_pm_notifier_lock);

	return ret;
}
EXPORT_SYMBOL_GPL(exynos_lpa_enter);

int exynos_lpa_exit(void)
{
	int ret;

	read_lock(&exynos_pm_notifier_lock);
	ret = exynos_pm_notify(LPA_EXIT, -1, NULL);
	read_unlock(&exynos_pm_notifier_lock);

	return ret;
}
EXPORT_SYMBOL_GPL(exynos_lpa_exit);

#ifdef CONFIG_SEC_PM_DEBUG
static unsigned int lpc_log_en;
module_param(lpc_log_en, uint, 0644);
#endif

/* NOTE(arm64): see exynos_lpa_prepare() above -- LPC_PREPARE has no consumer
 * and no definition in this tree. */
int exynos_lpc_prepare(void)
{
	return 0;
}
EXPORT_SYMBOL_GPL(exynos_lpc_prepare);
EXPORT_SYMBOL_GPL(exynos_lpc_prepare);
