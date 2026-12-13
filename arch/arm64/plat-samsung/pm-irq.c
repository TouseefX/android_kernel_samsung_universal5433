/*
 * arch/arm64/plat-samsung/pm-irq.c
 *
 * IRQ wake plumbing for the Samsung PM path.
 *
 * NOTE(arm64): arch/arm splits these three symbols across plat-samsung/pm.c
 * and plat-samsung/s5p-irq-pm.c.  Neither file exists here -- plat-samsung on
 * arm64 only ever carried init.c and cpu.c -- but plat/pm.h still declares all
 * three and mach-exynos/common.c still calls two of them, so vmlinux failed to
 * link.
 *
 * Porting pm.c wholesale is not the right move: most of it is the suspend_ops
 * table and a UART save/restore path built around S3C_VA_UARTx(), i.e. exactly
 * the static-iotable mappings that do not exist on arm64 (see section 6 of
 * stage2/ARM64-SECURITY-CONFIG-AUDIT.md).  Suspend on this port is not
 * functional and should not be advertised as such.
 *
 * What is carried over is the part that is meaningful without those mappings:
 * the wake-mask bookkeeping that drivers touch at irq_set_wake() time.  No
 * register is written here; these only update the allow/mask words that the
 * (not yet ported) PM entry code would consume.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/irq.h>
#include <linux/export.h>
#include <linux/suspend.h>

#include <plat/pm.h>

#include <mach/irqs.h>

unsigned long s3c_irqwake_intallow	= 0x00000006L;
unsigned long s3c_irqwake_eintallow	= 0xffffffffL;
unsigned long s3c_irqwake_intmask	= 0xffffffffL;
unsigned long s3c_irqwake_eintmask	= 0xffffffffL;

/*
 * Internal wake sources: only the RTC tick and alarm interrupts are accepted
 * from an internal source.  The exynos5250 test from arm32 is dropped rather
 * than carried: this port only ever describes 5433, and on 5433 both RTC
 * interrupts come from the EXYNOS4 numbering.
 */
int s3c_irq_wake(struct irq_data *data, unsigned int state)
{
	unsigned long irqbit;
	unsigned int irq_rtc_tic, irq_rtc_alarm;

	irq_rtc_tic = EXYNOS4_IRQ_RTC_TIC;
	irq_rtc_alarm = EXYNOS4_IRQ_RTC_ALARM;

	if (data->irq == irq_rtc_tic || data->irq == irq_rtc_alarm) {
		irqbit = 1 << (data->irq + 1 - irq_rtc_alarm);

		if (!state)
			s3c_irqwake_intmask |= irqbit;
		else
			s3c_irqwake_intmask &= ~irqbit;
	} else {
		return -ENOENT;
	}

	return 0;
}
EXPORT_SYMBOL(s3c_irq_wake);

/*
 * External wake sources: the allow word is board policy, the mask word is
 * what gets programmed on entry to suspend.
 */
int s3c_irqext_wake(struct irq_data *data, unsigned int state)
{
	unsigned long bit = 1L << IRQ_EINT_BIT(data->irq);

	if (!(s3c_irqwake_eintallow & bit))
		return -ENOENT;

	printk(KERN_INFO "wake %s for irq %d\n",
	       state ? "enabled" : "disabled", data->irq);

	if (!state)
		s3c_irqwake_eintmask |= bit;
	else
		s3c_irqwake_eintmask &= ~bit;

	return 0;
}
EXPORT_SYMBOL(s3c_irqext_wake);

/*
 * s3c_pm_init(): in arm32 this registers the suspend_ops.  There is no
 * suspend_ops implementation on arm64 yet, so registering one here would
 * advertise a suspend path that would call into the unported pm.c code.
 * Keep the symbol (mach-exynos/common.c calls it) and the banner, but do not
 * call suspend_set_ops() until there is something real to register.
 */
int __init s3c_pm_init(void)
{
	printk("S3C Power Management, Copyright 2004 Simtec Electronics\n");

	return 0;
}
