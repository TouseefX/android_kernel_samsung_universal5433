/* SPDX-License-Identifier: GPL-2.0 */
/*
 * smc.h - Samsung secure monitor call helpers.
 *
 * NOTE(arm64): this tree carries a large amount of AArch32 inline assembly
 * left over from the Exynos5433 32-bit kernel -- the Secure Monitor Call is
 * spelled "smc 0" behind a ".arch_extension sec" pseudo-op.  Neither is
 * valid AArch64: the pseudo-op does not exist in the arm64 assembler, and
 * AArch64 SMC takes an immediate (SMC #imm16).  Rather than keep a private
 * copy of that asm in every driver, provide one implementation here and
 * have the drivers call it.
 *
 * The ABI matches what the AArch32 code assumed: r0..r3 in, r0 out.  On
 * AArch64 those are x0..x3 / x0.  Firmware entry points on this SoC are
 * selected by the *immediate*, not by x0, so both spellings call the same
 * monitor entry.
 */
#ifndef __LINUX_SAMSUNG_SMC_H
#define __LINUX_SAMSUNG_SMC_H

#include <linux/types.h>

#ifdef CONFIG_ARM64
static inline u32 samsung_smc(u32 arg0, u32 arg1, u32 arg2, u32 arg3)
{
	register u64 x0 asm("x0") = arg0;
	register u64 x1 asm("x1") = arg1;
	register u64 x2 asm("x2") = arg2;
	register u64 x3 asm("x3") = arg3;

	asm volatile ("smc #0\n"
		      : "+r" (x0), "+r" (x1), "+r" (x2), "+r" (x3)
		      :
		      : "x4", "x5", "x6", "x7", "x8", "x9", "x10", "x11",
			"x12", "x13", "x14", "x15", "x16", "x17", "x18",
			"memory");

	return (u32)x0;
}
#else
static inline u32 samsung_smc(u32 arg0, u32 arg1, u32 arg2, u32 arg3)
{
	register u32 r0 asm("r0") = arg0;
	register u32 r1 asm("r1") = arg1;
	register u32 r2 asm("r2") = arg2;
	register u32 r3 asm("r3") = arg3;

	asm volatile (".arch_extension sec\n"
		      "smc 0\n"
		      : "+r" (r0), "+r" (r1), "+r" (r2), "+r" (r3)
		      :
		      : "memory");

	return r0;
}
#endif

#endif /* __LINUX_SAMSUNG_SMC_H */
