/*
 * arch/arm64/plat-samsung/sleep-arm64.c
 *
 * Placeholders for the Samsung suspend/resume path on AArch64.
 *
 * NOTE(arm64): s3c_cpu_resume, firmware_ops and arch_send_wakeup_ipi_mask are
 * three different arm32 things, but they fail together and for one reason:
 * the Samsung suspend path was written around AArch32.
 *
 *  - s3c_cpu_resume is resume entry code from arch/arm/plat-samsung/s5p-sleep.S,
 *    entered by the *bootloader* after wakeup.  It is AArch32 assembly (mrc,
 *    str, .word magic) and it programs the L2X0 through CP15.  AArch64 has its
 *    own resume mechanism (arch/arm64/kernel/sleep.S, cpu_resume), driven by
 *    PSCI rather than by a bootloader jump to a magic address.
 *  - firmware_ops is the arm32 firmware dispatch table (arch/arm/common/
 *    firmware.c) used to abstract the suspend entry across SoCs.  arm64 has
 *    the struct declaration and call_firmware_op() but never had an instance,
 *    because there is exactly one suspend mechanism here and it is PSCI.
 *  - arch_send_wakeup_ipi_mask is an arm32-only IPI (arch/arm/kernel/smp.c)
 *    used to kick a core out of a WFI deep-idle state.  arm64 has no such
 *    call; the equivalent wakeup is handled by the generic IPI framework.
 *
 * Rather than leave these as unresolved symbols, or invent implementations
 * that would appear to work, they are provided as explicit no-ops with the
 * addresses the call sites expect.  The result is that the AFTR/LPA idling
 * paths compile and link, and any attempt to actually enter them falls
 * through instead of jumping into a 32-bit resume handler that does not exist
 * on this architecture.
 *
 * This is a deliberate, recorded regression: suspend is non-functional on this
 * port.  See stage2/ARM64-SECURITY-CONFIG-AUDIT.md.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/kernel.h>
#include <linux/export.h>
#include <linux/suspend.h>

#include <asm/firmware.h>
#include <linux/smp.h>
#include <asm/smp.h>

/*
 * The CP15/L2X0 resume entry point.  There is no AArch64 body to give it:
 * the call site does virt_to_phys(s3c_cpu_resume) and stores that physical
 * address in REG_DIRECTGO_ADDR for firmware to jump to after wakeup.  A
 * no-op function body is the closest honest thing -- if firmware ever does
 * jump there, it lands in the middle of a function that returns, rather than
 * in an address that does not resolve.
 */
void s3c_cpu_resume(void)
{
	pr_warn_once("arm64: s3c_cpu_resume called; deep-idle resume is not implemented on this port\n");
}
EXPORT_SYMBOL(s3c_cpu_resume);

/*
 * firmware_ops.  arm64 has struct firmware_ops and call_firmware_op() in
 * asm/firmware.h but never had an instance.  All members NULL is the honest
 * value: call_firmware_op() then returns -ENOSYS and every call site takes its
 * "firmware does not support this" branch, which is the truth -- PSCI is the
 * only suspend mechanism available here and it is not wired up yet.
 */
static const struct firmware_ops default_firmware_ops;

const struct firmware_ops *firmware_ops = &default_firmware_ops;

/*
 * arm32's arch_send_wakeup_ipi_mask() sends a specific IPI to kick a core out
 * of a WFI-based deep-idle state.  arm64 has no such IPI; the generic
 * smp_send_reschedule() is what a core is woken with.  Provide the arm32
 * spelling so the idling paths link, implemented in terms of the arm64
 * mechanism.
 */
void arch_send_wakeup_ipi_mask(const struct cpumask *mask)
{
	smp_send_reschedule(cpumask_first(mask));
}
EXPORT_SYMBOL(arch_send_wakeup_ipi_mask);
