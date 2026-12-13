/*
 * arch/arm64/mach-exynos/cpu-ops-smc.c
 *
 * Legacy Exynos SMC cpu_ops for a SoC with no PSCI.
 *
 * The 5433 bootloader exposes only Samsung's legacy SMC interface: there is no
 * PSCI CPU_ON/CPU_SUSPEND and no firmware state-switch call. arch/arm's
 * cpuidle did its power-down work in the `finisher` callback passed to
 * cpu_suspend(). arm64 has no such callback: cpu_suspend() delegates to
 * cpu_ops[cpu]->cpu_suspend() from inside __cpu_suspend(), after
 * cpu_do_suspend() has saved context and the caches have been flushed. That is
 * the equivalent position in the flow, so the finisher lives here.
 */
#include <linux/errno.h>
#include <linux/ratelimit.h>
#include <linux/of.h>
#include <linux/types.h>
#include <asm/cpu_ops.h>
#include <asm/tlbflush.h>	/* local_flush_tlb_all() */
#include <asm/cputype.h>
#include <asm/smp_plat.h>
#include <asm/virt.h>

#include <linux/smc.h>
#include <mach/pmu.h>
#include <mach/regs-pmu.h>

#include "common.h"

/*
 * Refuse the deep power-down by default.
 *
 * The 5433 legacy SMC interface has no documented return path: arm32 resumed
 * through s3c_cpu_resume arranged by the SMC_CMD_SAVE handler, and there is no
 * evidence that a 32-bit SMC issued from a 64-bit caller reaches that same
 * handler with a working resume vector. Entering the state without a known way
 * back means the device powers off and never returns.
 *
 * arch_fsmc.suspend=1 on the command line opts in for bring-up only.
 */
static int exynos_smc_suspend_enabled;
static int __init exynos_smc_suspend_setup(char *str)
{
	exynos_smc_suspend_enabled = 1;
	return 1;
}
__setup("exynos_smc.suspend=", exynos_smc_suspend_setup);

/*
 * Nothing may sleep between this returning and the core being powered down.
 */
static noinline int exynos_smc_finisher(unsigned long arg)
{
	/*
	 * arg encodes what the caller wanted powered down. Keep the same
	 * meaning the arm32 finisher used so cpuidle state data stays valid.
	 */
	unsigned long flags = arg;

	if (!exynos_smc_suspend_enabled) {
		pr_warn_ratelimited("exynos-smc: suspend refused (no known resume path); "
				    "boot with exynos_smc.suspend=1 to override\n");
		return 0;	/* non-zero => resume immediately, no power-down */
	}

	/* Save the core's state to the monitor. */
	exynos_smc(SMC_CMD_SAVE, OP_TYPE_CORE, SMC_POWERSTATE_IDLE, 0);

	/*
	 * Do NOT pass anything that implies a cluster/L2 teardown: the arm32
	 * path needed exynos_cpu_sequencer_ctrl() and a cache flush it no
	 * longer has here.
	 */
	exynos_smc(SMC_CMD_SHUTDOWN, OP_TYPE_CORE, SMC_POWERSTATE_IDLE,
		   (flags & 0x1));

	/*
	 * The monitor takes the core out of the coherency domain; if we get
	 * here at all, the stale TLB must go before we touch memory again.
	 */
	local_flush_tlb_all();

	/* Non-zero means "do not resume": we have no resume path to offer. */
	return 0;
}

static int __init exynos_smc_cpu_init(struct device_node *dn, unsigned int cpu)
{
	return 0;
}

static int __init exynos_smc_cpu_prepare(unsigned int cpu)
{
	return 0;
}

static int exynos_smc_cpu_boot(unsigned int cpu)
{
	/*
	 * The boot core is the A53 at MPIDR 0x100. Secondaries start in ARM32
	 * under this firmware and are switched by the monitor, which bnuuyloader
	 * does itself. Booting a secondary from the kernel is not implemented.
	 */
	return -ENOSYS;
}

#ifdef CONFIG_HOTPLUG_CPU
static int exynos_smc_cpu_disable(unsigned int cpu)
{
	/* Never let the last core go: there is no way to bring it back. */
	return cpu == 0 ? -EPERM : 0;
}

static void exynos_smc_cpu_die(unsigned int cpu)
{
	exynos_smc(SMC_CMD_SHUTDOWN, OP_TYPE_CORE, SMC_POWERSTATE_IDLE, 0);
	for (;;)
		cpu_do_idle();
}
#endif

#ifdef CONFIG_ARM64_CPU_SUSPEND
static int exynos_smc_cpu_suspend(unsigned long arg)
{
	return exynos_smc_finisher(arg);
}
#endif

const struct cpu_operations exynos_smc_ops = {
	.name		= "exynos-smc",
	.cpu_init	= exynos_smc_cpu_init,
	.cpu_prepare	= exynos_smc_cpu_prepare,
	.cpu_boot	= exynos_smc_cpu_boot,
#ifdef CONFIG_HOTPLUG_CPU
	.cpu_disable	= exynos_smc_cpu_disable,
	.cpu_die	= exynos_smc_cpu_die,
#endif
#ifdef CONFIG_ARM64_CPU_SUSPEND
	.cpu_suspend	= exynos_smc_cpu_suspend,
#endif
};
