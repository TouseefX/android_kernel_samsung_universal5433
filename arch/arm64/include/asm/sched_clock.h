/*
 * sched_clock.h: support for extending counters to full 64-bit ns counter
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
#ifndef ASM_SCHED_CLOCK
#define ASM_SCHED_CLOCK

extern void sched_clock_postinit(void);
/*
 * NOTE(arm64): setup_sched_clock() is arch/arm/kernel/sched_clock.c's 32-bit
 * sched clock plumbing -- a 32-bit counter with wrap handling.  AArch64 does
 * not use it: arch/arm64/kernel/time.c derives sched_clock() from
 * arch_timer_read_counter() and a mult/shift pair, and there is no 32-bit
 * wrap to manage.
 *
 * It is referenced here only by KernelSU's preinit blob, which carries its own
 * copy of a generic arm32-era timer probe.  Making it a no-op is correct: the
 * clock it would install is not the one this architecture uses, and letting it
 * run would replace a working 64-bit sched clock with a wrapping 32-bit one.
 */
static inline void setup_sched_clock(u32 (*read)(void), int bits,
				     unsigned long rate) { }

extern unsigned long long (*sched_clock_func)(void);

#endif
