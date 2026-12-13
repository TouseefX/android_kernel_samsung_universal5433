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
#include <linux/io.h>
#include <linux/serial_core.h>
#include <linux/serial_s3c.h>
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

/*
 * Register save/restore helpers.  These are pure bookkeeping over a
 * struct sleep_save array -- read a register, later write it back -- and carry
 * no arm32-specific assumption, so they are safe to provide here.  What is NOT
 * provided is the suspend_ops table that would call them: that path is still
 * unported and would operate on the static mappings that do not exist.
 */
void s3c_pm_do_save(struct sleep_save *ptr, int count)
{
	for (; count > 0; count--, ptr++) {
		ptr->val = __raw_readl(ptr->reg);
		pr_debug("saved %p value %08lx\n", ptr->reg, ptr->val);
	}
}
EXPORT_SYMBOL(s3c_pm_do_save);

void s3c_pm_do_restore(struct sleep_save *ptr, int count)
{
	for (; count > 0; count--, ptr++) {
		printk(KERN_DEBUG "restore %p (restore %08lx, was %08x)\n",
		       ptr->reg, ptr->val, __raw_readl(ptr->reg));

		__raw_writel(ptr->val, ptr->reg);
	}
}
EXPORT_SYMBOL(s3c_pm_do_restore);

void s3c_pm_do_restore_core(struct sleep_save *ptr, int count)
{
	for (; count > 0; count--, ptr++)
		__raw_writel(ptr->val, ptr->reg);
}
EXPORT_SYMBOL(s3c_pm_do_restore_core);


/*
 * Suspend entry hooks.  arch/arm/plat-samsung/pm.c defines these two pointers
 * and pm-exynos5433.c assigns them ({exynos_pm_prepare, exynos_cpu_suspend}).
 * They are only ever *called* from that same pm.c, which is not ported -- the
 * suspend_ops table has no arm64 implementation -- so the pointers exist to
 * satisfy the assignment and nothing calls through them.  Keeping them NULL is
 * accurate and is also what pm.c's own guard checks for.
 */
void (*pm_cpu_prep)(void);
int (*pm_cpu_sleep)(unsigned long);

int __init s3c_pm_init(void)
{
	printk("S3C Power Management, Copyright 2004 Simtec Electronics\n");

	return 0;
}

/*
 * UART wake-peer table.  Defined by arch/arm/plat-samsung/dev-uart.c, which
 * is the static-VA UART device registration that has no arm64 counterpart.
 * The Bluetooth drivers (bcm4339/bcm43455/bcm43457) register a wake callback
 * here so the serial driver can signal the BT chip before suspending; that use
 * is independent of how the UART device itself is created, and on arm64 the
 * UART comes from DT.  Upstream annotates the arm32 definition with
 * __devinitdata, which does not exist in this tree -- plain array is correct.
 */
s3c_wake_peer_t s3c2410_serial_wake_peer[CONFIG_SERIAL_SAMSUNG_UARTS];
EXPORT_SYMBOL(s3c2410_serial_wake_peer);
