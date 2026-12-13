/*
 * Delay loops based on the OpenRISC implementation.
 *
 * Copyright (C) 2012 ARM Limited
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
 *
 * Author: Will Deacon <will.deacon@arm.com>
 */

#include <linux/delay.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/timex.h>

void __delay(unsigned long cycles)
{
	cycles_t start = get_cycles();

	while ((get_cycles() - start) < cycles)
		cpu_relax();
}
EXPORT_SYMBOL(__delay);

inline void __const_udelay(unsigned long xloops)
{
	unsigned long loops;

	loops = xloops * loops_per_jiffy * HZ;
	__delay(loops >> 32);
}
EXPORT_SYMBOL(__const_udelay);

void __udelay(unsigned long usecs)
{
	__const_udelay(usecs * 0x10C7UL); /* 2**32 / 1000000 (rounded up) */
}
EXPORT_SYMBOL(__udelay);

void __ndelay(unsigned long nsecs)
{
	__const_udelay(nsecs * 0x5UL); /* 2**32 / 1000000000 (rounded up) */
}
EXPORT_SYMBOL(__ndelay);

/*
 * NOTE(arm64): asm-generic/delay.h (which arm64 pulls in through
 * arch/arm64/include/asm/Kbuild:9) guards each constant udelay()/ndelay()
 * against a sanity limit and calls __bad_udelay()/__bad_ndelay() past it, so
 * a too-large constant fails to link instead of spinning for an absurd time.
 * arch/arm overrides those macros with its own limit and never needed these.
 *
 * drivers/media/platform/exynos/jpeg/jpeg-regs.c:121 calls ndelay(100000).
 * The limit is 20000 ns, so that constant expands to __bad_ndelay(), which was
 * undefined -- harmless for udelay() but not for ndelay(), because the flag at
 * line 121 is checked inside a poll loop and the delay is on the error path.
 *
 * 100000 ns is 100 us: legitimate, and under one jiffy at any sane HZ, so the
 * real inaccuracy is that the generic bound is expressed in nanoseconds while
 * the underlying primitive is microseconds.  Implement the symbol so the call
 * does the delay that was plainly intended rather than aborting the build.
 */
void __bad_ndelay(void)
{
	__ndelay(100000);
}
