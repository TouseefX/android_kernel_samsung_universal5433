/*
 * QEMU "virt" machine descriptor -- CI smoke test only.
 *
 * Why this exists
 * ---------------
 * This tree's arm64 port kept the arm32 machine-descriptor model: every board
 * registers a struct machine_desc in .arch.info.init and
 * arch/arm64/kernel/setup.c:setup_arch() does
 *
 *	mdesc = mdesc_init();          // returns NULL if nothing matches
 *	machine_desc = mdesc;
 *	if (mdesc->reserve)            // <-- no NULL check
 *		mdesc->reserve();
 *
 * Upstream arm64 has no machine descriptors at all and never dereferences one,
 * which is why the NULL case has never been a problem there.  Here it is fatal:
 * booting a device tree whose root compatible matches none of the five Samsung
 * descriptors (universal5433/7420/7580, espresso7420, smdk7580) faults on the
 * very first dereference.
 *
 * That makes the kernel unbootable under QEMU's linux,dummy-virt, so it cannot
 * be smoke tested without hardware.  This descriptor claims linux,dummy-virt so
 * the same kernel binary and the same setup_arch() path can be exercised in CI.
 *
 * This file is CI scaffolding, NOT board support.  It is selected by
 * CONFIG_QEMU_VIRT and must never be enabled in a device defconfig.
 */

#include <linux/init.h>
#include <linux/of_fdt.h>
#include <asm/mach/arch.h>

static void __init qemu_virt_init_early(void)
{
	/*
	 * Deliberately empty.  Of the mdesc hooks that setup_arch() calls, this
	 * is the only one that is safe for a generic platform: reserve() and
	 * init_machine() would mean guessing at memory layout and device
	 * population that the DT already describes.
	 */
}

static const char * const qemu_virt_dt_compat[] __initconst = {
	"linux,dummy-virt",
	NULL
};

/*
 * nr = ~0 comes from DT_MACHINE_START.  Nothing is set for reserve,
 * init_machine, init_late or restart, so setup_arch() skips all of them and
 * the generic arm64 paths (paging_init, unflatten_device_tree, psci_init) run
 * exactly as they would on real hardware.
 */
DT_MACHINE_START(QEMU_VIRT, "QEMU ARM64 virt (CI smoke test)")
	.dt_compat	= qemu_virt_dt_compat,
	.init_early	= qemu_virt_init_early,
MACHINE_END
