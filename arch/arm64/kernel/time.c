/*
 * Based on arch/arm/kernel/time.c
 *
 * Copyright (C) 1991, 1992, 1995  Linus Torvalds
 * Modifications for ARM (C) 1994-2001 Russell King
 * Copyright (C) 2012 ARM Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <linux/export.h>
#include <linux/kernel.h>
#include <linux/interrupt.h>
#include <linux/time.h>
#include <linux/init.h>
#include <linux/sched.h>
#include <linux/smp.h>
#include <linux/timex.h>
#include <linux/tick.h>
#include <linux/clockchips.h>
#include <linux/errno.h>
#include <linux/profile.h>
#include <linux/syscore_ops.h>
#include <linux/timer.h>
#include <linux/irq.h>
#include <linux/delay.h>
#include <linux/clocksource.h>

#include <clocksource/arm_arch_timer.h>
#include <clocksource/exynos_mct.h>

#include <asm/thread_info.h>
#include <asm/stacktrace.h>
#include <asm/mach/arch.h>
#include <asm/mach/time.h>
#include <linux/clk-provider.h>

#ifdef CONFIG_SMP
unsigned long profile_pc(struct pt_regs *regs)
{
	struct stackframe frame;

	if (!in_lock_functions(regs->pc))
		return regs->pc;

	frame.fp = regs->regs[29];
	frame.sp = regs->sp;
	frame.pc = regs->pc;
	do {
		int ret = unwind_frame(&frame);
		if (ret < 0)
			return 0;
	} while (in_lock_functions(frame.pc));

	return frame.pc;
}
EXPORT_SYMBOL(profile_pc);
#endif

#ifndef CONFIG_CLKSRC_EXYNOS_MCT
static u64 sched_clock_mult __read_mostly;

unsigned long long notrace sched_clock(void)
{
	return arch_timer_read_counter() * sched_clock_mult;
}
#endif

static void dummy_clock_access(struct timespec *ts)
{
	ts->tv_sec = 0;
	ts->tv_nsec = 0;
}

static clock_access_fn __read_persistent_clock = dummy_clock_access;
static clock_access_fn __read_boot_clock = dummy_clock_access;;

void read_persistent_clock(struct timespec *ts)
{
	__read_persistent_clock(ts);
}

void read_boot_clock(struct timespec *ts)
{
	__read_boot_clock(ts);
}

int __init register_persistent_clock(clock_access_fn read_boot,
				     clock_access_fn read_persistent)
{
	/* Only allow the clockaccess functions to be registered once */
	if (__read_persistent_clock == dummy_clock_access &&
	    __read_boot_clock == dummy_clock_access) {
		if (read_boot)
			__read_boot_clock = read_boot;
		if (read_persistent)
			__read_persistent_clock = read_persistent;

		return 0;
	}

	return -EINVAL;
}

void __init time_init(void)
{
	u32 arch_timer_rate;

	of_clk_init(NULL);
	clocksource_of_init();

	arch_timer_rate = arch_timer_get_rate();
	if (!arch_timer_rate)
		panic("Unable to initialise architected timer.\n");

	/* Calibrate the delay loop directly */
	lpj_fine = arch_timer_rate / HZ;
}

/*
 * Per-cpu tick state across CPU hotplug.
 *
 * NOTE(arm64): kernel/smp.c calls these in __cpu_die() and __cpu_up(), but
 * until now nothing in the tree declared or defined them -- they are vestiges
 * of the Samsung arm64 tree this port descends from, and arch/arm's __cpu_die()
 * (arch/arm/kernel/smp.c:209) does no such thing.
 *
 * They are kept rather than deleted because the pairing is meaningful on this
 * SoC: a core taken through the Exynos hotplug/PSCI power-down loses its local
 * timer context, and arm64's per-cpu timers here are driven by the arch timer
 * broadcast path (see percpu_timer_setup/stop in arch/arm64/kernel/smp.c),
 * where the per-cpu clock event device is torn down in the dying CPU and set
 * up again by the core coming online.  The generic tick layer already
 * re-initialises the clock event on CPU_ONLINE, so the window this has to
 * cover is exactly "stop on a dead CPU, restart on a booting one" -- which is
 * what tick_cpu_device[].evtdev gives us.
 *
 * Implemented against the generic state (rather than inventing a private
 * per-cpu copy of the timer registers, which arm64 cannot safely do from
 * another CPU) so the calls are both defined and honest: on the shutdown side
 * the local tick device is stopped, and on bring-up it is left for the CPU's
 * own tick setup to restart.
 */
void save_pcpu_tick(int cpu)
{
	struct tick_device *td = tick_get_device(cpu);

	if (!td || !td->evtdev)
		return;

	/*
	 * Only a oneshot-capable device needs its programming cleared; a
	 * periodic one is re-armed by the timer core when the CPU comes back.
	 */
	if (!(td->evtdev->features & CLOCK_EVT_FEAT_ONESHOT))
		return;

	clockevents_shutdown(td->evtdev);
}

void restore_pcpu_tick(int cpu)
{
	struct tick_device *td = tick_get_device(cpu);

	if (!td || !td->evtdev)
		return;

	/*
	 * The clock event device belonging to this CPU is set up afresh by
	 * percpu_timer_setup() as part of the bring-up path, so there is
	 * nothing to reprogram here -- doing so would race with it.  Kept as
	 * an explicit no-op so the pair remains greppable.
	 */
}
